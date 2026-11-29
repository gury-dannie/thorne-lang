#ifndef AST
#define AST

#include <string>

// --- 
enum class Type {
    Int32,
    Int64,

    Float32,
    Float64,

    Char,
    Str,

    Array,
    Custom
};

// --- Base Structs --- 
struct Expr { virtual ~Expr() = default; };
struct Stmt { virtual ~Stmt() = default; };

// --- Insturctions ---
struct VarDecl : Stmt {
    std::string name;
    Type type;

    // TODO : FInish later
};

#endif