#include "type_checker.hpp"

#include <utility>

using std::string;
using std::move;

namespace lang {

void TypeChecker::error(SourceLocation loc, string message) const {
    diagnostics.report(
        Stage::Semantic,
        loc,
        move(message)
    );
}

// --- Type Helpers ---
bool TypeChecker::is_numberic(const ast::Type& type) const {
    return is_integer(type) || is_float(type);
}
bool TypeChecker::is_integer(const ast::Type& type) const {
    using enum ast::TypeKind;
    return type && (type->kind == Int32 || type->kind == Int64);
}
bool TypeChecker::is_float(const ast::Type& type) const {
    using enum ast::TypeKind;
    return type && (type->kind == Float32 || type->kind == Float64);
}
bool TypeChecker::is_bool(const ast::Type& type) const {
    using enum ast::TypeKind;
    return type && (type->kind == Bool);
}
bool TypeChecker::is_assignable(const ast::Type& target, const ast::Type& value) const {
    if(!target || !value) return false;
    if(ast::same_type(target, value)) return true;
    
    using enum ast::TypeKind;
    if(target->kind == Int64 && value->kind == Int32) return true;
    if(target->kind == Float64 && value->kind == Float32) return true;
    return false;
}
string TypeChecker::type_name(const ast::Type& type) const {
    if(!type) return "<unknown>";
    
    using enum ast::TypeKind;
    switch(type->kind) {
        case Void:      return "void";
        
        case Int32:     return "i32";
        case Int64:     return "int";

        case Float32:   return "f32";
        case Float64:   return "float";

        case Bool:      return "bool";
        
        case Char:      return "char";
        case Str:       return "str";

        case Ptr:       return "*" + type_name(type->inner);
        case Ref:       return "&" + type_name(type->inner);
        case Array:     return "[" + type_name(type->inner) + "]";

        case Custom:    return type->name;
    }

    return "<unknown>";
}
// --- Declarations & Statements ---

// --- Expressions ---

}