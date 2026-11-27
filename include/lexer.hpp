#ifndef LEXER_HPP
#define LEXER_HPP

#include <vector>
#include <string>
#include <string_view>

#include <cctype>
#include <cstddef>
#include <utility>

#include "tokens.hpp"

class Lexer {
private:
    std::string source;

    std::size_t start_offset = 0;
    std::size_t start_line = 1;

    std::size_t offset = 0;
    std::size_t line = 1;

    // Helpers
    bool is_at_end() const { return offset >= source.size(); }
    void skip_whitespace() { while(!is_at_end() && std::isspace(peek())) { next(); } };

    char next() { return is_at_end() ? '\0' : source[offset++]; }
    char peek() const { return is_at_end() ? '\0' : source[offset]; }

    // Tokenizer Helpers
    TokenType get_keyword(std::string_view keyword);

    Token scan_token();
    Token make_token(TokenType type) const;
public:
    Lexer(std::string s) : source(std::move(s)) {}

    std::vector<Token> tokenize();
};

#endif