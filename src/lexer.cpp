#include "lexer.hpp"

#include <iostream>

#include <unordered_map>
#include <vector>
#include <string>
#include <string_view>

#include <cctype>
#include <cstddef>
#include <utility>

using std::vector;
using std::unordered_map;

using std::size_t;
using std::string;
using std::string_view;

using std::isspace;
using std::isdigit;
using std::move;

Token Lexer::make_token(TokenType type) const {
    return Token{
        .type = type,
        .name = source.substr(start_offset, offset - start_offset),
        .location = SourceLocation{start_offset, start_line}
    };
}

TokenType Lexer::get_keyword(string_view keyword) {
    static const unordered_map<string_view, TokenType> keywords = {
        {"int", TokenType::Int},
        {"int64", TokenType::Int},
        {"int32", TokenType::Int32},

        {"float", TokenType::Float},
        {"float64", TokenType::Float},
        {"float32", TokenType::Float32},
    };

    if(auto it = keywords.find(keyword); it != keywords.end()) {
        return it->second;
    }

    return TokenType::Identifier;
}

Token Lexer::scan_token() {
    start_offset = offset;
    start_line = line;

    char c = next();

    // Keyword/Identifier:
    if(std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
        while(std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') {
            next();
        }

        string_view word(source.data() + start_offset, offset - start_offset);
        return make_token(get_keyword(word));
    }

    // Number:
    if(isdigit(static_cast<unsigned char>(c))) {
        while(isdigit(static_cast<unsigned char>(peek()))) {
            next();
        }
        
        if(peek() == '.' && isdigit(static_cast<unsigned char>(peek() + 1))) {
            next();

            while(isdigit(static_cast<unsigned char>(peek()))) {
                next();
            }

            return make_token(TokenType::FloatLiteral);
        }

        return make_token(TokenType::IntLiteral);
    }

    // Symbol
    switch(c) {
        case '=': return make_token(TokenType::Equals);
        
        case '+': return make_token(TokenType::Plus);
        case '-': return make_token(TokenType::Minus);

        case '*': return make_token(TokenType::Star);
        case '/': return make_token(TokenType::Slash);

        case '(': return make_token(TokenType::LParen);
        case ')': return make_token(TokenType::RParen);

        case '!': return make_token(TokenType::Bang);
        case ';': return make_token(TokenType::Semicolon);

        default:  return make_token(TokenType::Unknown);
    }
}

vector<Token> Lexer::tokenize() {
    vector<Token> tokenized;
    
    while(!is_at_end()) {
        skip_whitespace();
        if(is_at_end()) break;

        Token token = scan_token();
        tokenized.push_back(token);
        std::cout << "[" << token.name << "]"; 
    };

    return tokenized;
}