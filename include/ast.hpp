#ifndef AST_HPP
#define AST_HPP

#include <vector>
#include <string>
#include <memory>
#include <variant>

#include <cstdint>
#include <utility>
#include <cassert>

#include "tokens.hpp"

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

    Ref, 
    Ptr,
    
    Array,
    Custom
};

struct TypeNode {
    TypeKind kind;
    std::string name;
    std::shared_ptr<const TypeNode> inner; // arrays, refs, ptrs
};
using Type = std::shared_ptr<const TypeNode>;

// Basic
inline Type make_type(TypeKind kind) {
    assert(kind != TypeKind::Array && kind != TypeKind::Custom && 
        kind != TypeKind::Ref && kind != TypeKind::Ptr);
    return std::make_shared<TypeNode>(TypeNode{.kind = kind});
}
// Pointers
inline Type make_ptr(Type inner) {
    assert(inner && "ptr inner type must be non-null");
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Ptr, .inner = std::move(inner)});
}
// References
inline Type make_ref(Type inner) {
    assert(inner && "ref inner type must be non-null");
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Ref, .inner = std::move(inner)});
}
// Arrays
inline Type make_array(Type inner) {
    assert(inner && "array element type must be non-null");
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Array, .inner = std::move(inner)});
}
// Custom
inline Type make_custom(std::string name) {
    assert(!name.empty() && "custom type name must be non-empty");
    return std::make_shared<TypeNode>(TypeNode{.kind = TypeKind::Custom, .name = std::move(name)});
}

inline bool same_type(const Type& a, const Type& b) {
    if(a == b) return true;
    if(!a || !b) return false;
    if(a->kind != b->kind || a->name != b->name) return false;
    return same_type(a->inner, b->inner);
}

// --- Base Structs --- 
struct Expr { 
    Type type;
    SourceLocation loc;
    virtual ~Expr() = default; 
};
struct Stmt {
    SourceLocation loc;
    virtual ~Stmt() = default; 
};

// --- Declarations & Statements ---
struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expr;

    explicit ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) {}
};

struct VarDecl : Stmt {
    std::string name;
    Type type;
    std::unique_ptr<Expr> init; // nullptr if declared without '='
    bool is_const = false;

    explicit VarDecl(std::string n, Type t, std::unique_ptr<Expr> i = nullptr, bool is_const = false)
        : name(std::move(n)), type(std::move(t)), init(std::move(i)), is_const(is_const) {}
};

/// NOTE: for Params i'll do : `using Params = VarDecl;` 

// --- Expressions ---
struct LiteralExpr : Expr {
    using TypeValue = std::variant<int64_t, double, std::string, char, bool>;
    TypeValue value;

    template <typename T>
    explicit LiteralExpr(T v) : value(std::move(v)) {} 
};

struct VarExpr : Expr {
    std::string name;

    explicit VarExpr(std::string n) : name(std::move(n)) {}
};

// (!x , -x , *x , &x)
struct UnaryExpr : Expr {
    TokenType op;
    std::unique_ptr<Expr> operand;

    explicit UnaryExpr(TokenType o, std::unique_ptr<Expr> expr)
        : op(o), operand(std::move(expr)) {}
};

struct BinaryExpr : Expr { 
    TokenType op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    explicit BinaryExpr(TokenType o, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        : op(o), left(std::move(l)), right(std::move(r)) {}
};

// --- Program ---
struct Program {
    std::vector<ast::VarDecl> globals;
    
    /// TODO: Later
    // std::vector<ast::FuncDecl> functions; 
};

}
#endif
