#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stddef.h>
#include <stdio.h>

#include "allocator.h"
#include "common.h"

/*
 * Dynamic Arrays
 * struct { T* items; size_t length; size_t capacity; }
 */

#define Luv_DynamicArray(type)                                                                     \
    struct {                                                                                       \
        type *items;                                                                               \
        size_t length;                                                                             \
        size_t capacity;                                                                           \
    }

#define LUV_DA_INIT_CAP 32

#define LUV_DA_INIT(da)                                                                            \
    do {                                                                                           \
        (da)->items = NULL;                                                                        \
        (da)->length = 0;                                                                          \
        (da)->capacity = 0;                                                                        \
    } while (0)

#define LUV_DA_ENSURE_CAP_AL(da, n, al)                                                            \
    do {                                                                                           \
        size_t da_expected = (n);                                                                  \
        if ((da)->capacity >= (da_expected))                                                       \
            break;                                                                                 \
                                                                                                   \
        size_t da_new_capacity = (da)->capacity;                                                   \
        if (da_new_capacity == 0)                                                                  \
            da_new_capacity = LUV_DA_INIT_CAP;                                                     \
        while (da_new_capacity < da_expected) {                                                    \
            da_new_capacity *= 2;                                                                  \
        }                                                                                          \
                                                                                                   \
        void *da_new_items = luv_realloc((al), (da)->items, (da)->capacity,                        \
                                         da_new_capacity * sizeof(*(da)->items));                  \
        LUV_PANIC_ON_NULL(da_new_items);                                                               \
                                                                                                   \
        (da)->items = da_new_items;                                                                \
        (da)->capacity = da_new_capacity;                                                          \
    } while (0)

#define LUV_DA_ENSURE_CAP(da, n) LUV_DA_ENSURE_CAP_AL((da), (n), luv_default_allocator)

#define LUV_DA_APPEND_ENSURED(da, t) (da)->items[(da)->length++] = (t)

#define LUV_DA_APPEND_AL(da, t, al)                                                                \
    do {                                                                                           \
        LUV_DA_ENSURE_CAP_AL((da), (da)->length + 1, (al));                                        \
        LUV_DA_APPEND_ENSURED((da), (t));                                                          \
    } while (0)

#define LUV_DA_APPEND(da, t) LUV_DA_APPEND_AL((da), (t), luv_default_allocator)

#define LUV_DA_APPEND_MANY_AL(da, t, n, al)                                                        \
    do {                                                                                           \
        size_t da_am_n = (n);                                                                      \
        LUV_DA_ENSURE_CAP_AL((da), (da)->length + da_am_n, (al));                                  \
        for (size_t da_am_i = 0; da_am_i < da_am_n; da_am_i++) {                                   \
            LUV_DA_APPEND_ENSURED((da), (t)[da_am_i]);                                             \
        }                                                                                          \
    } while (0)

#define LUV_DA_APPEND_MANY(da, t, n) LUV_DA_APPEND_MANY_AL((da), (t), (n), luv_default_allocator)

#define LUV_DA_FREE_AL(da, al)                                                                     \
    do {                                                                                           \
        luv_free(al, (da)->items, (da)->capacity);                                                 \
        LUV_DA_INIT((da));                                                                         \
    } while (0)

#define LUV_DA_FREE(da) LUV_DA_FREE_AL((da), luv_default_allocator)

#endif
