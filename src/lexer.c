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
        .will_insert_newline = false,
        .allocator = al,
        .tokens = {0},
    };
}

static bool is_ascii_whitespace(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\v' || ch == '\f';
}

static bool is_ascii_numeric(char ch)
{
    return ch >= '0' && ch <= '9';
}

static bool is_ascii_letters(char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
}

static bool is_ascii_alphanumeric(char ch)
{
    return is_ascii_numeric(ch) || is_ascii_letters(ch) || ch == '_';
}

static inline char curr(Luv_Lexer *lexer)
{
    return lexer->code.items[lexer->index];
}

static void advance_curr(Luv_Lexer *lexer)
{
    if (lexer->index >= lexer->code.length - 1) {
        lexer->is_at_end = true;
        return;
    } else {
        if (curr(lexer) == '\n') {
            lexer->line_number += 1;
            lexer->x_offset = 0;
        }
        lexer->index++;
        lexer->x_offset++;
    }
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

static void skip_comments(Luv_Lexer *lexer)
{
    if (!lexer->is_at_end && curr(lexer) == '/' && peek_next(lexer) == '/') {
        advance_curr(lexer);
        advance_curr(lexer);
    } else {
        return;
    }

    while (!lexer->is_at_end && curr(lexer) != '\n') {
        advance_curr(lexer);
    }

    skip_whitespace(lexer);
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

    if (lexer->is_at_end) {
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

    size_t start = lexer->index, start_x = lexer->x_offset, start_y = lexer->line_number;
    size_t count = 1;

    char peek = '\0';

    switch (curr(lexer)) {
    case '\0':
        LUV_TODO(null terminated string);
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
        .y = start_y,
    };

    return 0;
}

static bool can_insert_newline(Luv_TokenType tt)
{
    switch (tt) {
    case LUV_TT_identifier:
    case LUV_TT_int_literal:
    case LUV_TT_float_literal:
    case LUV_TT_true:
    case LUV_TT_false:
    case LUV_TT_nil:
    case LUV_TT_int:
    case LUV_TT_str:
    case LUV_TT_rparen:
    case LUV_TT_rbrace:
    case LUV_TT_rsquare:
        return true;

    default:
        return false;
    }
}

static inline void write_eof(Luv_Lexer *lexer, Luv_Token *tok)
{
    tok->kind = LUV_TT_eof;
    tok->lexeme = (Luv_StringView){
        .items = &lexer->code.items[lexer->code.length - 1],
        .length = 0,
    };
    tok->x = lexer->x_offset;
    tok->y = lexer->line_number;
}

int luv_lexer_lex(Luv_Lexer *lexer, Luv_Token *tok)
{
    skip_whitespace(lexer);
    skip_comments(lexer);

    if (lexer->is_at_end) {
        write_eof(lexer, tok);
        return 0;
    }

    char ch = curr(lexer);

    while (ch == '\n' && !lexer->will_insert_newline) {
        advance_curr(lexer);
        skip_whitespace(lexer);
        skip_comments(lexer);

        if (lexer->is_at_end)
            break;

        ch = curr(lexer);
    }

    if (lexer->is_at_end) {
        write_eof(lexer, tok);
        return 0;
    }

    if (is_ascii_letters(ch)) {
        int err = identifier(lexer, tok);
        if (err != 0) {
            LUV_TODO(identifier);
        }
    } else if (is_ascii_numeric(ch)) {
        int err = number(lexer, tok);
        if (err != 0) {
            LUV_TODO(number);
        }
    } else if (ch == '\"') {
        int err = string(lexer, tok);
        if (err != 0) {
            LUV_TODO(string);
        }
    } else {
        int err = symbol(lexer, tok);
        if (err != 0) {
            LUV_TODO(symbol);
        }
    }

    return 0;
}

int luv_lexer_lex_all(Luv_Lexer *lexer, Luv_StringView sv)
{
    lexer->code = sv;

    Luv_Token tok;
    int err = luv_lexer_lex(lexer, &tok);
    if (err != 0)
        LUV_TODO(lex);

    while (tok.kind != LUV_TT_eof) {
        LUV_DA_APPEND_AL(&lexer->tokens, tok, lexer->allocator);

        int err = luv_lexer_lex(lexer, &tok);
        if (err != 0)
            LUV_TODO(lex);

        lexer->will_insert_newline = can_insert_newline(tok.kind);
    }

    LUV_DA_APPEND_AL(&lexer->tokens, tok, lexer->allocator);
    return 0;
}
