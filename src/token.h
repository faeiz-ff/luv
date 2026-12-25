#ifndef LUV_TOKEN_H
#define LUV_TOKEN_H

#include "utils/string_da.h"
#include <stddef.h>

typedef enum {
    LUV_TT_unknown,
    LUV_TT_identifier,
    LUV_TT_int_literal,
    LUV_TT_float_literal,
    LUV_TT_string_literal,
    LUV_TT_plus,
    LUV_TT_minus,
    LUV_TT_star,
    LUV_TT_slash,
    LUV_TT_modulus,
    LUV_TT_ampersand,
    LUV_TT_lbrace,
    LUV_TT_rbrace,
    LUV_TT_lparen,
    LUV_TT_rparen,
    LUV_TT_lsquare,
    LUV_TT_rsquare,
    LUV_TT_dot,
    LUV_TT_comma,
    LUV_TT_semicolon,
    LUV_TT_newline,
    LUV_TT_underscore,
    LUV_TT_equal,
    LUV_TT_equal_equal,
    LUV_TT_less,
    LUV_TT_less_equal,
    LUV_TT_less_less,
    LUV_TT_more,
    LUV_TT_more_equal,
    LUV_TT_more_more,
    LUV_TT_bang,
    LUV_TT_bang_equal,
    LUV_TT_and,
    LUV_TT_def,
    LUV_TT_for,
    LUV_TT_fun,
    LUV_TT_int,
    LUV_TT_bool,
    LUV_TT_not,
    LUV_TT_or,
    LUV_TT_nil,
    LUV_TT_str,
    LUV_TT_var,
    LUV_TT_true,
    LUV_TT_false,
    LUV_TT_eof,
} Luv_TokenType;

typedef struct {
    Luv_StringView lexeme;
    int x;
    int y;
    Luv_TokenType kind;
} Luv_Token;

Luv_TokenType luv_tok_key_or_id_from(Luv_StringView sv);

extern const char *Luv_TokenType_Lexeme[];

#endif
