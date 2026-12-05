#include "semantic/type_checker.hpp"

#include <variant>
#include <limits>
#include <utility>

using std::holds_alternative;
using std::string;
using std::move;
using std::numeric_limits;

namespace lang {

void TypeChecker::check(ast::Program& program) {
    // Register top-level funcs
    for(const auto& func: program.functions) {
        declare_func(func);
    }

    // Global vars
    for(auto& global: program.globals) {
        check_var_decl(global);
    }

    // Func bodies
    for(auto& func: program.functions) {
        check_func_decl(func);
    }
}

void TypeChecker::error(SourceLocation loc, string message) const {
    diagnostics.report(
        Stage::Semantic,
        loc,
        move(message)
    );
}

// --- Type Helpers ---
bool TypeChecker::is_numeric(const ast::Type& type) const {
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
void TypeChecker::declare_func(const ast::FuncDecl& func) {
    FuncSymbol symbol;
    symbol.return_type = func.return_type;
    symbol.loc = func.loc;

    bool saw_default = false;
    for(const auto& param: func.params) {
        if(!param.type) {
            error(param.loc, "Parameter '" + param.name + "' must have an explicit type");
        }

        if(param.init) {
            saw_default = true;
        } else if(saw_default) {
            error(param.loc, "Non-default parameter '" + param.name + "' cannot follow default parameter");
        } else {
            symbol.required_params++;
        }
        symbol.param_types.push_back(param.type);
    }

    if(!symbols.define_func(func.name, move(symbol))) {
        error(func.loc, "Redifinition of function '" + func.name + "'");
    }
}
void TypeChecker::check_func_decl(ast::FuncDecl& func) {
    symbols.enter_scope();
    ast::Type prev_return = current_return_type;
    current_return_type = func.return_type;

    for(auto& param: func.params) {
        if(param.init && param.type) {
            ast::Type init_type = check_expr(*param.init, param.type);
            if(init_type && !is_assignable(param.type, init_type)) {
                error(param.loc, "Default value of type '" + type_name(init_type) + 
                                 "' cannot be assigned to parameter '" + param.name + 
                                 "' of type '" + type_name(param.type) + "'");
            }
        }
        if(!symbols.define_var(param.name, VarSymbol{param.type, param.is_const, param.loc})) {
            error(param.loc, "Duplicate parameter name '" + param.name + "'");
        }
    }

    check_block(func.body, false);

    current_return_type = prev_return;
    symbols.exit_scope();
}
void TypeChecker::check_var_decl(ast::VarDecl& decl) {
        if (decl.type && decl.type->kind == ast::TypeKind::Void) {
        error(decl.loc, "Variable '" + decl.name + "' cannot have type 'void'");
    }

    if (!decl.type && !decl.init) {
        error(decl.loc, "Cannot infer type of '" + decl.name + "' without an initializer");
        return;
    }

    if (decl.is_const && !decl.init) {
        error(decl.loc, "Constant '" + decl.name + "' must be initialized");
    }

    if (decl.init) {
        ast::Type init_type = check_expr(*decl.init, decl.type);
        if (!decl.type) {
            decl.type = init_type; // Infer "auto" type on the AST node
        } else if (init_type && !is_assignable(decl.type, init_type)) {
            error(decl.loc, "Cannot initialize variable '" + decl.name + "' of type '" +
                            type_name(decl.type) + "' with '" + type_name(init_type) + "'");
        }
    }

    if (!symbols.define_var(decl.name, VarSymbol{decl.type, decl.is_const, decl.loc})) {
        error(decl.loc, "Redefinition of variable '" + decl.name + "' in the same scope");
    }
}
void TypeChecker::check_block(ast::BlockStmt& block, bool create_scope) {
    if(create_scope) symbols.enter_scope();
    for(auto& stmt: block.stmts) {
        if(stmt) check_stmt(*stmt);
    }
    if(create_scope) symbols.exit_scope();
}
void TypeChecker::check_stmt(ast::Stmt& stmt) {
    if(auto* var_decl = dynamic_cast<ast::VarDecl*>(&stmt)) return check_var_decl(*var_decl);
    if(auto* func_decl = dynamic_cast<ast::FuncDecl*>(&stmt)) {
        declare_func(*func_decl);
        return check_func_decl(*func_decl);
    }

    if (auto* block = dynamic_cast<ast::BlockStmt*>(&stmt))      return check_block(*block, true);
    if (auto* assign = dynamic_cast<ast::AssignStmt*>(&stmt))    return check_assign(*assign);
    if (auto* ret = dynamic_cast<ast::ReturnStmt*>(&stmt))       return check_return(*ret);
    if (auto* if_stmt = dynamic_cast<ast::IfStmt*>(&stmt))       return check_if(*if_stmt);
    if (auto* while_stmt = dynamic_cast<ast::WhileStmt*>(&stmt)) return check_while(*while_stmt);
    if (auto* for_stmt = dynamic_cast<ast::ForStmt*>(&stmt))     return check_for(*for_stmt);
    if (auto* loop_stmt = dynamic_cast<ast::LoopStmt*>(&stmt))   return check_loop(*loop_stmt);
    if (auto* expr_stmt = dynamic_cast<ast::ExprStmt*>(&stmt)) {
        if (expr_stmt->expr) check_expr(*expr_stmt->expr);
        return;
    }
    if (dynamic_cast<ast::BreakStmt*>(&stmt) || dynamic_cast<ast::ContinueStmt*>(&stmt)) {
        if (loop_depth == 0) {
            error(stmt.loc, "'break' or 'continue' used outside of a loop");
        }
        return;
    }
}
void TypeChecker::check_assign(ast::AssignStmt& stmt) {
    if (!stmt.target || !stmt.value) return;

    if (auto* var = dynamic_cast<ast::VarExpr*>(stmt.target.get())) {
        const VarSymbol* symbol = symbols.lookup_var(var->name);
        if (!symbol) {
            error(var->loc, "Undefined variable '" + var->name + "'");
            return;
        }
        if (symbol->is_const) {
            error(stmt.loc, "Cannot assign to constant '" + var->name + "'");
        }
    } else if (auto* unary = dynamic_cast<ast::UnaryExpr*>(stmt.target.get())) {
        if (unary->op != TokenType::Star) {
            error(stmt.loc, "Invalid assignment target");
            return;
        }
    } else {
        error(stmt.loc, "Invalid assignment target");
        return;
    }

    ast::Type target_type = check_expr(*stmt.target);
    ast::Type value_type = check_expr(*stmt.value, target_type);

    if (target_type && value_type && !is_assignable(target_type, value_type)) {
        error(stmt.loc, "Cannot assign '" + type_name(value_type) + "' to '" + type_name(target_type) + "'");
    }
}
void TypeChecker::check_return(ast::ReturnStmt& stmt) {
    if (!current_return_type) {
        error(stmt.loc, "'return' outside of function");
        return;
    }

    if (current_return_type->kind == ast::TypeKind::Void) {
        if (stmt.value) {
            error(stmt.loc, "Void function cannot return a value");
        }
        return;
    }

    if (!stmt.value) {
        error(stmt.loc, "Non-void function must return a value of type '" + type_name(current_return_type) + "'");
        return;
    }

    ast::Type value_type = check_expr(*stmt.value, current_return_type);
    if (value_type && !is_assignable(current_return_type, value_type)) {
        error(stmt.loc, "Return type mismatch: expected '" + type_name(current_return_type) +
                        "', got '" + type_name(value_type) + "'");
    }
}
void TypeChecker::check_if(ast::IfStmt& stmt) {
    ast::Type cond_type = check_expr(*stmt.cond);
    if (cond_type && !is_bool(cond_type)) {
        error(stmt.cond->loc, "'if' condition must be 'bool', got '" + type_name(cond_type) + "'");
    }
    check_block(stmt.then_branch, true);
    if (stmt.else_branch) check_stmt(*stmt.else_branch);
}
void TypeChecker::check_while(ast::WhileStmt& stmt) {
    ast::Type cond_type = check_expr(*stmt.cond);
    if (cond_type && !is_bool(cond_type)) {
        error(stmt.cond->loc, "'while' condition must be 'bool', got '" + type_name(cond_type) + "'");
    }
    loop_depth++;
    check_block(stmt.body, true);
    loop_depth--;
}
void TypeChecker::check_for(ast::ForStmt& stmt) {
    ast::Type start_type = check_expr(*stmt.start);
    ast::Type end_type = check_expr(*stmt.end);
    ast::Type step_type = check_expr(*stmt.step);

    if ((start_type && !is_integer(start_type)) ||
        (end_type && !is_integer(end_type)) ||
        (step_type && !is_integer(step_type))) {
        error(stmt.loc, "'for' range bounds and step must be integers");
    }

    symbols.enter_scope();
    symbols.define_var(stmt.var_name, VarSymbol{ast::make_type(ast::TypeKind::Int64), true, stmt.loc});
    loop_depth++;
    check_block(stmt.body, false);
    loop_depth--;
    symbols.exit_scope();
}
void TypeChecker::check_loop(ast::LoopStmt& stmt) {
    loop_depth++;
    check_block(stmt.body, true);
    loop_depth--;
}

// --- Expressions ---
ast::Type TypeChecker::check_expr(ast::Expr& expr, const ast::Type& expected) {
    ast::Type result = nullptr;

    if (auto* lit = dynamic_cast<ast::LiteralExpr*>(&expr))     result = check_literal(*lit, expected);
    else if (auto* var = dynamic_cast<ast::VarExpr*>(&expr))    result = check_var(*var);
    else if (auto* un = dynamic_cast<ast::UnaryExpr*>(&expr))   result = check_unary(*un);
    else if (auto* bin = dynamic_cast<ast::BinaryExpr*>(&expr)) result = check_binary(*bin);
    else if (auto* call = dynamic_cast<ast::CallExpr*>(&expr))  result = check_call(*call);

    expr.type = result;
    return result;
}
ast::Type TypeChecker::check_literal(ast::LiteralExpr& expr, const ast::Type& expected) {
    using enum ast::TypeKind;
    if (holds_alternative<bool>(expr.value))        return ast::make_type(Bool);
    if (holds_alternative<char>(expr.value))        return ast::make_type(Char);
    if (holds_alternative<string>(expr.value))      return ast::make_type(Str);

    if (auto* val = std::get_if<int64_t>(&expr.value)) {
        if (expected && expected->kind == Int32) {
            if (*val < numeric_limits<int32_t>::min() || *val > numeric_limits<int32_t>::max()) {
                error(expr.loc, "Integer literal out of range for 'i32'");
            }
            return ast::make_type(Int32);
        }
        return ast::make_type(Int64);
    }

    if (auto* val = std::get_if<double>(&expr.value)) {
        if (expected && expected->kind == Float32) {
            if (*val < -static_cast<double>(numeric_limits<float>::max()) ||
                *val >  static_cast<double>(numeric_limits<float>::max())) {
                error(expr.loc, "Float literal out of range for 'f32'");
            }
            return ast::make_type(Float32);
        }
        return ast::make_type(Float64);
    }

    return nullptr;
}
ast::Type TypeChecker::check_var(ast::VarExpr& expr) {
    const VarSymbol* symbol = symbols.lookup_var(expr.name);
    if (!symbol) {
        error(expr.loc, "Undefined variable '" + expr.name + "'");
        return nullptr;
    }
    return symbol->type;
}
ast::Type TypeChecker::check_unary(ast::UnaryExpr& expr) {
    ast::Type operand_type = check_expr(*expr.operand);
    if (!operand_type) return nullptr;

    switch (expr.op) {
        case TokenType::Minus:
            if (!is_numeric(operand_type)) {
                error(expr.loc, "Unary '-' requires numeric operand, got '" + type_name(operand_type) + "'");
                return nullptr;
            }
            return operand_type;

        case TokenType::Bang:
            if (!is_bool(operand_type)) {
                error(expr.loc, "Unary '!' requires 'bool' operand, got '" + type_name(operand_type) + "'");
                return nullptr;
            }
            return ast::make_type(ast::TypeKind::Bool);

        case TokenType::Ampersand:
            if (!dynamic_cast<ast::VarExpr*>(expr.operand.get())) {
                error(expr.loc, "Cannot take address of non-lvalue expression");
                return nullptr;
            }
            return ast::make_ptr(operand_type);

        case TokenType::Star:
            if (operand_type->kind != ast::TypeKind::Ptr && operand_type->kind != ast::TypeKind::Ref) {
                error(expr.loc, "Cannot dereference non-pointer type '" + type_name(operand_type) + "'");
                return nullptr;
            }
            return operand_type->inner;

        default:
            return nullptr;
    }
}
ast::Type TypeChecker::check_binary(ast::BinaryExpr& expr) {
    ast::Type left_type = check_expr(*expr.left);
    ast::Type right_type = check_expr(*expr.right, left_type);
    if (!left_type || !right_type) return nullptr;

    switch (expr.op) {
        case TokenType::Plus:
        case TokenType::Minus:
        case TokenType::Star:
        case TokenType::Slash:
            if (!is_numeric(left_type) || !is_numeric(right_type)) {
                error(expr.loc, "Arithmetic operators require numeric operands");
                return nullptr;
            }
            if (!ast::same_type(left_type, right_type)) {
                error(expr.loc, "Mismatched operand types '" + type_name(left_type) +
                                "' and '" + type_name(right_type) + "'");
                return nullptr;
            }
            return left_type;

        case TokenType::Percent:
            if (!is_integer(left_type) || !is_integer(right_type) || !ast::same_type(left_type, right_type)) {
                error(expr.loc, "Operator '%' requires matching integer operands");
                return nullptr;
            }
            return left_type;

        case TokenType::Less:
        case TokenType::LessEqual:
        case TokenType::Greater:
        case TokenType::GreaterEqual:
            if (!is_numeric(left_type) || !ast::same_type(left_type, right_type)) {
                error(expr.loc, "Comparison requires matching numeric operands");
                return nullptr;
            }
            return ast::make_type(ast::TypeKind::Bool);

        case TokenType::EqualEqual:
        case TokenType::BangEqual:
            if (!ast::same_type(left_type, right_type)) {
                error(expr.loc, "Cannot compare '" + type_name(left_type) + "' and '" + type_name(right_type) + "'");
                return nullptr;
            }
            return ast::make_type(ast::TypeKind::Bool);

        default:
            return nullptr;
    }
}
ast::Type TypeChecker::check_call(ast::CallExpr& expr) {
    auto* callee_var = dynamic_cast<ast::VarExpr*>(expr.callee.get());
    if (!callee_var) {
        error(expr.loc, "Callee must be a function name");
        return nullptr;
    }

    const FuncSymbol* func = symbols.lookup_func(callee_var->name);
    if (!func) {
        error(expr.loc, "Undefined function '" + callee_var->name + "'");
        return nullptr;
    }

    if (expr.args.size() < func->required_params || expr.args.size() > func->param_types.size()) {
        error(expr.loc, "Function '" + callee_var->name + "' expects " +
                        std::to_string(func->required_params) + " arguments, got " +
                        std::to_string(expr.args.size()));
        return func->return_type;
    }

    for (std::size_t i = 0; i < expr.args.size(); ++i) {
        ast::Type arg_type = check_expr(*expr.args[i], func->param_types[i]);
        if (arg_type && !is_assignable(func->param_types[i], arg_type)) {
            error(expr.args[i]->loc, "Argument " + std::to_string(i + 1) + " of '" + callee_var->name +
                                     "': expected '" + type_name(func->param_types[i]) +
                                     "', got '" + type_name(arg_type) + "'");
        }
    }

    return func->return_type;
}

}