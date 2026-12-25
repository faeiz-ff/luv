#ifndef LUV_PARSER_H
#define LUV_PARSER_H

#include "ast/expr.h"
#include "ast/stmt.h"
#include "lexer.h"
#include "utils/allocator.h"
#include "utils/arena.h"
#include <stdbool.h>

typedef struct {
    Luv_Arena *arena;
    Luv_Tokens tokens;
    size_t index;
    bool is_at_end;
} Luv_Parser;

Luv_Parser luv_parser_init(Luv_Arena *arena, Luv_Tokens tokens);
Luv_AstStmt *luv_parser_parse(Luv_Parser *parser);

#endif
