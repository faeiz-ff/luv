#ifndef LUV_STRING_VIEW_H
#define LUV_STRING_VIEW_H

#include <stdarg.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "allocator.h"
#include "common.h"
#include "da.h"

typedef struct {
    const char *items;
    size_t length;
} Luv_StringView;

typedef struct {
    char *items;
    size_t length;
    size_t capacity;
} Luv_StringBuilder;

const char *luv_sv_malloc_cstr(Luv_StringView *sv);
Luv_StringView luv_sv_from_cstr(const char *ptr);
Luv_StringView luv_sv_from_sb(Luv_StringBuilder *sb);
Luv_StringView luv_sv_slice(Luv_StringView *sv, size_t from, size_t to);

const char *luv_sv_malloc_cstr_al(Luv_StringView *sv, Luv_Allocator al);

Luv_StringBuilder luv_sb_init(void);
char *luv_sb_malloc_cstr(Luv_StringBuilder *sb);
char *luv_sb_into_cstr(Luv_StringBuilder *sb);
void luv_sb_append_cstr(Luv_StringBuilder *sb, const char *cstr);
void luv_sb_append_cstr_al(Luv_StringBuilder *sb, const char *cstr, Luv_Allocator al);
void luv_sb_append_sv(Luv_StringBuilder *sb, Luv_StringView *sv);
void luv_sb_append_sb(Luv_StringBuilder *dest, Luv_StringBuilder *src);
Luv_StringBuilder luv_sb_from_cstr(const char *cstr);
Luv_StringBuilder luv_sb_from_sv(Luv_StringView *sv);
Luv_StringBuilder luv_sb_clone(Luv_StringBuilder *sb);
int luv_sb_vappendf(Luv_StringBuilder *sb, const char *fmt, va_list args);
int luv_sb_appendf(Luv_StringBuilder *sb, const char *fmt, ...);
int luv_sb_read_file(Luv_StringBuilder *sb, Luv_Allocator al, FILE *f);
void luv_sb_reset(Luv_StringBuilder *sb);
void luv_sb_free(Luv_StringBuilder *sb);

#endif

#ifdef LUV_STRING_DA_IMPLEMENTATION

const char *luv_sv_malloc_cstr(Luv_StringView *sv)
{
    return luv_sv_malloc_cstr_al(sv, luv_default_allocator);
}

const char *luv_sv_malloc_cstr_al(Luv_StringView *sv, Luv_Allocator al)
{
    char *buf = luv_malloc(al, (sv->length + 1) * sizeof(char));
    LUV_PANIC_ON_NULL(buf);
    buf[sv->length] = '\0';
    strncpy(buf, sv->items, sv->length);
    return buf;
}

Luv_StringView luv_sv_from_cstr(const char *ptr)
{
    Luv_StringView sv;
    sv.items = ptr;
    sv.length = strlen(ptr);
    return sv;
}

Luv_StringView luv_sv_from_sb(Luv_StringBuilder *sb)
{
    Luv_StringView sv;
    sv.items = sb->items;
    sv.length = sb->length;
    return sv;
}

Luv_StringView luv_sv_slice(Luv_StringView *sv, size_t from, size_t to)
{
    Luv_StringView new_sv;
    new_sv.items = sv->items + from;
    new_sv.length = to - from;
    return new_sv;
}

Luv_StringView luv_sv_slice_cstr(const char *cstr, size_t from, size_t to)
{
    Luv_StringView new_sv;
    new_sv.items = cstr + from;
    new_sv.length = to - from;
    return new_sv;
}

Luv_StringBuilder luv_sb_init(void)
{
    return (Luv_StringBuilder){
        .items = NULL,
        .length = 0,
        .capacity = 0,
    };
}

void luv_sb_append_al(Luv_StringBuilder *sb, const char *str, size_t len, Luv_Allocator al)
{
    LUV_DA_ENSURE_CAP_AL(sb, sb->length + len + 1, al);
    for (size_t i = 0; i < len; i++) {
        LUV_DA_APPEND_ENSURED(sb, str[i]);
    }
    sb->items[sb->length] = '\0';
}

void luv_sb_append_cstr(Luv_StringBuilder *sb, const char *cstr)
{
    luv_sb_append_al(sb, cstr, strlen(cstr), luv_default_allocator);
}

void luv_sb_append_sv(Luv_StringBuilder *sb, Luv_StringView *sv)
{
    luv_sb_append_al(sb, sv->items, sv->length, luv_default_allocator);
}

void luv_sb_append_sb(Luv_StringBuilder *dest, Luv_StringBuilder *src)
{
    luv_sb_append_al(dest, src->items, src->length, luv_default_allocator);
}

Luv_StringBuilder luv_sb_clone(Luv_StringBuilder *sb)
{
    Luv_StringBuilder new_sb;
    LUV_DA_INIT(&new_sb);
    luv_sb_append_sb(&new_sb, sb);
    return new_sb;
}

char *luv_sb_malloc_cstr(Luv_StringBuilder *sb)
{
    char *buf = LUV_MALLOC((sb->length + 1) * sizeof(char));
    LUV_PANIC_ON_NULL(buf);
    buf[sb->length] = '\0';
    strncpy(buf, sb->items, sb->length);
    return buf;
}

char *luv_sb_into_cstr(Luv_StringBuilder *sb)
{
    char *cstr = luv_sb_malloc_cstr(sb);
    luv_sb_free(sb);
    return cstr;
}

Luv_StringBuilder luv_sb_from_cstr(const char *cstr)
{
    Luv_StringBuilder sb;
    LUV_DA_INIT(&sb);
    luv_sb_append_cstr(&sb, cstr);
    return sb;
}

Luv_StringBuilder luv_sb_from_sv(Luv_StringView *sv)
{
    Luv_StringBuilder sb;
    LUV_DA_INIT(&sb);
    luv_sb_append_sv(&sb, sv);
    return sb;
}

int luv_sb_vappendf(Luv_StringBuilder *sb, const char *fmt, va_list args)
{
    va_list copy;

    va_copy(copy, args);
    int need = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);

    if (need < 0) {
        return -1;
    }

    LUV_DA_ENSURE_CAP(sb, sb->length + need + 1);

    vsnprintf(sb->items + sb->length, sb->length + need + 1, fmt, args);

    sb->length += need;
    return need;
}

int luv_sb_appendf(Luv_StringBuilder *sb, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int n = luv_sb_vappendf(sb, fmt, args);
    va_end(args);
    return n;
}

int luv_sb_read_file(Luv_StringBuilder *sb, Luv_Allocator al, FILE *f)
{
    char buf[4096];
    size_t n;

    while ((n = fread(buf, 1, sizeof(buf), f))) {
        LUV_DA_ENSURE_CAP_AL(sb, sb->length + n + 1, al);
        memcpy(sb->items, buf, n);
        sb->length += n;
    }

    if (ferror(f)) {
        return -1;
    }

    LUV_DA_ENSURE_CAP_AL(sb, sb->length + 1, al);
    sb->items[sb->length] = '\0';
    return 0;
}

void luv_sb_reset(Luv_StringBuilder *sb)
{
    sb->length = 0;
}

void luv_sb_free_al(Luv_StringBuilder *sb, Luv_Allocator al)
{
    LUV_DA_FREE_AL(sb, al);
}

void luv_sb_free(Luv_StringBuilder *sb)
{
    luv_sb_free_al(sb, luv_default_allocator);
}

#undef LUV_STRING_DA_IMPLEMENTATION
#endif // LUV_STRING_DA_IMPLEMENTATION
