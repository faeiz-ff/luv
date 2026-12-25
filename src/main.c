#include "lexer.h"
#include "parser.h"
#include "token.h"
#include "typechecker.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LUV_STRING_DA_IMPLEMENTATION
#include "utils/string_da.h"

#define LUV_ALLOCATOR_IMPLEMENTATION
#include "utils/allocator.h"

#define LUV_ARENA_IMPLEMENTATION
#include "utils/arena.h"

#define LUV_HASH_MAP_IMPLEMENTATION
#include "utils/hash_map.h"

int main(void)
{
    Luv_Arena arena = {0};
    if (luv_arena_init(&arena, 10 * 1024) != 0)
        exit(67);

    Luv_Lexer lexer = luv_lexer_init(luv_arena_allocator(&arena));

    Luv_StringBuilder sb = luv_sb_init();

    FILE *f = fopen("syntax/abc.luv", "rb");
    if (!f)
        exit(67);

    luv_sb_read_file(&sb, luv_arena_allocator(&arena), f);

    fclose(f);

    sb.length = 0;
    luv_lexer_lex_all(&lexer, luv_sv_from_sb(&sb));

    Luv_Tokens toks = lexer.tokens;
    for (size_t i = 0; i < toks.length; i++) {
        Luv_Token tok = toks.items[i];
        printf("%2d:%d: %s\n", tok.x, tok.y, Luv_TokenType_Lexeme[tok.kind]);
    }

    Luv_Parser parser = luv_parser_init(&arena, toks);
    Luv_Expr *expr = luv_parser_parse(&parser);
    if (expr == NULL) {
        luv_arena_destroy(&arena);
        return 1;
    };

    _expr_debug(expr, 0);

    Luv_Type type;
    int err = luv_type_infer_expr(expr, &type);
    if (err == 0)
        printf("%s\n", Luv_Type_Lexeme[type]);
    else
        printf("type err\n");

    luv_arena_destroy(&arena);
    return 0;
}
