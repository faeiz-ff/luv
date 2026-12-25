#ifndef LUV_AST_STMT_H
#define LUV_AST_STMT_H

#include <stdbool.h>
#include "../token.h"
#include "expr.h"

typedef enum {
    LUV_AST_STMT_var_decl,
    LUV_AST_STMT_expr,
} Luv_AstStmtKind;

typedef struct Luv_AstStmt {
    Luv_AstStmtKind tag;
    union {
        struct {
            Luv_Token identifier;
            Luv_Token type; // TODO: needs a type expression
            Luv_AstExpr *expr;
            bool is_typed, is_assigned;
        } var_decl;
        Luv_AstExpr *expr;
    } as;
} Luv_AstStmt;

void _stmt_debug(Luv_AstStmt *stmt, size_t n);

static inline void luv_ast_stmt_set_var_decl(Luv_AstStmt *dest, Luv_Token identifier,
                                             Luv_Token type, Luv_AstExpr *expr, bool is_typed,
                                             bool is_assigned)
{
    dest->tag = LUV_AST_STMT_var_decl;
    dest->as.var_decl.identifier = identifier;
    dest->as.var_decl.type = type;
    dest->as.var_decl.expr = expr;
    dest->as.var_decl.is_typed = is_typed;
    dest->as.var_decl.is_assigned = is_assigned;
}

static inline void luv_ast_stmt_set_expr(Luv_AstStmt *dest, Luv_AstExpr *expr)
{
    dest->tag = LUV_AST_STMT_expr;
    dest->as.expr = expr;
}

#endif
