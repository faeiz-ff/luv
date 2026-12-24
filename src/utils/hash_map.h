#ifndef LUV_HASH_MAP_H
#define LUV_HASH_MAP_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

#define LUV_HASH_MAP_INITIAL_CAPACITY 64

struct Luv_HashMapInternal {
    size_t *key_hashes;
    size_t count;
    size_t capacity;
    size_t key_size;
    size_t value_size;
    size_t (*hasher_fn)(void *);
    int (*compare_key_fn)(void *, void *);
};

void _luv_hash_map_init(struct Luv_HashMapInternal *hm_in, size_t init_capacity, size_t key_size,
                        size_t value_size, size_t (*hasher_fn)(void *),
                        int (*compare_key_fn)(void *, void *));

void _luv_hash_map_free(struct Luv_HashMapInternal *hm_in);

int _luv_hash_map_needs_doubling(struct Luv_HashMapInternal *hm_in);

int _luv_hash_map_contains(struct Luv_HashMapInternal *hm_in, void **keys, void *key);

size_t _luv_hash_map_set(struct Luv_HashMapInternal *hm_in, void **keys, void *key);

size_t _luv_hash_map_hash_key(struct Luv_HashMapInternal *hm_in, void *key);
size_t _luv_hash_map_index_from_hash(struct Luv_HashMapInternal *hm_in, void **keys, void *key,
                                     size_t hash);

void _luv_hash_map_resize_rehash(struct Luv_HashMapInternal *hm_in, void **keys, void **values);

#define Luv_HashMap(key_t, value_t)                                                                \
    struct {                                                                                       \
        struct Luv_HashMapInternal internal;                                                       \
        key_t *keys;                                                                               \
        value_t *values;                                                                           \
        key_t key_temp;                                                                            \
        value_t value_temp;                                                                        \
    }

