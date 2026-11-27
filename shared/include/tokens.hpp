#ifndef TOKENS_HPP
#define TOKENS_HPP

#include <string>

using std::string;
using std::move;

enum class TokenType {
    // Keywords
    Let,

    // Types 
    Int, Int32,
    Float, Float32,

    Str, Char,

    // Type Literals
    IntLiteral, Int32Literal,
    FloatLiteral, Float32Literal,

    StrLiteral, CharLiteral,

    // Math signs
    Plus, Minus, 
    Star, Slash,
    Equals, Bang,
    
    // Syntax
    Semicolon, 
    LParen, RParen,

    // Base
    Identifier,
    Unknown
};

struct SourceLocation {
    std::size_t offset;
    std::size_t line;
};

struct Token {
    TokenType type;
    string name;
    SourceLocation location;
};

#endif