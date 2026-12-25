#include "type.h"
#include "../token.h"
#include "expr.h"
#include <stdio.h>

// idk how temporary this is, but its nice
#define NUDGE(what)                                                                                \
    do {                                                                                           \
        for (size_t i = 0; i < n; i++)                                                             \
            printf(" ");                                                                           \
        what;                                                                                      \
    } while (0)

#define NUDGE_TWO(what)                                                                            \
    do {                                                                                           \
        for (size_t i = 0; i < n * 2 + 1; i++)                                                     \
            printf(" ");                                                                           \
        what;                                                                                      \
    } while (0)

void _ast_type_debug(Luv_AstType *type, size_t n)
{
    switch (type->tag) {
    case LUV_AST_TYPE_literal: {
        NUDGE(printf("type_literal: %.*s \n", (int)type->as.literal.lexeme.length,
                     type->as.literal.lexeme.items));
        break;
    }
    case LUV_AST_TYPE_unary: {
        NUDGE(printf("type_unary: \n"));
        NUDGE_TWO(printf("op: %.*s", (int)type->as.unary.op.lexeme.length,
                         type->as.unary.op.lexeme.items));
        NUDGE_TWO(printf("inner: \n"));
        NUDGE_TWO(_ast_type_debug(type->as.unary.inner, n + 1));
        break;
    }

    default:
        LUV_UNREACHABLE(stmt debug print);
    }
}

#undef NUDGE
#undef NUDGE_TWO
