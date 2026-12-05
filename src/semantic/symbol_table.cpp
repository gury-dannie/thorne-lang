#include <cassert>
#include <utility>

#include "semantic/symbol_table.hpp"

using std::string;
using std::string_view;
using std::move;

namespace lang {

void SymbolTable::enter_scope() {
    scopes.emplace_back();
}

void SymbolTable::exit_scope() {
    assert(scopes.size() > 1 && "Cannot exit global scope");
    if(scopes.size() <= 1) return;
    scopes.pop_back();
}

bool SymbolTable::define_var(const string& name, VarSymbol symbol) {
    auto& current = scopes.back().vars;
    if(current.contains(name)) return false;
    current.emplace(name, move(symbol));
    return true;
}
const VarSymbol* SymbolTable::lookup_var(const string& name) const {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->vars.find(string(name));
        if (found != it->vars.end()) return &found->second;
    }
    return nullptr;
}

bool SymbolTable::define_func(const string& name, FuncSymbol symbol) {
    auto& current = scopes.back().funcs;
    if(current.contains(name)) return false;
    current.emplace(name, move(symbol));
    return true;
}
const FuncSymbol* SymbolTable::lookup_func(const string& name) const {
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->funcs.find(string(name));
        if (found != it->funcs.end()) return &found->second;
    }
    return nullptr;
}

}