#define PANIC_ON_NULL(what)                                                                        \
    do {                                                                                           \
        if (!what) {                                                                               \
            fprintf(stderr, "[ERROR] %s:%d: Alloc %s fail\n", __FILE__, __LINE__, #what);          \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

#define LUV_HM_INIT_WITH_CAPACITY(hm, hasher_fn, compare_key_fn, cap)                              \
    do {                                                                                           \
        _luv_hash_map_init(&(hm)->internal, (cap), sizeof(*(hm)->keys), sizeof(*(hm)->values),     \
                           (hasher_fn), (compare_key_fn));                                         \
        void *values = LUV_MALLOC(LUV_HASH_MAP_INITIAL_CAPACITY * sizeof(*(hm)->values));          \
        PANIC_ON_NULL(values);                                                                     \
        (hm)->values = values;                                                                     \
        void *keys = LUV_MALLOC(LUV_HASH_MAP_INITIAL_CAPACITY * sizeof(*(hm)->keys));              \
        PANIC_ON_NULL(keys);                                                                       \
        (hm)->keys = keys;                                                                         \
    } while (0)

#define LUV_HM_INIT(hm, hasher_fn, compare_key_fn)                                                 \
    LUV_HM_INIT_WITH_CAPACITY(hm, hasher_fn, compare_key_fn, INIT_CAPACITY)

#define LUV_HM_FREE(hm)                                                                            \
    do {                                                                                           \
        _luv_hash_map_free(&(hm)->internal);                                                       \
        LUV_FREE((hm)->values);                                                                    \
        (hm)->values = NULL;                                                                       \
        LUV_FREE((hm)->keys);                                                                      \
        (hm)->keys = NULL;                                                                         \
    } while (0)

#define LUV_HM_SET(hm, key, value)                                                                 \
    do {                                                                                           \
        (hm)->key_temp = key;                                                                      \
        (hm)->value_temp = value;                                                                  \
        if (_luv_hash_map_needs_doubling(&(hm)->internal)) {                                       \
            _luv_hash_map_resize_rehash(&(hm)->internal, (void **)&(hm)->keys,                     \
                                        (void **)&(hm)->values);                                   \
        }                                                                                          \
                                                                                                   \
        size_t _hm_set_new_index =                                                                 \
            _luv_hash_map_set(&(hm)->internal, (void **)&(hm)->keys, &(hm)->key_temp);             \
        (hm)->values[_hm_set_new_index] = (hm)->value_temp;                                        \
    } while (0)

#define LUV_HM_GET(hm, key)                                                                        \
    ((hm)->key_temp = key, (hm)->values[(_luv_hash_map_index_from_hash(                            \
                               &(hm)->internal, (void **)&(hm)->keys, &(hm)->key_temp,             \
                               _luv_hash_map_hash_key(&(hm)->internal, &(hm)->key_temp)))])

#define LUV_HM_CONTAINS(hm, key)                                                                   \
    ((hm)->key_temp = key,                                                                         \
     _luv_hash_map_contains(&(hm)->internal, (void **)&(hm)->keys, &(hm)->key_temp))

#endif // LUV_HASH_MAP_H

#ifdef LUV_HASH_MAP_IMPLEMENTATION

void _luv_hash_map_init(struct Luv_HashMapInternal *hm_in, size_t init_capacity, size_t key_size,
                        size_t value_size, size_t (*hasher_fn)(void *),
                        int (*compare_key_fn)(void *, void *))
{
    hm_in->count = 0;
    hm_in->capacity = init_capacity;
    hm_in->key_size = key_size;
    hm_in->value_size = value_size;
    hm_in->hasher_fn = hasher_fn;
    hm_in->compare_key_fn = compare_key_fn;

    size_t *new_key_hashes = LUV_CALLOC(init_capacity, sizeof(size_t));
    PANIC_ON_NULL(new_key_hashes);
    hm_in->key_hashes = new_key_hashes;
}

void _luv_hash_map_free(struct Luv_HashMapInternal *hm_in)
{
    LUV_FREE(hm_in->key_hashes);

    hm_in->key_hashes = NULL;
    hm_in->count = 0;
    hm_in->capacity = 0;
}

int _luv_hash_map_needs_doubling(struct Luv_HashMapInternal *hm_in)
{
    return hm_in->count * 4 >= hm_in->capacity * 3;
}

size_t _luv_hash_map_hash_key(struct Luv_HashMapInternal *hm_in, void *key)
{
    size_t hash = hm_in->hasher_fn(key);
    if (hash == 0)
        hash = 1;
    return hash;
}

size_t _luv_hash_map_index_from_hash(struct Luv_HashMapInternal *hm_in, void **keys, void *key,
                                     size_t hash)
{
    unsigned char *keys_bytes = *(unsigned char **)keys;
    size_t index = hash % hm_in->capacity;

    for (;;) {
        int index_empty = hm_in->key_hashes[index] == 0;
        int hashes_match = hm_in->key_hashes[index] == hash;

        if (index_empty) {
            break;
        }

        if (!hashes_match) {
            index = (index + 1) % hm_in->capacity;
        } else {
            void *key_addr = keys_bytes + index * hm_in->key_size;

            int keys_equal = hm_in->compare_key_fn(key_addr, key) == 0;
            if (keys_equal) {
                break;
            } else {
                index = (index + 1) % hm_in->capacity;
            }
        }
    }

    return index;
}

int _luv_hash_map_contains(struct Luv_HashMapInternal *hm_in, void **keys, void *key)
{
    return hm_in->key_hashes[_luv_hash_map_index_from_hash(
               hm_in, keys, key, _luv_hash_map_hash_key(hm_in, key))] != 0;
}

void _luv_hash_map_resize_rehash(struct Luv_HashMapInternal *hm_in, void **keys, void **values)
{
    unsigned char *keys_byte_addr = *(unsigned char **)keys,
                  *values_byte_addr = *(unsigned char **)values;

    size_t new_capacity = hm_in->capacity * 2;

    struct Luv_HashMapInternal new_internal;
    _luv_hash_map_init(&new_internal, new_capacity, hm_in->key_size, hm_in->value_size,
                       hm_in->hasher_fn, hm_in->compare_key_fn);

    unsigned char *new_keys = LUV_MALLOC(new_capacity * hm_in->key_size);
    PANIC_ON_NULL(new_keys);

    unsigned char *new_values = LUV_MALLOC(new_capacity * hm_in->value_size);
    PANIC_ON_NULL(new_values);

    size_t capacity = hm_in->capacity;

    for (size_t old_index = 0; old_index < capacity; old_index++) {
        size_t hash = hm_in->key_hashes[old_index];
        if (hash != 0) {
            void *old_key = keys_byte_addr + old_index * hm_in->key_size;

            size_t new_index =
                _luv_hash_map_index_from_hash(&new_internal, (void **)&new_keys, old_key, hash);

            new_internal.key_hashes[new_index] = hash;
            new_internal.count++;

            memcpy(new_keys + new_index * hm_in->key_size,
                   keys_byte_addr + old_index * hm_in->key_size, hm_in->key_size);

            memcpy(new_values + new_index * hm_in->value_size,
                   values_byte_addr + old_index * hm_in->value_size, hm_in->value_size);
        }
    }

    LUV_FREE(hm_in->key_hashes);
    LUV_FREE(*keys);
    LUV_FREE(*values);

    *keys = new_keys;
    *values = new_values;
    *hm_in = new_internal;
}

size_t _luv_hash_map_set(struct Luv_HashMapInternal *hm_in, void **keys, void *key)
{
    unsigned char *keys_byte_addr = *(unsigned char **)keys;
    size_t hash = _luv_hash_map_hash_key(hm_in, key);
    size_t index = _luv_hash_map_index_from_hash(hm_in, keys, key, hash);

    if (hm_in->key_hashes[index] == 0) {
        hm_in->count++;
        memcpy(keys_byte_addr + index * hm_in->key_size, key, hm_in->key_size);
    }

    hm_in->key_hashes[index] = hash;
    return index;
}

#undef LUV_HASH_MAP_IMPLEMENTATION
#endif
