#include "token.h"

Luv_TokenType luv_tok_key_or_id_from(Luv_StringView sv)
{
    // Probably o(n) but idc rn
#define ASSIGN_IF_EQUAL(what)                                                                      \
    if (strncmp(sv.items, #what, strlen(#what)) == 0 && (type = LUV_TT_##what))                    \
    break

    Luv_TokenType type = LUV_TT_identifier;

    switch (sv.length) {
    case 2:
        ASSIGN_IF_EQUAL(or);
        break;
    case 3:
        switch (*sv.items) {
        case 'a':
            ASSIGN_IF_EQUAL(and);
            break;
        case 'd':
            ASSIGN_IF_EQUAL(def);
            break;
        case 'f':
            ASSIGN_IF_EQUAL(fun);
            ASSIGN_IF_EQUAL(for);
            break;
        case 'i':
            ASSIGN_IF_EQUAL(int);
            break;
        case 'n':
            ASSIGN_IF_EQUAL(not);
            ASSIGN_IF_EQUAL(nil);
            break;
        case 's':
            ASSIGN_IF_EQUAL(str);
            break;
        case 'v':
            ASSIGN_IF_EQUAL(var);
            break;
        }
        break;
    case 4:
        switch (*sv.items) {
        case 'b':
            ASSIGN_IF_EQUAL(bool);
            break;
        case 't':
            ASSIGN_IF_EQUAL(true);
            break;
        }
        break;
    case 5:
        switch (*sv.items) {
        case 'f':
            ASSIGN_IF_EQUAL(false);
            break;
        }
        break;
    }

    return type;
#undef ASSIGN_IF_EQUAL
}

const char *Luv_TokenType_Lexeme[] = {
    [LUV_TT_unknown] = "unknown",
    [LUV_TT_identifier] = "identifier",
    [LUV_TT_int_literal] = "int_literal",
    [LUV_TT_float_literal] = "float_literal",
    [LUV_TT_string_literal] = "string_literal",
    [LUV_TT_plus] = "plus",
    [LUV_TT_minus] = "minus",
    [LUV_TT_star] = "star",
    [LUV_TT_slash] = "slash",
    [LUV_TT_modulus] = "modulus",
    [LUV_TT_ampersand] = "ampersand",
    [LUV_TT_lbrace] = "lbrace",
    [LUV_TT_rbrace] = "rbrace",
    [LUV_TT_lparen] = "lparen",
    [LUV_TT_rparen] = "rparen",
    [LUV_TT_lsquare] = "lsquare",
    [LUV_TT_rsquare] = "rsquare",
    [LUV_TT_dot] = "dot",
    [LUV_TT_comma] = "comma",
    [LUV_TT_semicolon] = "semicolon",
    [LUV_TT_newline] = "newline",
    [LUV_TT_underscore] = "underscore",
    [LUV_TT_equal] = "equal",
    [LUV_TT_equal_equal] = "equal_equal",
    [LUV_TT_less] = "less",
    [LUV_TT_less_equal] = "less_equal",
    [LUV_TT_less_less] = "less_less",
    [LUV_TT_more] = "more",
    [LUV_TT_more_equal] = "more_equal",
    [LUV_TT_more_more] = "more_more",
    [LUV_TT_bang] = "bang",
    [LUV_TT_bang_equal] = "bang_equal",
    [LUV_TT_and] = "and",
    [LUV_TT_def] = "def",
    [LUV_TT_for] = "for",
    [LUV_TT_fun] = "fun",
    [LUV_TT_int] = "int",
    [LUV_TT_bool] = "bool",
    [LUV_TT_not] = "not",
    [LUV_TT_or] = "or",
    [LUV_TT_nil] = "nil",
    [LUV_TT_str] = "str",
    [LUV_TT_var] = "var",
    [LUV_TT_true] = "true",
    [LUV_TT_false] = "false",
    [LUV_TT_eof] = "eof",
};
