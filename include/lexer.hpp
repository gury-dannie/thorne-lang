#ifndef LEXER_HPP
#define LEXER_HPP

#include <vector>
#include <string>
#include <string_view>

#include <cctype>
#include <cstddef>
#include <utility>

#include "diagnostics.hpp"
#include "tokens.hpp"

namespace lang {

class Lexer {
private:
    std::string source;
    DiagnosticEngine& diagnostics;

    std::size_t start_offset = 0;
    std::size_t start_line = 1;

    std::size_t offset = 0;
    std::size_t line = 1;

    // --- Helpers ---
    bool is_at_end() const { return offset >= source.size(); }
    void skip_whitespace() { 
        while(!is_at_end() && std::isspace(static_cast<unsigned char>(peek()))) {
            next();
        } 
    };

    char next() {
        if (is_at_end()) return '\0';
        char c = source[offset++];
        if (c == '\n') line++;
        return c;
    }
    char peek(std::size_t lookahead = 0) const { 
        return offset + lookahead >= source.size() ? '\0' : source[offset + lookahead]; 
    }

    // --- Tokenizer Helpers ---
    TokenType get_keyword(std::string_view keyword);

    Token scan_token();
    Token make_token(TokenType type) const;
    Token error_token(std::string message) const;
public:
    Lexer(std::string source, DiagnosticEngine& diagnostics) 
        : source(std::move(source)), diagnostics(diagnostics) {}

    std::vector<Token> tokenize();
};

}
#endif