#ifndef LUV_AST_EXPR_H
#define LUV_AST_EXPR_H

#include <stddef.h>
#include <stdint.h>
#include "../token.h"

typedef enum {
    LUV_AST_EXPR_int_literal,
    LUV_AST_EXPR_bool_literal,
    LUV_AST_EXPR_binary,
    LUV_AST_EXPR_unary,
    LUV_AST_EXPR_grouping,
} Luv_AstExprKind;

typedef struct Luv_AstExpr {
    Luv_AstExprKind tag;
    union {
        Luv_Token int_literal;

        Luv_Token bool_literal;

        struct {
            struct Luv_AstExpr *left;
            struct Luv_AstExpr *right;
            Luv_Token op;
        } binary;

        struct {
            struct Luv_AstExpr *expr;
            Luv_Token op;
        } unary;

        struct {
            struct Luv_AstExpr *expr;
            Luv_Token lparen;
        } grouping;

    } as;
} Luv_AstExpr;

void _ast_expr_debug(Luv_AstExpr *expr, size_t n);

static inline void luv_ast_expr_set_int_literal(Luv_AstExpr *dest, Luv_Token tok)
{
    dest->tag = LUV_AST_EXPR_int_literal;
    dest->as.int_literal = tok;
}

static inline void luv_ast_expr_set_bool_literal(Luv_AstExpr *dest, Luv_Token tok)
{
    dest->tag = LUV_AST_EXPR_bool_literal;
    dest->as.int_literal = tok;
}

static inline void luv_ast_expr_set_binary(Luv_AstExpr *dest, Luv_AstExpr *left, Luv_AstExpr *right,
                                           Luv_Token op)
{
    dest->tag = LUV_AST_EXPR_binary;
    dest->as.binary.left = left;
    dest->as.binary.right = right;
    dest->as.binary.op = op;
}

static inline void luv_ast_expr_set_unary(Luv_AstExpr *dest, Luv_AstExpr *expr, Luv_Token op)
{
    dest->tag = LUV_AST_EXPR_unary;
    dest->as.unary.expr = expr;
    dest->as.unary.op = op;
}

static inline void luv_ast_expr_set_grouping(Luv_AstExpr *dest, Luv_AstExpr *expr, Luv_Token lparen)
{
    dest->tag = LUV_AST_EXPR_grouping;
    dest->as.grouping.expr = expr;
    dest->as.grouping.lparen = lparen;
}

#endif
