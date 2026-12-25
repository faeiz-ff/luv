#include "parser.h"
#include "ast/expr.h"
#include "ast/stmt.h"
#include "ast/type.h"
#include "token.h"
#include "utils/arena.h"
#include "utils/common.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Luv_Parser luv_parser_init(Luv_Arena *arena, Luv_Tokens tokens)
{
    return (Luv_Parser){
        .arena = arena,
        .tokens = tokens,
        .index = 0,
        .is_at_end = false,
    };
}

static int expression(Luv_Parser *parser, Luv_AstExpr *dest);

static inline Luv_AstExpr *allocate_expr(Luv_Parser *parser)
{
    return luv_arena_malloc(parser->arena, sizeof(Luv_AstExpr));
}

static inline Luv_AstStmt *allocate_stmt(Luv_Parser *parser)
{
    return luv_arena_malloc(parser->arena, sizeof(Luv_AstStmt));
}

static inline Luv_AstType *allocate_type(Luv_Parser *parser)
{
    return luv_arena_malloc(parser->arena, sizeof(Luv_AstType));
}

static inline Luv_Token curr(Luv_Parser *parser)
{
    return parser->tokens.items[parser->index];
}

static inline void advance(Luv_Parser *parser)
{
    if (parser->index > parser->tokens.length - 1) {
        parser->is_at_end = true;
        return;
    } else {
        parser->index++;
    }
}

static inline void eat(Luv_Parser *parser, Luv_TokenType tt)
{
    if (parser->is_at_end) {
        LUV_TODO(handle eat at end);
    }

    if (curr(parser).kind != tt) {
        LUV_TODO(handle eat not the same as kind);
    }

    advance(parser);
}

static inline int matches(Luv_Parser *parser, size_t n, ...)
{
    va_list args;
    va_start(args, n);

    if (parser->is_at_end) {
        LUV_TODO(handle matches at end);
    }

    Luv_TokenType tt = curr(parser).kind;
    int match = 0;

    for (size_t i = 0; i < n; i++) {
        Luv_TokenType kind = (Luv_TokenType)va_arg(args, int);
        if (tt == kind) {
            match = 1;
            break;
        }
    }

    va_end(args);
    return match;
}

static int primary(Luv_Parser *parser, Luv_AstExpr *dest)
{
    Luv_Token tok = curr(parser);
    switch (tok.kind) {
    case LUV_TT_int_literal: {
        advance(parser);
        luv_ast_expr_set_int_literal(dest, tok);
        break;
    }
    case LUV_TT_true:
    case LUV_TT_false: {
        advance(parser);
        luv_ast_expr_set_bool_literal(dest, tok);
        break;
    }
    case LUV_TT_lparen: {
        advance(parser);

        Luv_AstExpr *inner_expr = allocate_expr(parser);

        int err = expression(parser, inner_expr);
        if (err != 0)
            return err;

        eat(parser, LUV_TT_rparen);

        luv_ast_expr_set_grouping(dest, inner_expr, tok);
        break;
    }
    default:
        fprintf(stderr, "unknown primary: %s\n", Luv_TokenType_Lexeme[tok.kind]);
        LUV_TODO(primary_unknown);
        // return 1;
    }

    return 0;
}

static int unary(Luv_Parser *parser, Luv_AstExpr *dest)
{
    if (matches(parser, 2, LUV_TT_minus, LUV_TT_not)) {
        Luv_Token tok = curr(parser);
        advance(parser);
        Luv_AstExpr *inner_expr = allocate_expr(parser);

        int err = unary(parser, inner_expr);
        if (err != 0)
            return err;

        luv_ast_expr_set_unary(dest, inner_expr, tok);
        return 0;
    }
    return primary(parser, dest);
}

