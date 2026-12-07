#ifndef TOOLS_CORE_COMMON_H
#define TOOLS_CORE_COMMON_H

#include <stddef.h>

/**
 * @brief rounds a size up to the next multiple of an alignment
 *
 * @param n - the size to round up
 * @param align - the alignment to round to; must be a power of two
 *
 * @return the smallest multiple of align that is >= n
 */
static inline size_t align_up(size_t n, size_t align) {
    return (n + align - 1) & ~(align - 1);
}

/* Number of elements in a fixed-size array (not a pointer!) */
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

#endif // TOOLS_CORE_COMMON_H
