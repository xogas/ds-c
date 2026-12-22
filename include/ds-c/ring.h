#ifndef DS_C_RING_H
#define DS_C_RING_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) fixed-capacity FIFO ring queue.
 *
 * These functions work on raw element pointers. Most callers should define
 * a typed handle with DS_RING_DEFINE below; the raw functions remain for
 * callers that choose the element type at runtime.
 *
 * Element type contract: a complete object type without top-level
 * qualifiers, with alignof(T) <= alignof(max_align_t). Array types are not
 * supported. Runtime functions cannot verify the element type; callers must
 * keep elem_size consistent with a supported type.
 *
 * Capacity is fixed at init and limited to min(SIZE_MAX / elem_size,
 * PTRDIFF_MAX / elem_size) elements; the ring never grows. init allocates
 * the storage once. elem_size and capacity must be greater than 0. A
 * capacity beyond the limit fails with DS_ERR_OVERFLOW; allocation failure
 * returns DS_ERR_NOMEM. On init failure r is zeroed and may be freed, but no
 * other operation is valid until a later successful init.
 *
 * Elements are copied byte-for-byte and are never cleaned up. Element types
 * that own resources require explicit cleanup before removal, clear, or
 * free. push copies a value to the back and returns false without modifying
 * the ring when full. pop and peek copy the front into caller-owned out and
 * require a non-empty ring. Value and output pointers must not overlap the
 * ring's storage; typed handles copy through local objects.
 *
 * No operation returns a borrowed element pointer. Storage never
 * reallocates. clear removes all elements but keeps storage. There is no
 * data or iterator API.
 *
 * Complexity (excluding allocator callbacks; one copied element costs
 * O(elem_size) bytes): init is O(1) plus one allocation; free, clear,
 * queries, push, pop, and peek are O(1).
 *
 * Thread safety: not thread-safe. Concurrent access to the same ring
 * requires external synchronization. Separate rings may be used concurrently
 * only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_ring {
    /* Owned ring storage; nullptr when cap == 0. */
    void *data;
    size_t len;
    size_t cap;
    /* Physical index of the front element; less than cap when cap > 0. */
    size_t head;
    size_t elem_size;
    ds_allocator alloc;
} ds_ring;

/* Inits non-null r for elem_size > 0 and capacity > 0; copies alloc;
 * nullptr = default; allocates capacity slots; returns DS_OK or an error and
 * zeroes r on failure. */
ds_status ds_ring_init(ds_ring *r, size_t elem_size, size_t capacity, const ds_allocator *alloc);

/* Frees storage and resets r to zero; idempotent; caller owns r. */
void ds_ring_free(ds_ring *r);

/* Sets len and head to 0 without freeing storage. */
void ds_ring_clear(ds_ring *r);

/* Returns the number of elements. */
size_t ds_ring_len(const ds_ring *r);

/* Returns the fixed capacity in elements. */
size_t ds_ring_cap(const ds_ring *r);

/* Returns true when r contains no elements. */
bool ds_ring_is_empty(const ds_ring *r);

/* Returns true when r contains cap elements. */
bool ds_ring_is_full(const ds_ring *r);

/* Copies value (borrowed) to the back; returns false when full and leaves r
 * unchanged. */
bool ds_ring_push(ds_ring *r, const void *value);

/* Removes the front into non-null out; returns out; r must be non-empty. */
void *ds_ring_pop(ds_ring *r, void *out);

/* Copies the front into non-null out; returns out; r must be non-empty. */
void *ds_ring_peek(const ds_ring *r, void *out);

/*
 * Typed ring handles.
 *
 * DS_RING_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name         - handle type wrapping ds_ring
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * init and init_with take the fixed capacity and return a status. push
 * returns bool; pop and peek return the element by copy. Value parameters
 * are converted to the element type at the function call. The generated
 * functions are static inline, have internal linkage, and inherit the
 * runtime API's ownership, lifetime, failure, invalidation, complexity, and
 * thread-safety contracts.
 */
#define DS_RING_DEFINE(name, type)                                                                  \
    typedef typeof_unqual(type) name##_elem;                                                        \
    typedef struct name {                                                                           \
        ds_ring base;                                                                               \
    } name;                                                                                         \
    static inline ds_status name##_init(name *r, size_t capacity) {                                 \
        return ds_ring_init(&r->base, sizeof(name##_elem), capacity, nullptr);                      \
    }                                                                                               \
    static inline ds_status name##_init_with(name *r, size_t capacity, const ds_allocator *alloc) { \
        return ds_ring_init(&r->base, sizeof(name##_elem), capacity, (alloc));                      \
    }                                                                                               \
    static inline void name##_free(name *r) {                                                       \
        ds_ring_free(&r->base);                                                                     \
    }                                                                                               \
    static inline void name##_clear(name *r) {                                                      \
        ds_ring_clear(&r->base);                                                                    \
    }                                                                                               \
    static inline size_t name##_len(const name *r) {                                                \
        return ds_ring_len(&r->base);                                                               \
    }                                                                                               \
    static inline size_t name##_cap(const name *r) {                                                \
        return ds_ring_cap(&r->base);                                                               \
    }                                                                                               \
    static inline bool name##_is_empty(const name *r) {                                             \
        return ds_ring_is_empty(&r->base);                                                          \
    }                                                                                               \
    static inline bool name##_is_full(const name *r) {                                              \
        return ds_ring_is_full(&r->base);                                                           \
    }                                                                                               \
    static inline bool name##_push(name *r, name##_elem value) {                                    \
        return ds_ring_push(&r->base, &value);                                                      \
    }                                                                                               \
    static inline name##_elem name##_pop(name *r) {                                                 \
        name##_elem value;                                                                          \
        ds_ring_pop(&r->base, &value);                                                              \
        return value;                                                                               \
    }                                                                                               \
    static inline name##_elem name##_peek(const name *r) {                                          \
        name##_elem value;                                                                          \
        ds_ring_peek(&r->base, &value);                                                             \
        return value;                                                                               \
    }                                                                                               \
    static_assert(                                                                                  \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t"  \
    )

#endif /* DS_C_RING_H */
