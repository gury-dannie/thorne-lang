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

struct Program {
    std::vector<ast::VarDecl> globals;
    // std::vector<ast::FuncDecl> functions; // Later
};

class Parser {
private:
    std::vector<Token> tokens;
    DiagnosticEngine& diagnostics;

    std::size_t current = 0;

    // --- Helpers ---
    bool is_at_end() const { return peek().type == TokenType::Eof; }

    const Token& next() {
        if(!is_at_end()) return tokens[current++];
        return tokens.back();
    }
    const Token& peek(std::size_t lookahead = 0) const {
        return (current + lookahead >= tokens.size()) ? tokens.back() : tokens[current + lookahead];
    }

    // --- Parse Declarations ---
    ast::VarDecl parse_var_decl();
public:
    Parser(std::vector<Token>& tokens, DiagnosticEngine& diagnostics) 
        : tokens(std::move(tokens)), diagnostics(diagnostics) {}

    Program parse();
};

}

#endif