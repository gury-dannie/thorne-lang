#ifndef TYPE_CHECKER_HPP
#define TYPE_CHECKER_HPP

#include <cstddef>
#include <string>

#include "ast.hpp"
#include "diagnostics.hpp"
#include "semantic/symbol_table.hpp"

namespace lang {

class TypeChecker {
private:
    DiagnosticEngine& diagnostics;
    SymbolTable symbols;

    ast::Type current_return_type = nullptr;
    std::size_t loop_depth = 0;

    void error(SourceLocation loc, std::string message) const;
    // --- Type Helpers ---
    // ast::same_type - for type checking
    bool is_numberic(const ast::Type& type) const;
    bool is_integer(const ast::Type& type) const;
    bool is_float(const ast::Type& type) const;
    bool is_bool(const ast::Type& type) const;
    bool is_assignable(const ast::Type& type, const ast::Type& value) const;
    std::string type_name(const ast::Type& type) const;

    // --- Declarations & Statements ---

    // --- Expressions ---
public:
    explicit TypeChecker(DiagnosticEngine& diagnostics) 
        : diagnostics(diagnostics) {}
    
    void check(ast::Program& program);
};

}
#endif