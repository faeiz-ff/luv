#ifndef LUV_AST_TYPE_H
#define LUV_AST_TYPE_H

#include "../token.h"

typedef enum {
    LUV_AST_TYPE_literal,
    LUV_AST_TYPE_unary,
} Luv_AstTypeKind;

typedef struct Luv_AstType {
    Luv_AstTypeKind tag;
    union {
        Luv_Token literal;
        struct {
            Luv_Token op;
            struct Luv_AstType *inner;
        } unary;
    } as;
} Luv_AstType;

void _ast_type_debug(Luv_AstType *type, size_t n);

static inline void luv_ast_type_set_literal(Luv_AstType *dest, Luv_Token tok)
{
    dest->tag = LUV_AST_TYPE_literal;
    dest->as.literal = tok;
}

static inline void luv_ast_type_set_unary(Luv_AstType *dest, Luv_Token op, Luv_AstType *inner)
{
    dest->tag = LUV_AST_TYPE_unary;
    dest->as.unary.op = op;
    dest->as.unary.inner = inner;
}

#endif
