#include "lexer.h"
#include "token.h"
#include "utils/common.h"
#include "utils/da.h"
#include "utils/string_da.h"
#include <stddef.h>
#include <stdio.h>

Luv_Lexer luv_lexer_init(Luv_Allocator al)
{
    return (Luv_Lexer){
        .code = (Luv_StringView){0},
        .index = 0,
        .line_number = 1,
        .is_at_end = false,
        .allocator = al,
        .tokens = {0},
    };
}

static int is_ascii_whitespace(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\v' || ch == '\f';
}

static int is_ascii_numeric(char ch)
{
    return ch >= '0' && ch <= '9';
}

static int is_ascii_letters(char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

static int is_ascii_alphanumeric(char ch)
{
    return is_ascii_numeric(ch) || is_ascii_letters(ch) || ch == '_';
}

static void advance_curr(Luv_Lexer *lexer)
{
    if (lexer->index > lexer->code.length - 1) {
        lexer->is_at_end = true;
        return;
    } else {
        lexer->index++;
        lexer->x_offset++;
    }
}

static inline char curr(Luv_Lexer *lexer)
{
    return lexer->code.items[lexer->index];
}

static char peek_next(Luv_Lexer *lexer)
{
    if (lexer->index + 1 > lexer->code.length - 1) {
        return '\0';
    } else {
        return lexer->code.items[lexer->index + 1];
    }
}

static void skip_whitespace(Luv_Lexer *lexer)
{
    while (!lexer->is_at_end && is_ascii_whitespace(curr(lexer))) {
        advance_curr(lexer);
    }
}

static int string(Luv_Lexer *lexer, Luv_Token *dest)
{
    size_t start = lexer->index, start_x = lexer->x_offset;

    advance_curr(lexer); // first quote

    while (!lexer->is_at_end && !(curr(lexer) == '\"')) {
        advance_curr(lexer);
        if (!lexer->is_at_end && curr(lexer) == '\\') {
            char peek = peek_next(lexer);
            if (peek == '\0') {
                LUV_TODO(In string Handle string unclosed error);
            }
            if (peek == '"') {
                advance_curr(lexer);
                advance_curr(lexer);
            }
        }
    }

    if (curr(lexer) == '\0') {
        LUV_TODO(handle string unclosed error);
    }

    advance_curr(lexer); // final quote

    Luv_StringView lexeme_sv = luv_sv_slice(&lexer->code, start, lexer->index);

    *dest = (Luv_Token){
        .lexeme = lexeme_sv,
        .kind = LUV_TT_string_literal,
        .x = start_x,
        .y = lexer->line_number,
    };

    return 0;
}

static int number(Luv_Lexer *lexer, Luv_Token *dest)
{
    size_t start = lexer->index, start_x = lexer->x_offset;

    Luv_TokenType kind = LUV_TT_int_literal;

    while (!lexer->is_at_end && is_ascii_numeric(curr(lexer))) {
        advance_curr(lexer);
    }
    if (!lexer->is_at_end && curr(lexer) == '.' && peek_next(lexer) != '\0' &&
        is_ascii_numeric(peek_next(lexer))) {

        kind = LUV_TT_float_literal;
        advance_curr(lexer);
        while (!lexer->is_at_end && is_ascii_numeric(curr(lexer))) {
            advance_curr(lexer);
        }
    }

    Luv_StringView lexeme_sv = luv_sv_slice(&lexer->code, start, lexer->index);

    *dest = (Luv_Token){
        .lexeme = lexeme_sv,
        .kind = kind,
        .x = start_x,
        .y = lexer->line_number,
    };

    return 0;
}

static int identifier(Luv_Lexer *lexer, Luv_Token *dest)
{
    size_t start = lexer->index, start_x = lexer->x_offset;

    while (!lexer->is_at_end && is_ascii_alphanumeric(curr(lexer))) {
        advance_curr(lexer);
    }

    Luv_StringView lexeme_sv = luv_sv_slice(&lexer->code, start, lexer->index);

    Luv_TokenType kind = luv_tok_key_or_id_from(lexeme_sv);

    *dest = (Luv_Token){
        .lexeme = lexeme_sv,
        .kind = kind,
        .x = start_x,
        .y = lexer->line_number,
    };

    return 0;
}

static int symbol(Luv_Lexer *lexer, Luv_Token *dest)
{
    Luv_TokenType kind = LUV_TT_unknown;

    size_t start = lexer->index, start_x = lexer->x_offset;
    size_t count = 1;

    char peek = '\0';

    switch (curr(lexer)) {
    case '\0':
        kind = LUV_TT_eof;
        break;
    case '+':
        kind = LUV_TT_plus;
        break;
    case '-':
        kind = LUV_TT_minus;
        break;
    case '*':
        kind = LUV_TT_star;
        break;
    case '/':
        kind = LUV_TT_slash;
        break;
    case '%':
        kind = LUV_TT_modulus;
        break;
    case '&':
        kind = LUV_TT_ampersand;
        break;
    case '{':
        kind = LUV_TT_lbrace;
        break;
    case '}':
        kind = LUV_TT_rbrace;
        break;
    case '(':
        kind = LUV_TT_lparen;
        break;
    case ')':
        kind = LUV_TT_rparen;
        break;
    case '[':
        kind = LUV_TT_lsquare;
        break;
    case ']':
        kind = LUV_TT_rsquare;
        break;
    case '.':
        kind = LUV_TT_dot;
        break;
    case ',':
        kind = LUV_TT_comma;
        break;
    case ';':
        kind = LUV_TT_semicolon;
        break;
    case '_':
        kind = LUV_TT_underscore;
        break;

    case '=':
        kind = LUV_TT_equal;
        peek = peek_next(lexer);
        if (peek != '\0') {
            count++;
            switch (peek) {
            case '=':
                kind = LUV_TT_equal_equal;
                break;
            default:
                count--;
                break;
            }
        }
        break;

    case '<':
        kind = LUV_TT_less;
        peek = peek_next(lexer);
        if (peek != '\0') {
            count++;
            switch (peek) {
            case '=':
                kind = LUV_TT_less_equal;
                break;
            case '<':
                kind = LUV_TT_less_less;
                break;
            default:
                count--;
                break;
            }
        }
        break;

    case '>':
        kind = LUV_TT_more;
        peek = peek_next(lexer);
        if (peek != '\0') {
            count++;
            switch (peek) {
            case '=':
                kind = LUV_TT_more_equal;
                break;
            case '>':
                kind = LUV_TT_more_more;
                break;
            default:
                count--;
                break;
            }
        }
        break;

    case '!':
        kind = LUV_TT_bang;
        peek = peek_next(lexer);
        if (peek != '\0') {
            count++;
            switch (peek) {
            case '=':
                kind = LUV_TT_bang_equal;
                break;
            default:
                count--;
                break;
            }
        }
        break;

    case '\n':
        kind = LUV_TT_newline;
        break;

    default:
        LUV_UNREACHABLE();
    }

    if (kind == LUV_TT_unknown)
        LUV_TODO(handle unknown in symbol);

    for (size_t i = 0; i < count; i++)
        advance_curr(lexer);

    Luv_StringView lexeme_sv = luv_sv_slice(&lexer->code, start, lexer->index);

    *dest = (Luv_Token){
        .lexeme = lexeme_sv,
        .kind = kind,
        .x = start_x,
        .y = lexer->line_number,
    };

    if (kind == LUV_TT_newline) {
        lexer->line_number += 1;
        lexer->x_offset = 0;
    }

    return 0;
}

int luv_lexer_lex(Luv_Lexer *lexer, const char *str)
{
    lexer->code = luv_sv_from_cstr(str);

    while (!lexer->is_at_end) {
        // TODO: Comments
        skip_whitespace(lexer);

        Luv_Token tok;
        char ch = curr(lexer);

        if (is_ascii_letters(ch)) {
            int err = identifier(lexer, &tok);
            if (err != 0) {
                LUV_TODO(identifier);
            }
        } else if (is_ascii_numeric(ch)) {
            int err = number(lexer, &tok);
            if (err != 0) {
                LUV_TODO(number);
            }
        } else if (ch == '\"') {
            int err = string(lexer, &tok);
            if (err != 0) {
                LUV_TODO(string);
            }
        } else {
            int err = symbol(lexer, &tok);
            if (err != 0) {
                LUV_TODO(symbol);
            }
        }

        LUV_DA_APPEND_AL(&lexer->tokens, tok, lexer->allocator);
    }
    return 0;
}
