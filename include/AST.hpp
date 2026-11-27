#ifndef AST
#define AST

struct Expr { virtual ~Expr() = default; };
struct Stmt { virtual ~Stmt() = default; };

#endif