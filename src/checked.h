#ifndef DS_C_CHECKED_H
#define DS_C_CHECKED_H

#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Internal size arithmetic helpers.
 *
 * The boolean helpers return true on success and false on overflow.
 */

/* Adds a and b; true on success, stores the result in out. */
[[maybe_unused]] static inline bool ds_checked_size_add(size_t a, size_t b, size_t *out) {
    return !ckd_add(out, a, b);
}

/* Multiplies a and b; true on success, stores the result in out. */
[[maybe_unused]] static inline bool ds_checked_size_mul(size_t a, size_t b, size_t *out) {
    return !ckd_mul(out, a, b);
}

/* Returns the maximum element count for elem_size, capped by the byte ranges
 * of SIZE_MAX and PTRDIFF_MAX; returns 0 when elem_size is 0. */
[[maybe_unused]] static inline size_t ds_capacity_limit(size_t elem_size) {
    if (elem_size == 0) {
        return 0;
    }
    size_t size_cap = SIZE_MAX / elem_size;
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / elem_size;
    return size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
}

#endif /* DS_C_CHECKED_H */
