#include "ast.h"
#include "token.h"
#include <stdio.h>

void _expr_debug(Luv_Expr *expr, size_t n)
{
    // idk how temporary this is, but its nice
#define NUDGE(what)                                                                                \
    do {                                                                                           \
        for (size_t i = 0; i < n; i++)                                                             \
            printf(" ");                                                                           \
        what;                                                                                      \
    } while (0)

#define NUDGE_TWO(what)                                                                            \
    do {                                                                                           \
        for (size_t i = 0; i < n * 2 + 2; i++)                                                     \
            printf(" ");                                                                           \
        what;                                                                                      \
    } while (0)

    switch (expr->tag) {
    case LUV_EXPR_int_literal: {
        Luv_Token tok = expr->as.int_literal;
        NUDGE(printf("int_literal: %.*s\n", (int)tok.lexeme.length, tok.lexeme.items));
        break;
    }

    case LUV_EXPR_bool_literal: {
        Luv_Token tok = expr->as.bool_literal;
        NUDGE(printf("bool_literal: %.*s\n", (int)tok.lexeme.length, tok.lexeme.items));
        break;
    }

    case LUV_EXPR_binary: {
        NUDGE(printf("binary:\n"));
        NUDGE_TWO(printf("op: %s\n", Luv_TokenType_Lexeme[expr->as.binary.op.kind]));
        NUDGE(_expr_debug(expr->as.binary.left, n + 2));
        NUDGE(_expr_debug(expr->as.binary.right, n + 2));
        break;
    }

    case LUV_EXPR_unary: {
        NUDGE(printf("unary:\n"));
        NUDGE_TWO(printf("op: %s\n", Luv_TokenType_Lexeme[expr->as.unary.op.kind]));
        NUDGE(_expr_debug(expr->as.unary.expr, n + 2));
        break;
    }

    case LUV_EXPR_grouping: {
        NUDGE(printf("grouping: \n"));
        NUDGE(_expr_debug(expr->as.grouping.expr, n + 2));
        break;
    }

    default:
        LUV_UNREACHABLE(expr debug print);
    }

#undef NUDGE
#undef NUDGE_TWO
}
