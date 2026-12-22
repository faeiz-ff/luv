#ifndef LUV_ALLOCATOR_H
#define LUV_ALLOCATOR_H

#include "common.h"
#include <stddef.h>

typedef struct {
    void *ctx;
    void *(*fn)(void *ctx, void *ptr, size_t old_size, size_t new_size);
} Luv_Allocator;

static inline void *luv_malloc(Luv_Allocator al, size_t n)
{
    return al.fn(al.ctx, NULL, 0, n);
}

static inline void *luv_realloc(Luv_Allocator al, void *ptr, size_t o, size_t n)
{
    return al.fn(al.ctx, ptr, o, n);
}

static inline void *luv_free(Luv_Allocator al, void *ptr, size_t n)
{
    return al.fn(al.ctx, ptr, n, 0);
}

static inline void *luv_default_allocator_fn(void *ctx, void *ptr, size_t old_size, size_t new_size)
{
    (void)ctx;

    if (new_size == 0) {
        LUV_FREE(ptr);
        return NULL;
    }

    if (old_size == 0)
        return LUV_MALLOC(new_size);

    return LUV_REALLOC(ptr, new_size);
}

extern Luv_Allocator luv_default_allocator;

#endif

#ifdef LUV_ALLOCATOR_IMPLEMENTATION

Luv_Allocator luv_default_allocator = {
    .ctx = NULL,
    .fn = luv_default_allocator_fn,
};

#undef LUV_ALLOCATOR_IMPLEMENTATION
#endif
