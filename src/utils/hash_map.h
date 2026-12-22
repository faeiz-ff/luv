#ifndef LUV_HASH_MAP_H
#define LUV_HASH_MAP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "allocator.h"
#include "common.h"

#define LUV_HASH_MAP_INIT_CAPACITY 64

typedef struct {
    Luv_Allocator allocator;
    const char **keys;
    int *occupied;
    size_t count;
    size_t capacity;
} Luv_HashMapInternal;

void _luv_hm_in_init(Luv_HashMapInternal *hm_in, size_t init_capacity);
void _luv_hm_in_init_allocator(Luv_HashMapInternal *hm_in, size_t init_capacity, Luv_Allocator al);
void _luv_hm_in_free(Luv_HashMapInternal *hm_in);
int _luv_hm_in_needs_doubling(Luv_HashMapInternal *hm_in);
int _luv_hm_in_contains(Luv_HashMapInternal *hm_in, const char *key);
size_t _luv_hm_in_set(Luv_HashMapInternal *hm_in, const char *key);
size_t _luv_hm_in_final_hash_index(Luv_HashMapInternal *hm_in, const char *key);
void _luv_hm_in_resize_rehash(Luv_HashMapInternal *hm_in, unsigned char **values, size_t elem_size);

#define LUV_HASH_MAP(type)                                                                         \
    struct {                                                                                       \
        Luv_HashMapInternal internal;                                                              \
        type *values;                                                                              \
    }

#define LUV_HM_INIT_ALLOCATOR(hm, al)                                                              \
    do {                                                                                           \
        _luv_hm_in_init_allocator(&(hm)->internal, LUV_HASH_MAP_INIT_CAPACITY, (al));              \
        void *values = luv_malloc((hm)->internal.allocator,                                       \
                                  LUV_HASH_MAP_INIT_CAPACITY * sizeof(*(hm)->values));             \
        LUV_PANIC_ON_NULL(values);                                                                     \
        (hm)->values = values;                                                                     \
    } while (0)

#define LUV_HM_INIT(hm) LUV_HM_INIT_ALLOCATOR((hm), &luv_default_allocator);

#define LUV_HM_FREE(hm)                                                                            \
    do {                                                                                           \
        _luv_hm_in_free(&(hm)->internal);                                                          \
        luv_free(&(hm)->internal.allocator, (hm)->values,                                          \
                 (hm)->internal.capacity * sizeof((hm)->values));                                  \
        (hm)->values = NULL;                                                                       \
    } while (0)

#define LUV_HM_SET(hm, key, value)                                                                 \
    do {                                                                                           \
        if (_luv_hm_in_needs_doubling(&(hm)->internal)) {                                          \
            _luv_hm_in_resize_rehash(&(hm)->internal, (unsigned char **)&(hm)->values,             \
                                     sizeof(1 ? (value) : *(hm)->values));                         \
        }                                                                                          \
                                                                                                   \
        size_t _hm_set_new_index = _luv_hm_in_set(&(hm)->internal, (key));                         \
        (hm)->values[_hm_set_new_index] = (value);                                                 \
    } while (0)

#define LUV_HM_GET(hm, key) ((hm)->values[_luv_hm_in_final_hash_index(&(hm)->internal, (key))])

#define LUV_HM_CONTAINS(hm, key) (_luv_hm_in_contains(&(hm)->internal, key))

#endif // LUV_HASH_MAP_H

// #ifdef LUV_HASH_MAP_IMPLEMENTATION

static size_t djb2_hash(const char *str)
{
    size_t hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    return hash;
}

void _luv_hm_in_init(Luv_HashMapInternal *hm_in, size_t init_capacity)
{
    hm_in->count = 0;
    hm_in->capacity = init_capacity;

    const char **new_keys = luv_malloc(hm_in->allocator, init_capacity * sizeof(const char *));
    LUV_PANIC_ON_NULL(new_keys);
    hm_in->keys = new_keys;

    int *new_occupied = luv_malloc(hm_in->allocator, init_capacity * sizeof(int *));
    LUV_PANIC_ON_NULL(new_occupied);
    hm_in->occupied = new_occupied;

    for (size_t i = 0; i < (init_capacity); i++)
        hm_in->occupied[i] = 0;
}

