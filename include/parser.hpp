#ifndef PARSER_HPP
#define PARSER_HPP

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
    template <typename... Types>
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

    // --- Parse Declarations ---
    ast::VarDecl parse_var_decl();
public:
    Parser(std::vector<Token>& tokens, DiagnosticEngine& diagnostics) 
        : tokens(std::move(tokens)), diagnostics(diagnostics) {}

    ast::Program parse();
};

}

#endif