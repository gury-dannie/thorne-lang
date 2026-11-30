#ifndef TOKENS_HPP
#define TOKENS_HPP

#include <string>

namespace lang {

enum class TokenType {
    // Keywords
    Let,

    // Types 
    Int, Int32,
    Float, Float32,

    Str, Char, Bool,

    // Type Literals
    IntLiteral, FloatLiteral,
    StrLiteral, CharLiteral,
    BoolLiteral,

    // Math signs
    Plus, Minus, 
    Star, Slash,
    Equals, Bang,
    
    // Syntax
    Semicolon, 
    LParen, RParen,

    // Base
    Identifier,
    Eof,
    Unknown
};

struct SourceLocation {
    std::size_t offset;
    std::size_t line;
};

struct Token {
    TokenType type;
    std::string name;
    SourceLocation location;
};

}
#endif