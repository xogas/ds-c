#ifndef DS_C_INTERNAL_H
#define DS_C_INTERNAL_H

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
#error "ds-c requires C23 or later"
#endif

#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Internal helpers shared by container implementations.
 *
 * Nothing here is part of the public API; these helpers do not depend on
 * any container type and must never include or reference one.
 */

/* Returns the maximum element count for elem_size, capped by the byte
 * ranges of SIZE_MAX and PTRDIFF_MAX; returns 0 when elem_size is 0. */
static inline size_t ds_internal_capacity_limit(size_t elem_size) {
    if (elem_size == 0) {
        return 0;
    }
    size_t size_cap = SIZE_MAX / elem_size;
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / elem_size;
    return size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
}

/* Returns the grown capacity for a request of min_cap: starts at initial
 * when cap is 0, doubles until reaching min_cap, and stops at max_cap;
 * falls back to min_cap when doubling would overflow or pass max_cap.
 * initial and min_cap must not exceed max_cap. */
static inline size_t ds_internal_grow_capacity(size_t cap, size_t initial, size_t min_cap, size_t max_cap) {
    size_t new_cap = cap == 0 ? initial : cap;
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    while (new_cap < min_cap) {
        size_t doubled = 0;
        if (ckd_mul(&doubled, new_cap, 2) || doubled > max_cap) {
            new_cap = min_cap;
            break;
        }
        new_cap = doubled;
    }
    return new_cap;
}

/* Rounds value up to a multiple of alignment; returns false on overflow.
 * alignment must be > 0. */
static inline bool ds_internal_align_up(size_t value, size_t alignment, size_t *out) {
    if (alignment == 0) {
        return false;
    }
    size_t sum = 0;
    if (ckd_add(&sum, value, alignment - 1)) {
        return false;
    }
    *out = sum - (sum % alignment);
    return true;
}

/*
 * Reserves a section of size bytes aligned to alignment in a node layout.
 * *cursor is the current end of the layout. On success it advances past the
 * section and *start, when non-null, receives the section's offset. On
 * failure the outputs are unchanged.
 */
static inline bool ds_internal_layout_reserve(size_t *cursor, size_t alignment, size_t size, size_t *start) {
    size_t aligned = 0;
    if (!ds_internal_align_up(*cursor, alignment, &aligned)) {
        return false;
    }
    size_t end = 0;
    if (ckd_add(&end, aligned, size)) {
        return false;
    }
    *cursor = end;
    if (start != nullptr) {
        *start = aligned;
    }
    return true;
}

#endif /* DS_C_INTERNAL_H */
