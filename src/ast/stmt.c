#include "stmt.h"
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

void _ast_stmt_debug(Luv_AstStmt *stmt, size_t n)
{
    switch (stmt->tag) {
    case LUV_AST_STMT_var_decl: {
        NUDGE(printf("var_decl: \n"));
        NUDGE_TWO(printf("id: %.*s\n", (int)stmt->as.var_decl.identifier.lexeme.length,
                         stmt->as.var_decl.identifier.lexeme.items));
        if (stmt->as.var_decl.is_typed)
            NUDGE_TWO(printf("type: %s\n", Luv_TokenType_Lexeme[stmt->as.var_decl.type.kind]));
        if (stmt->as.var_decl.is_assigned) {
            NUDGE_TWO(printf("expr: \n"));
            NUDGE_TWO(_ast_expr_debug(stmt->as.var_decl.expr, n + 1));
        }
        break;
    }
    case LUV_AST_STMT_expr: {
        NUDGE(printf("stmt_expr: \n"));
        NUDGE_TWO(_ast_expr_debug(stmt->as.expr, n + 1));
        break;
    }

    default:
        LUV_UNREACHABLE(stmt debug print);
    }
}

#undef NUDGE
#undef NUDGE_TWO
