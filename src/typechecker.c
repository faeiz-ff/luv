#include "typechecker.h"
#include "ast/expr.h"
#include "token.h"
#include "utils/common.h"

const char *Luv_Type_Lexeme[] = {
    [LUV_TYPE_bool] = "bool",
    [LUV_TYPE_int32] = "int32",
};

static int is_numeric(Luv_Type type)
{
    switch (type) {
    case LUV_TYPE_int32:
        return 1;
    default:
        return 0;
    }
}

int luv_type_infer_unary(Luv_Expr *expr, Luv_Type *dest)
{
    Luv_Type node;
    int err = luv_type_infer_expr(expr->as.unary.expr, &node);
    if (err != 0)
        return err;

    switch (expr->as.unary.op.kind) {
    case LUV_TT_minus: {
        if (node == LUV_TYPE_int32) {
            *dest = LUV_TYPE_int32;
            return 0;
        }
        return 1;
    }
    case LUV_TT_not: {
        if (node == LUV_TYPE_bool) {
            *dest = LUV_TYPE_bool;
            return 0;
        }
        return 1;
    }
    default:
        LUV_UNREACHABLE(unary_op_kind);
    }
}

int luv_type_infer_binary(Luv_Expr *expr, Luv_Type *dest)
{
    Luv_Type lhs, rhs;
    int err = luv_type_infer_expr(expr->as.binary.left, &lhs);
    if (err != 0)
        return err;

    err = luv_type_infer_expr(expr->as.binary.right, &rhs);
    if (err != 0)
        return err;

    switch (expr->as.binary.op.kind) {
    case LUV_TT_plus:
    case LUV_TT_minus:
    case LUV_TT_star:
    case LUV_TT_slash:
    case LUV_TT_modulus: {
        if (is_numeric(rhs) && is_numeric(lhs) && lhs == rhs) {
            *dest = LUV_TYPE_int32;
            return 0;
        }
        return 1;
    }
    case LUV_TT_more:
    case LUV_TT_less:
    case LUV_TT_more_equal:
    case LUV_TT_less_equal: {
        if (is_numeric(rhs) && is_numeric(lhs) && lhs == rhs) {
            *dest = LUV_TYPE_bool;
            return 0;
        }
        return 1;
    }

    case LUV_TT_and:
    case LUV_TT_or: {
        if (lhs == rhs && lhs == LUV_TYPE_bool) {
            *dest = LUV_TYPE_bool;
            return 0;
        }
        return 1;
    }

    case LUV_TT_equal_equal:
    case LUV_TT_bang_equal: {
        if (lhs == rhs) {
            *dest = LUV_TYPE_bool;
            return 0;
        } else {
            return 1;
        }
        break;
    }

    default:
        LUV_UNREACHABLE(binary_op_kind);
    }
}

int luv_type_infer_expr(Luv_Expr *expr, Luv_Type *dest)
{
    switch (expr->tag) {
    case LUV_EXPR_int_literal:
        *dest = LUV_TYPE_int32;
        return 0;
    case LUV_EXPR_bool_literal:
        *dest = LUV_TYPE_bool;
        return 0;
    case LUV_EXPR_grouping:
        return luv_type_infer_expr(expr->as.grouping.expr, dest);
    case LUV_EXPR_unary:
        return luv_type_infer_unary(expr, dest);
    case LUV_EXPR_binary:
        return luv_type_infer_binary(expr, dest);
    default:
        LUV_UNREACHABLE(type_infer_tag);
    }
}
