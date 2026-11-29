#ifndef AST_HPP
#define AST_HPP

#include <memory>
#include <utility>

#include <string>

namespace lang::ast {

// --- Types ---
enum class TypeKind {
    Void,

    Int32,
    Int64,

    Float32,
    Float64,

    Bool,
    Char,
    Str,

    Array,
    Custom
};

struct TypeNode {
    TypeKind kind;
    std::string name;
    std::shared_ptr<const TypeNode> inner; // arrays
};
using Type = std::shared_ptr<const TypeNode>;

// Basic
inline Type make_type(TypeKind kind) {
    return std::make_shared<TypeNode>(TypeNode{kind});
}
// Arrays
inline Type make_array(Type inner) {
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Array, .inner = std::move(inner)});
}
// Custom
inline Type make_custom(std::string name) {
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Custom, .name = std::move(name)});
}

inline bool same_type(const Type& a, const Type& b) {
    if(a == b) return true;
    if(!a || !b) return false;
    if(a->kind != b->kind || a->name != b->name) return false;
    return same_type(a->inner, b->inner);
}

// --- Base Structs --- 
struct Expr { virtual ~Expr() = default; };
struct Stmt { virtual ~Stmt() = default; };

// --- Declarations & Statements ---
struct VarDecl : Stmt {
    std::string name;
    Type type;
    std::unique_ptr<Expr> init; // Right part, after '='

    VarDecl(std::string n, Type t, std::unique_ptr<Expr> i = nullptr) 
        : name(std::move(n)), type(std::move(t)), init(std::move(i)) {}
};

}
#endif