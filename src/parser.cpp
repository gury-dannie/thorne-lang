#ifdef LANG_DEBUG
#include <iostream>
#endif

#include "parser.hpp"
#include "config.hpp"

using std::unique_ptr;
using std::make_unique;
using std::string;
using std::string_view;

using std::move;
using std::stoll;
using std::stod;

namespace lang {

namespace {
    char unescape_seq(char c) {
        switch (c) {
            case 'n':  return '\n';
            case 't':  return '\t';
            case 'r':  return '\r';
            case '\\': return '\\';
            case '\'': return '\'';
            case '"':  return '"';
            case '0':  return '\0';
            default:   return c;
        }
    }

    char unescape_char(string_view raw) {
        // raw is `'a'` or `'\n'`
        if (raw.size() >= 4 && raw[1] == '\\') return unescape_seq(raw[2]);
        return raw.size() >= 3 ? raw[1] : '\0';
    }

    string unescape_string(string_view raw) {
        if (raw.size() >= 2) raw = raw.substr(1, raw.size() - 2);
        string out;
        out.reserve(raw.size());
        for (std::size_t i = 0; i < raw.size(); ++i) {
            if (raw[i] == '\\' && i + 1 < raw.size()) {
                out += unescape_seq(raw[++i]);
            } else {
                out += raw[i];
            }
        }
        return out;
    }
}

// --- Type Helpers ---
bool Parser::has_type() const {
    switch(peek().type) {
        case TokenType::Void:
        case TokenType::Int32:
        case TokenType::Int64:
        case TokenType::Float32:
        case TokenType::Float64:
        case TokenType::Bool:
        case TokenType::Char:
        case TokenType::Str:
        case TokenType::Ampersand:  // &T
        case TokenType::Star:       // *T
        case TokenType::LBracket:   // [T]
            return true;
        case TokenType::Identifier:
            return peek(1).type == TokenType::Identifier;
        default: 
            return false;
    }
}
ast::Type Parser::parse_type() {
    if(match(TokenType::Ampersand)) return ast::make_ref(parse_type());
    if(match(TokenType::Star))      return ast::make_ptr(parse_type());
    if(match(TokenType::LBracket)) {
        ast::Type inner = parse_type();
        consume(TokenType::RBracket, "Expected ']' after array element type");
        return ast::make_array(move(inner));
    }

    if(match(TokenType::Void))      return ast::make_type(ast::TypeKind::Void);
    if(match(TokenType::Int32))     return ast::make_type(ast::TypeKind::Int32);
    if(match(TokenType::Int64))     return ast::make_type(ast::TypeKind::Int64);
    if(match(TokenType::Float32))   return ast::make_type(ast::TypeKind::Float32);
    if(match(TokenType::Float64))   return ast::make_type(ast::TypeKind::Float64);
    if(match(TokenType::Bool))      return ast::make_type(ast::TypeKind::Bool);
    if(match(TokenType::Char))      return ast::make_type(ast::TypeKind::Char);
    if(match(TokenType::Str))       return ast::make_type(ast::TypeKind::Str);

    if(match(TokenType::Identifier)) {
        return ast::make_custom(string(previous().name));
    }

    diagnostics.report(Stage::Parser, peek().location, "Expected type");
    return nullptr;
}

// --- Parse Basics ---
unique_ptr<ast::Expr> Parser::parse_expr() { return parse_equality(); }

unique_ptr<ast::Expr> Parser::parse_equality() { return parse_binary<&Parser::parse_comparison>(TokenType::EqualEqual, TokenType::BangEqual); }
unique_ptr<ast::Expr> Parser::parse_comparison() { return parse_binary<&Parser::parse_term>(TokenType::Less, TokenType::LessEqual, TokenType::Greater, TokenType::GreaterEqual);}

unique_ptr<ast::Expr> Parser::parse_term() { return parse_binary<&Parser::parse_factor>(TokenType::Plus, TokenType::Minus); }
unique_ptr<ast::Expr> Parser::parse_factor() { return parse_binary<&Parser::parse_unary>(TokenType::Star, TokenType::Slash, TokenType::Percent); }

unique_ptr<ast::Expr> Parser::parse_unary() {
    if(match(TokenType::Minus, TokenType::Bang, TokenType::Star, TokenType::Ampersand)) {
        Token op = previous();
        auto expr = parse_unary();
        return make_node<ast::UnaryExpr>(op.location, op.type, move(expr));
    }
    return parse_primary();
}
unique_ptr<ast::Expr> Parser::parse_primary() {
    SourceLocation loc = peek().location;

    // Bool
    if(match(TokenType::True))          return make_node<ast::LiteralExpr>(loc, true);
    if(match(TokenType::False))         return make_node<ast::LiteralExpr>(loc, false);

    // Int & Float
    if(match(TokenType::IntLiteral))    return make_node<ast::LiteralExpr>(loc, stoll(string(previous().name)));
    if(match(TokenType::FloatLiteral))  return make_node<ast::LiteralExpr>(loc, stod(string(previous().name)));

    // String & Char
    if(match(TokenType::CharLiteral))   return make_node<ast::LiteralExpr>(loc, unescape_char(previous().name));
    if(match(TokenType::StrLiteral))    return make_node<ast::LiteralExpr>(loc, unescape_string(previous().name));
    
    // Identifier
    if(match(TokenType::Identifier))    return make_node<ast::VarExpr>(loc, string(previous().name));
    
    if(match(TokenType::LParen)) {
        auto expr = parse_expr();
        consume(TokenType::RParen, "Expected ')' after expression");
        return expr;
    }

    diagnostics.report(Stage::Parser, loc, "Expected expression");
    next();
    return nullptr;
}

// --- Parse Declarations ---
ast::VarDecl Parser::parse_var_decl(bool is_const) {
    SourceLocation loc = previous().location;

    ast::Type type = has_type() ? parse_type() : nullptr;
    const Token& name_token = consume(TokenType::Identifier, "Expected variable name");
    string name(name_token.name);

    unique_ptr<ast::Expr> init = match(TokenType::Equal) ? parse_expr() : nullptr;
    consume(TokenType::Semicolon, "Expected ';' after variable declaration");

    ast::VarDecl decl(move(name), move(type), move(init), is_const);
    decl.loc = loc;
    return decl;
}

// --- Parse ---
ast::Program Parser::parse() {
    ast::Program program;
    while(!is_at_end()) {
        switch(peek().type) {
            case TokenType::Let:
                next();
                program.globals.push_back(parse_var_decl(false));
                break;
            case TokenType::Const:
                next();
                program.globals.push_back(parse_var_decl(true));
                break;
                    
            default:
                diagnostics.report(Stage::Parser, peek().location, "Expected declaration");
                next();
                break;
        }
    }

    #ifdef LANG_DEBUG
    std::cout << "--- PARSER ---\n";
    auto dump = [](auto& self, const lang::ast::Expr* e, int d = 2) -> void {
        if (!e) return;
        std::cout << std::string(d * 2, ' ');
        if (auto* l = dynamic_cast<const lang::ast::LiteralExpr*>(e)) {
            std::visit([](const auto& v) { std::cout << v << '\n'; }, l->value);
        } else if (auto* v = dynamic_cast<const lang::ast::VarExpr*>(e)) {
            std::cout << v->name << '\n';
        } else if (auto* u = dynamic_cast<const lang::ast::UnaryExpr*>(e)) {
            std::cout << "Unary(" << (int)u->op << ")\n"; self(self, u->operand.get(), d + 1);
        } else if (auto* b = dynamic_cast<const lang::ast::BinaryExpr*>(e)) {
            std::cout << "Bin(" << (int)b->op << ")\n"; self(self, b->left.get(), d + 1); self(self, b->right.get(), d + 1);
        }
    };

    for (const auto& g : program.globals) {
        std::cout << (g.is_const ? "const " : "let ") << g.name << (g.type ? " [typed]\n" : " [auto]\n");
        dump(dump, g.init.get());
    }
    #endif
    return program;
}

}