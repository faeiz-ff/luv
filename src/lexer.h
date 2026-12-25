#ifndef LUV_LEXER_H
#define LUV_LEXER_H

#include "token.h"
#include "utils/da.h"
#include <stddef.h>
#include <stdbool.h>

typedef Luv_DynamicArray(Luv_Token) Luv_Tokens;

typedef struct {
    Luv_StringView code;
    Luv_Tokens tokens;
    Luv_Allocator allocator;
    size_t index;
    int x_offset;
    int line_number;
    bool is_at_end;
    bool will_insert_newline;
} Luv_Lexer;

Luv_Lexer luv_lexer_init(Luv_Allocator al);
int luv_lexer_lex(Luv_Lexer *lexer, Luv_Token *tok);
int luv_lexer_lex_all(Luv_Lexer *lexer, Luv_StringView sv);

#endif
