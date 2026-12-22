#ifndef LUV_PARSER_H
#define LUV_PARSER_H

#include "ast.h"
#include "lexer.h"
#include "utils/allocator.h"

typedef struct {
    Luv_Allocator allocator;
    Luv_Tokens tokens;
    size_t index;
    int is_at_end;
} Luv_Parser;

Luv_Parser luv_parser_init(Luv_Allocator al, Luv_Tokens tokens);
Luv_Expr *luv_parser_parse(Luv_Parser *parser);

#endif
