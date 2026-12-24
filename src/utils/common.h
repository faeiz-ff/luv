#ifndef LUV_UTILS_COMMON_H
#define LUV_UTILS_COMMON_H

#include <stdio.h>
#include <stdlib.h>

#ifndef LUV_MALLOC
#define LUV_MALLOC malloc
#endif

#ifndef LUV_FREE
#define LUV_FREE free
#endif

#ifndef LUV_REALLOC
#define LUV_REALLOC realloc
#endif

#ifndef LUV_CALLOC
#define LUV_CALLOC calloc
#endif

#define LUV_PANIC_ON_NULL(what)                                                                    \
    do {                                                                                           \
        if (!what) {                                                                               \
            fprintf(stderr, "luv: [ERROR] %s:%d: Alloc " #what " fail\n", __FILE__, __LINE__);     \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

#define LUV_TODO(what)                                                                             \
    do {                                                                                           \
        fprintf(stderr, "luv: [TODO] %s:%d: " #what "\n", __FILE__, __LINE__);                     \
        abort();                                                                                   \
    } while (0)

#define LUV_UNREACHABLE(what)                                                                      \
    do {                                                                                           \
        fprintf(stderr, "luv: [UNREACHABLE] %s:%d: " #what "\n", __FILE__, __LINE__);              \
        abort();                                                                                   \
    } while (0)

#endif // LUV_UTILS_COMMON_H
