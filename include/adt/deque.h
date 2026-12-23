#ifndef DS_C_DEQUE_H
#define DS_C_DEQUE_H

#include <stddef.h>

#include "ds/ring_buffer.h"
#include "status.h"

/*
 * Double-ended queue over ds_ring_buffer. Caller owns *d; d owns its backing
 * storage. Elements are copied bytewise and never cleaned up.
 *
 * Element type must be a complete, unqualified, non-array object type with
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify elem_size.
 * Allocation failure returns DS_ERR_NOMEM; over-limit pushes return
 * DS_ERR_OVERFLOW; push failures leave d unchanged. Pop and peek functions
 * return false on an empty deque without changing d or out. Calls are not
 * thread-safe.
 *
 * Value and out pointers must be non-null. No pointer into backing storage is
 * exposed.
 *
 * Complexity: push_front and push_back amortized O(1); pop_front, pop_back,
 * peek_front, peek_back, len, clear, and free O(1).
 */
typedef struct ds_deque {
    ds_ring_buffer base;
} ds_deque;

/* elem_size must be > 0. */
void ds_deque_init(ds_deque *d, size_t elem_size);

/* Idempotent; zeroes d. */
void ds_deque_free(ds_deque *d);

size_t ds_deque_len(const ds_deque *d);

/* Adds value at the front; grows as needed. */
ds_status ds_deque_push_front(ds_deque *d, const void *value);

/* Adds value at the back; grows as needed. */
ds_status ds_deque_push_back(ds_deque *d, const void *value);

/* Removes the front element into out; returns false when empty. */
bool ds_deque_pop_front(ds_deque *d, void *out);

/* Removes the back element into out; returns false when empty. */
bool ds_deque_pop_back(ds_deque *d, void *out);

/* Copies the front element into out without removing it; returns false when empty. */
bool ds_deque_peek_front(const ds_deque *d, void *out);

/* Copies the back element into out without removing it; returns false when empty. */
bool ds_deque_peek_back(const ds_deque *d, void *out);

/* Removes all elements; capacity is retained. */
void ds_deque_clear(ds_deque *d);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API.
 * Use at file scope with a trailing semicolon. push functions take the element
 * type; pop and peek functions write through an out pointer of the element
 * type and return false when empty. Wrappers inherit the runtime contract.
 */
#define DS_DEQUE_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_deque base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *d) {                                                      \
        ds_deque_init(&d->base, sizeof(name##_elem));                                              \
    }                                                                                              \
    static inline void name##_free(name *d) {                                                      \
        ds_deque_free(&d->base);                                                                   \
    }                                                                                              \
    static inline size_t name##_len(const name *d) {                                               \
        return ds_deque_len(&d->base);                                                             \
    }                                                                                              \
    static inline ds_status name##_push_front(name *d, name##_elem value) {                        \
        return ds_deque_push_front(&d->base, &value);                                              \
    }                                                                                              \
    static inline ds_status name##_push_back(name *d, name##_elem value) {                         \
        return ds_deque_push_back(&d->base, &value);                                               \
    }                                                                                              \
    static inline bool name##_pop_front(name *d, name##_elem *out) {                               \
        return ds_deque_pop_front(&d->base, out);                                                  \
    }                                                                                              \
    static inline bool name##_pop_back(name *d, name##_elem *out) {                                \
        return ds_deque_pop_back(&d->base, out);                                                   \
    }                                                                                              \
    static inline bool name##_peek_front(const name *d, name##_elem *out) {                        \
        return ds_deque_peek_front(&d->base, out);                                                 \
    }                                                                                              \
    static inline bool name##_peek_back(const name *d, name##_elem *out) {                         \
        return ds_deque_peek_back(&d->base, out);                                                  \
    }                                                                                              \
    static inline void name##_clear(name *d) {                                                     \
        ds_deque_clear(&d->base);                                                                  \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_DEQUE_H */
