#ifndef LUV_TYPECHECKER_H
#define LUV_TYPECHECKER_H

#include "ast/expr.h"

typedef enum {
    LUV_TYPE_bool,
    LUV_TYPE_int32,
} Luv_Type;

int luv_type_infer_expr(Luv_Expr *expr, Luv_Type *dest);

extern const char *Luv_Type_Lexeme[];

#endif