static int factor(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = unary(parser, dest);
    if (err != 0)
        return err;

    while (matches(parser, 3, LUV_TT_star, LUV_TT_slash, LUV_TT_modulus)) {
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = unary(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    return 0;
}

static int term(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = factor(parser, dest);
    if (err != 0)
        return err;

    while (matches(parser, 2, LUV_TT_plus, LUV_TT_minus)) {
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = factor(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    return 0;
}

static int relational(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = term(parser, dest);
    if (err != 0)
        return err;

    int has_relational_expr = 0;

    if (matches(parser, 4, LUV_TT_more, LUV_TT_less, LUV_TT_more_equal, LUV_TT_less_equal)) {
        has_relational_expr = 1;
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = term(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    // Relational cannot be chained
    if (has_relational_expr &&
        matches(parser, 4, LUV_TT_more, LUV_TT_less, LUV_TT_more_equal, LUV_TT_less_equal)) {
        return 1;
    }

    return 0;
}

static int equality(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = relational(parser, dest);
    if (err != 0)
        return err;

    int has_equality_expr = 0;

    if (matches(parser, 2, LUV_TT_equal_equal, LUV_TT_bang_equal)) {
        has_equality_expr = 1;
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = relational(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    // Equality cannot be chained
    if (has_equality_expr && matches(parser, 2, LUV_TT_equal_equal, LUV_TT_bang_equal)) {
        return 1;
    }

    return 0;
}

static int and(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = equality(parser, dest);
    if (err != 0)
        return err;

    while (matches(parser, 1, LUV_TT_and)) {
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = equality(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    return 0;
}

static int or(Luv_Parser *parser, Luv_AstExpr *dest)
{
    int err = and(parser, dest);
    if (err != 0)
        return err;

    while (matches(parser, 1, LUV_TT_or)) {
        Luv_Token op = curr(parser);
        advance(parser);

        Luv_AstExpr *left = allocate_expr(parser);
        *left = *dest;

        Luv_AstExpr *right = allocate_expr(parser);
        int err = and(parser, right);
        if (err != 0)
            return err;

        luv_ast_expr_set_binary(dest, left, right, op);
    }

    return 0;
}

static int expression(Luv_Parser *parser, Luv_AstExpr *dest)
{
    return or(parser, dest);
}

static int type_expression(Luv_Parser *parser, Luv_AstType *dest)
{
    Luv_Token tok = curr(parser);
    switch (tok.kind) {
    case LUV_TT_bool:
    case LUV_TT_int: {
        Luv_Token tok = curr(parser);
        advance(parser);
        luv_ast_type_set_literal(dest, tok);
        break;
    }

    default: {
        fprintf(stderr, "unknown primary: %s\n", Luv_TokenType_Lexeme[tok.kind]);
        LUV_TODO(type_expression_unknown);
        // return 1;
    }
    }

    return 0;
}

static int var_decl(Luv_Parser *parser, Luv_AstStmt *dest)
{
    eat(parser, LUV_TT_var);
    if (!matches(parser, 1, LUV_TT_identifier))
        return 1;

    Luv_Token identifier = curr(parser);
    advance(parser);

    Luv_AstType *type = allocate_type(parser);
    bool is_typed = false;
    if (!matches(parser, 1, LUV_TT_equal)) {
        type_expression(parser, type);
        is_typed = true;
    }

    Luv_AstExpr *expr = NULL;
    bool is_assigned = false;
    if (!is_typed || matches(parser, 1, LUV_TT_equal)) {
        eat(parser, LUV_TT_equal);
        expr = allocate_expr(parser);
        if (expr == NULL)
            return 1;
        expression(parser, expr);
        is_assigned = true;
    }

    if (!is_assigned && !is_typed) {
        LUV_TODO(needs either a type or expr);
    }

    luv_ast_stmt_set_var_decl(dest, identifier, type, expr, is_typed, is_assigned);
    return 0;
}

static int statement(Luv_Parser *parser, Luv_AstStmt *dest)
{
    switch (curr(parser).kind) {
    case LUV_TT_var:
        return var_decl(parser, dest);
        break;
    default: {
        Luv_AstExpr *expr = allocate_expr(parser);
        if (!expr)
            return 1;

        int err = expression(parser, expr);
        if (err != 0)
            return 1;

        luv_ast_stmt_set_expr(dest, expr);
        break;
    }
    }
    return 0;
}

Luv_AstStmt *luv_parser_parse(Luv_Parser *parser)
{
    Luv_AstStmt *stmt = allocate_stmt(parser);
    int err = statement(parser, stmt);
    if (err != 0) {
        return NULL;
    }
    return stmt;
}
