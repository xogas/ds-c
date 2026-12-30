#ifndef DS_C_INTERNAL_H
#define DS_C_INTERNAL_H

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
#error "ds-c requires C23 or later"
#endif

#include <stdckdint.h>
#include <stddef.h>

/* Internal helpers shared by container implementations; must not depend on any container type. */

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
