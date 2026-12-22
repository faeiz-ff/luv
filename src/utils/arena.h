#ifndef LUV_ARENA_H
#define LUV_ARENA_H

#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "allocator.h"
#include "common.h"

#define LUV_ARENA_DEFAULT_ALIGN _Alignof(max_align_t)

typedef struct Luv_ArenaBlock {
    struct Luv_ArenaBlock *next;
    size_t size;
    size_t offset;
} Luv_ArenaBlock;

typedef struct {
    Luv_ArenaBlock *head;
    Luv_ArenaBlock *curr;
    size_t block_size;
} Luv_Arena;

typedef struct {
    Luv_ArenaBlock *block;
    size_t offset;
} Luv_ArenaMark;

int luv_arena_init(Luv_Arena *a, size_t init_size);
void luv_arena_destroy(Luv_Arena *a);

void *luv_arena_alloc_aligned(Luv_Arena *a, size_t size, size_t align);

Luv_ArenaMark luv_arena_mark(Luv_Arena *a);
void luv_arena_rollback(Luv_Arena *a, Luv_ArenaMark m);

#define LUV_ARENA_ALLOC(T, luv_arena)                                                              \
    ((T *)luv_arena_alloc_aligned((luv_arena), sizeof(T), _Alignof(T)))

#define LUV_ARENA_ALLOC_N(T, n, luv_arena)                                                         \
    ((T *)luv_arena_alloc_aligned((luv_arena), sizeof(T) * n, _Alignof(T)))

void *luv_arena_malloc(Luv_Arena *a, size_t size);
void *luv_arena_calloc(Luv_Arena *a, size_t n, size_t size);
void *luv_arena_realloc(Luv_Arena *a, void *p, size_t old_size, size_t new_size);
void luv_arena_free(Luv_Arena *a, void *p); // no-op

Luv_Allocator luv_arena_allocator(Luv_Arena *a);

#endif

// #ifdef LUV_ARENA_IMPLEMENTATION

static Luv_ArenaBlock *luv_block_new(size_t data_size)
{
    if (data_size > SIZE_MAX - sizeof(Luv_ArenaBlock))
        return NULL;

    Luv_ArenaBlock *b = LUV_MALLOC(sizeof(Luv_ArenaBlock) + data_size);
    if (b == NULL)
        return NULL;

    b->next = NULL;
    b->size = data_size;
    b->offset = 0;
    return b;
}

static unsigned char *luv_block_data(Luv_ArenaBlock *b)
{
    // b + 1 do a pointer arithmetic on sizeof(block)
    // so this skips the block
    return (unsigned char *)(b + 1);
}

static void luv_block_free(Luv_ArenaBlock *b)
{
    while (b) {
        Luv_ArenaBlock *next = b->next;
        free(b);
        b = next;
    }
}

int luv_arena_init(Luv_Arena *a, size_t init_size)
{
    a->head = luv_block_new(init_size);
    if (a->head == NULL)
        return -1;
    a->block_size = init_size;
    a->curr = a->head;
    return 0;
}

void luv_arena_destroy(Luv_Arena *a)
{
    luv_block_free(a->head);
    a->head = NULL;
    a->curr = NULL;
}

static inline uintptr_t next_align(uintptr_t x, uintptr_t align)
{
    return (x + (align - 1)) & ~(align - 1);
}

void *luv_arena_alloc_aligned(Luv_Arena *a, size_t size, size_t align)
{
    // power of two check
    if (align == 0 || (align & (align - 1)) != 0 || size > SIZE_MAX - align)
        return NULL;

    Luv_ArenaBlock *b = a->curr;
    if (b == NULL)
        return NULL;

    for (;;) {
        uintptr_t base = (uintptr_t)luv_block_data(b);
        uintptr_t curr = base + b->offset;
        uintptr_t aligned = next_align(curr, align);
        size_t padding = (size_t)(aligned - curr);

        size_t remaining = b->size - b->offset;
        if (padding > remaining || size > remaining - padding) {
            // to guarantee alignment satisfiable, need to be able to shift the address
            // as we like to align the data
            size_t need = size + align;
            size_t new_size = a->block_size;
            while (new_size < need) {
                if (new_size > SIZE_MAX / 2) {
                    new_size = need;
                    break;
                }
                new_size *= 2;
            }

            Luv_ArenaBlock *new_block = luv_block_new(new_size);
            if (new_block == NULL)
                return NULL;
            a->curr = new_block;
            new_block->next = b->next;
            b->next = new_block;
            b = new_block;
            continue;
        }

        b->offset += padding + size;
        return (void *)aligned;
    }
}

Luv_ArenaMark luv_arena_mark(Luv_Arena *a)
{
    Luv_ArenaMark m;
    m.block = a->curr;
    m.offset = m.block->offset;
    return m;
}

void luv_arena_rollback(Luv_Arena *a, Luv_ArenaMark m)
{
    luv_block_free(m.block->next);
    a->curr = m.block;
    a->curr->next = NULL;
    a->curr->offset = m.offset;
}

void *luv_arena_malloc(Luv_Arena *a, size_t size)
{
    return luv_arena_alloc_aligned(a, size, LUV_ARENA_DEFAULT_ALIGN);
}

void *luv_arena_calloc(Luv_Arena *a, size_t n, size_t size)
{
    if (size != 0 && n > SIZE_MAX / size)
        return NULL;
    void *addr = luv_arena_alloc_aligned(a, n * size, LUV_ARENA_DEFAULT_ALIGN);
    if (!addr)
        return NULL;

    memset(addr, 0, n * size);
    return addr;
}

void *luv_arena_realloc(Luv_Arena *a, void *p, size_t old_size, size_t new_size)
{
    if (p == NULL)
        return luv_arena_malloc(a, new_size);

    Luv_ArenaBlock *b = a->curr;
    uintptr_t data = (uintptr_t)luv_block_data(b);
    uintptr_t end = data + a->curr->offset;

    if ((uintptr_t)p >= data && (uintptr_t)p + old_size == end) {
        size_t p_offset = (size_t)((uintptr_t)p - data);
        if (new_size <= b->size - p_offset) {
            b->offset = p_offset + new_size;
            return p;
        }
    }

    void *n = luv_arena_malloc(a, new_size);
    if (n && p)
        memcpy(n, p, new_size > old_size ? old_size : new_size);
    return n;
}

void luv_arena_free(Luv_Arena *a, void *p)
{
    (void)p;
    (void)a;
}

static void *arena_allocate(void *ctx, void *ptr, size_t old_size, size_t new_size)
{
    Luv_Arena *a = ctx;
    if (new_size == 0)
        return 0;
    return luv_arena_realloc(a, ptr, old_size, new_size);
}

Luv_Allocator luv_arena_allocator(Luv_Arena *a)
{
    Luv_Allocator al;
    al.ctx = a;
    al.fn = arena_allocate;
    return al;
}

// #undef LUV_ARENA_IMPLEMENTATION
// #endif
