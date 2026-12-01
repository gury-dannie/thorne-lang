#ifndef PARSER_HPP
#define PARSER_HPP

#include <memory>
#include <vector>
#include <string>
#include <string_view>

#include <cctype>
#include <cstddef>
#include <utility>

#include "diagnostics.hpp"
#include "ast.hpp"

namespace lang {

class Parser {
private:
    std::vector<Token> tokens;
    DiagnosticEngine& diagnostics;

    std::size_t current = 0;

    // --- Helpers ---
    bool is_at_end() const { return peek().type == TokenType::Eof; }

    bool check(TokenType type) const { return peek().type == type; }
    template<typename... Types>
    bool match(Types... types) { 
        if((check(types) || ...)) {
            next();
            return true; 
        } 
        return false; 
    }

    const Token& next() {
        if(!is_at_end()) return tokens[current++];
        return tokens.back();
    }
    const Token& peek(std::size_t lookahead = 0) const {
        return (current + lookahead >= tokens.size()) ? tokens.back() : tokens[current + lookahead];
    }
    const Token& previous() const {
        return tokens[current - 1];
    }
    const Token& consume(TokenType type, std::string_view message) {
        if (check(type)) return next();
        diagnostics.report(Stage::Parser, peek().location, message);
        return peek();
    }

    // --- Node Helpers ---
    template<typename Node, typename... Args>
    std::unique_ptr<Node> make_node(SourceLocation loc, Args&&... args) {
        auto node = std::make_unique<Node>(std::forward<Args>(args)...);
        node->loc = loc;
        return node;
    }

    template <auto NextLevel, typename... Ops>
    std::unique_ptr<ast::Expr> parse_binary(Ops... ops) {
        auto expr = (this->*NextLevel)();
        while (match(ops...)) {
            Token op = previous();
            auto right = (this->*NextLevel)();
            expr = make_node<ast::BinaryExpr>(op.location, op.type, std::move(expr), std::move(right));
        }
        return expr;
    }

    // --- Type Helpers ---
    bool has_type() const;
    ast::Type parse_type();

    // --- Parse Basics ---    
    std::unique_ptr<ast::Expr> parse_expr();

    std::unique_ptr<ast::Expr> parse_equality();
    std::unique_ptr<ast::Expr> parse_comparison();

    std::unique_ptr<ast::Expr> parse_term();
    std::unique_ptr<ast::Expr> parse_factor();

    std::unique_ptr<ast::Expr> parse_unary();
    std::unique_ptr<ast::Expr> parse_primary();
    
    // --- Parse Declarations ---
    ast::VarDecl parse_var_decl(bool is_const);
public:
    Parser(std::vector<Token>& tokens, DiagnosticEngine& diagnostics) 
        : tokens(std::move(tokens)), diagnostics(diagnostics) {}

    ast::Program parse();
};

}

#endif