#ifndef SYMBOL_TABLE_HPP
#define SYMBOL_TABLE_HPP

#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <cstddef>

#include "diagnostics.hpp"
#include "ast.hpp"

namespace lang {

struct VarSymbol {
    ast::Type type;
    bool is_const = false;
    SourceLocation loc;
};

struct FuncSymbol {
    std::vector<ast::Type> param_types;
    std::size_t required_params = 0; // without default value
    ast::Type return_type;
    SourceLocation loc;
};

struct Scope {
    std::unordered_map<std::string, VarSymbol> vars;
    std::unordered_map<std::string, FuncSymbol> funcs;
};

class SymbolTable {
private:
    std::vector<Scope> scopes; 
public:
    SymbolTable() { enter_scope(); }

    void enter_scope();
    void exit_scope();

    bool define_var(const std::string& name, VarSymbol symbol);
    const VarSymbol* lookup_var(const std::string& name) const;

    bool define_func(const std::string& name, FuncSymbol symbol);
    const FuncSymbol* lookup_func(const std::string& name) const;
};

}
#endif