void _luv_hm_in_init_allocator(Luv_HashMapInternal *hm_in, size_t init_capacity, Luv_Allocator al)
{
    if (!al.fn)
        al = luv_default_allocator;

    hm_in->allocator = al;
    _luv_hm_in_init(hm_in, init_capacity);
}

void _luv_hm_in_free(Luv_HashMapInternal *hm_in)
{
    for (size_t i = 0; i < hm_in->capacity; i++) {
        if (hm_in->occupied[i]) {
            luv_free(hm_in->allocator, (void *)hm_in->keys[i], strlen(hm_in->keys[i]));
        }
    }

    luv_free(hm_in->allocator, hm_in->keys, hm_in->capacity * sizeof(const char *));
    luv_free(hm_in->allocator, hm_in->occupied, hm_in->capacity * sizeof(int));

    hm_in->keys = NULL;
    hm_in->occupied = NULL;
    hm_in->count = 0;
    hm_in->capacity = 0;
}

int _luv_hm_in_needs_doubling(Luv_HashMapInternal *hm_in)
{
    return hm_in->count * 4 >= hm_in->capacity * 3;
}

size_t _luv_hm_in_final_hash_index(Luv_HashMapInternal *hm_in, const char *key)
{
    size_t index = djb2_hash(key) % hm_in->capacity;

    while (hm_in->occupied[index] && strcmp(key, hm_in->keys[index]) != 0) {
        index = (index + 1) % hm_in->capacity;
    }

    return index;
}

int _luv_hm_in_contains(Luv_HashMapInternal *hm_in, const char *key)
{
    return hm_in->occupied[_luv_hm_in_final_hash_index(hm_in, key)];
}

void _luv_hm_in_resize_rehash(Luv_HashMapInternal *hm_in, unsigned char **values, size_t elem_size)
{
    size_t new_capacity = hm_in->capacity * 2;

    Luv_HashMapInternal new_internal;
    _luv_hm_in_init(&new_internal, new_capacity);

    unsigned char *new_values = luv_malloc(hm_in->allocator, new_capacity * elem_size);
    LUV_PANIC_ON_NULL(new_values);

    size_t capacity = hm_in->capacity;

    for (size_t old_index = 0; old_index < capacity; old_index++) {
        if (hm_in->occupied[old_index]) {
            const char *old_key = hm_in->keys[old_index];
            size_t _hm_new_index = _luv_hm_in_final_hash_index(&new_internal, old_key);

            new_internal.occupied[_hm_new_index] = 1;
            new_internal.keys[_hm_new_index] = old_key;
            new_internal.count++;
            memcpy(new_values + _hm_new_index * elem_size, *values + old_index * elem_size,
                   elem_size);
        }
    }

    luv_free(hm_in->allocator, hm_in->keys, hm_in->capacity * sizeof(const char *));
    luv_free(hm_in->allocator, hm_in->occupied, hm_in->capacity * sizeof(int));
    luv_free(hm_in->allocator, *values, hm_in->capacity * elem_size);

    *values = new_values;
    *hm_in = new_internal;
}

size_t _luv_hm_in_set(Luv_HashMapInternal *hm_in, const char *key)
{
    size_t index = _luv_hm_in_final_hash_index(hm_in, key);

    if (!hm_in->occupied[index]) {
        hm_in->count++;

        size_t len = strlen(key);
        char *new_key = luv_malloc(hm_in->allocator, (len + 1) * sizeof(char));
        LUV_PANIC_ON_NULL(new_key);

        new_key[len] = '\0';
        strncpy(new_key, key, len);
        hm_in->keys[index] = new_key;
    }

    hm_in->occupied[index] = 1;
    return index;
}

#undef LUV_HASH_MAP_IMPLEMENTATION
// #endif // LUV_HASH_MAP_IMPLEMENTATION
