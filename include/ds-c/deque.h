#ifndef DS_C_DEQUE_H
#define DS_C_DEQUE_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) growable double-ended queue.
 *
 * These functions work on raw element pointers. Most callers should define
 * a typed handle with DS_DEQUE_DEFINE below; the raw functions remain for
 * callers that choose the element type at runtime.
 *
 * Element type contract: a complete object type without top-level
 * qualifiers, with alignof(T) <= alignof(max_align_t). Array types are not
 * supported. Runtime functions cannot verify the element type; callers must
 * keep elem_size consistent with a supported type.
 *
 * Storage is a circular buffer; logical index 0 is the front. Capacity is
 * limited to min(SIZE_MAX / elem_size, PTRDIFF_MAX / elem_size) elements.
 * Growth starts at 8 elements and doubles; reserve may round up. Requests
 * beyond the limit fail with DS_ERR_OVERFLOW.
 *
 * Elements are copied byte-for-byte and are never cleaned up. Element types
 * that own resources require explicit cleanup. Value and output pointers
 * passed to these functions must not overlap the deque's storage; typed
 * handles copy through local objects and satisfy this restriction.
 *
 * Growing storage invalidates all pointers into it. Removing an element
 * invalidates pointers to that element; clear removes all elements but keeps
 * storage. There is no contiguous data or iterator API; indexing uses logical
 * order.
 *
 * Complexity (excluding allocator callbacks; one copied element costs
 * O(elem_size) bytes): init, free, clear, queries, accessors, and pop are
 * O(1); push_back and push_front are amortized O(1); reserve is O(cap) worst
 * case.
 *
 * Thread safety: not thread-safe. Concurrent access to the same deque
 * requires external synchronization. Separate deques may be used concurrently
 * only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_deque {
    /* Owned ring storage; nullptr when cap == 0. */
    void *data;
    size_t len;
    size_t cap;
    /* Physical index of logical element 0; less than cap when cap > 0. */
    size_t head;
    size_t elem_size;
    ds_allocator alloc;
} ds_deque;

/* Inits non-null d for elem_size > 0; copies alloc; nullptr = default. */
void ds_deque_init(ds_deque *d, size_t elem_size, const ds_allocator *alloc);

/* Frees storage and resets d to an empty state; idempotent; caller owns d. */
void ds_deque_free(ds_deque *d);

/* Sets len and head to 0 without freeing storage. */
void ds_deque_clear(ds_deque *d);

/* Returns the number of elements. */
size_t ds_deque_len(const ds_deque *d);

/* Returns allocated capacity in elements. */
size_t ds_deque_cap(const ds_deque *d);

/* Returns true when d contains no elements. */
bool ds_deque_is_empty(const ds_deque *d);

/* Ensures cap >= min_cap, rounding up; over-limit -> DS_ERR_OVERFLOW;
 * d unchanged on failure. */
ds_status ds_deque_reserve(ds_deque *d, size_t min_cap);

/* Appends a copy of value (borrowed); status; unchanged on failure. */
ds_status ds_deque_push_back(ds_deque *d, const void *value);

/* Prepends a copy of value (borrowed); status; unchanged on failure. */
ds_status ds_deque_push_front(ds_deque *d, const void *value);

/* Removes last into non-null out; returns out; d must be non-empty. */
void *ds_deque_pop_back(ds_deque *d, void *out);

/* Removes first into non-null out; returns out; d must be non-empty. */
void *ds_deque_pop_front(ds_deque *d, void *out);

/* Copies index < len into non-null out; returns out; caller owns out. */
void *ds_deque_get(const ds_deque *d, size_t index, void *out);

/* Copies value into index < len; borrowed; caller owns value. */
void ds_deque_set(ds_deque *d, size_t index, const void *value);

/* Returns borrowed pointer to index < len; until removal, reallocation,
 * or free. */
void *ds_deque_at(ds_deque *d, size_t index);

/* Returns borrowed const pointer to index < len; until removal, reallocation,
 * or free. */
const void *ds_deque_cat(const ds_deque *d, size_t index);

/*
 * Typed deque handles.
 *
 * DS_DEQUE_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name         - handle type wrapping ds_deque
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * Value parameters are converted to the element type at the function call.
 * The generated functions are static inline, have internal linkage, and
 * inherit the runtime API's ownership, lifetime, failure, invalidation,
 * complexity, and thread-safety contracts.
 */
#define DS_DEQUE_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_deque base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *d) {                                                      \
        ds_deque_init(&d->base, sizeof(name##_elem), nullptr);                                     \
    }                                                                                              \
    static inline void name##_init_with(name *d, const ds_allocator *alloc) {                      \
        ds_deque_init(&d->base, sizeof(name##_elem), (alloc));                                     \
    }                                                                                              \
    static inline void name##_free(name *d) {                                                      \
        ds_deque_free(&d->base);                                                                   \
    }                                                                                              \
    static inline void name##_clear(name *d) {                                                     \
        ds_deque_clear(&d->base);                                                                  \
    }                                                                                              \
    static inline size_t name##_len(const name *d) {                                               \
        return ds_deque_len(&d->base);                                                             \
    }                                                                                              \
    static inline size_t name##_cap(const name *d) {                                               \
        return ds_deque_cap(&d->base);                                                             \
    }                                                                                              \
    static inline bool name##_is_empty(const name *d) {                                            \
        return ds_deque_is_empty(&d->base);                                                        \
    }                                                                                              \
    static inline ds_status name##_reserve(name *d, size_t min_cap) {                              \
        return ds_deque_reserve(&d->base, min_cap);                                                \
    }                                                                                              \
    static inline ds_status name##_push_back(name *d, name##_elem value) {                         \
        return ds_deque_push_back(&d->base, &value);                                               \
    }                                                                                              \
    static inline ds_status name##_push_front(name *d, name##_elem value) {                        \
        return ds_deque_push_front(&d->base, &value);                                              \
    }                                                                                              \
    static inline name##_elem name##_pop_back(name *d) {                                           \
        name##_elem value;                                                                         \
        ds_deque_pop_back(&d->base, &value);                                                       \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_pop_front(name *d) {                                          \
        name##_elem value;                                                                         \
        ds_deque_pop_front(&d->base, &value);                                                      \
        return value;                                                                              \
    }                                                                                              \
    static inline void name##_set(name *d, size_t index, name##_elem value) {                      \
        ds_deque_set(&d->base, index, &value);                                                     \
    }                                                                                              \
    static inline name##_elem name##_get(const name *d, size_t index) {                            \
        name##_elem value;                                                                         \
        ds_deque_get(&d->base, index, &value);                                                     \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem *name##_at(name *d, size_t index) {                                  \
        return (name##_elem *)ds_deque_at(&d->base, index);                                        \
    }                                                                                              \
    static inline const name##_elem *name##_cat(const name *d, size_t index) {                     \
        return (const name##_elem *)ds_deque_cat(&d->base, index);                                 \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_DEQUE_H */
