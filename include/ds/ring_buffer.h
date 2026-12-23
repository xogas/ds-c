#ifndef DS_C_RING_BUFFER_H
#define DS_C_RING_BUFFER_H

#include <stddef.h>

#include "status.h"

/*
 * Type-erased growable ring buffer. Caller owns *rb; rb owns its backing
 * storage. Elements are copied bytewise and never cleaned up.
 *
 * Element type must be a complete, unqualified, non-array object type with
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify elem_size.
 * Capacity is capped at min(SIZE_MAX, PTRDIFF_MAX) / elem_size; over-limit
 * requests return DS_ERR_OVERFLOW. Allocation failure returns DS_ERR_NOMEM;
 * failures leave rb unchanged. Calls are not thread-safe.
 *
 * push adds at the back; push_front adds at the front. pop and peek observe the
 * front; pop_back and peek_back observe the back. head is the index of the
 * front element in data and is 0 when len == 0. value and out must be non-null
 * and must not overlap the backing storage. No pointer into the backing
 * storage is exposed. pop, pop_back, peek, and peek_back require len > 0.
 * Treat the struct fields as read-only; use the functions to change the
 * buffer.
 *
 * Complexity: push and push_front amortized O(1); reserve O(len); pop,
 * pop_back, peek, peek_back, clear, len, cap, init, and free O(1).
 */
typedef struct ds_ring_buffer {
    /* Owned by the ring buffer; nullptr when cap == 0. */
    void *data;
    /* Index of the first element in data; 0 when len == 0. */
    size_t head;
    size_t len;
    size_t cap;
    size_t elem_size;
} ds_ring_buffer;

/* elem_size must be > 0. */
void ds_ring_buffer_init(ds_ring_buffer *rb, size_t elem_size);

/* Idempotent; frees storage and zeroes rb. */
void ds_ring_buffer_free(ds_ring_buffer *rb);

size_t ds_ring_buffer_len(const ds_ring_buffer *rb);

size_t ds_ring_buffer_cap(const ds_ring_buffer *rb);

/* Rounds capacity up; never shrinks. */
ds_status ds_ring_buffer_reserve(ds_ring_buffer *rb, size_t min_cap);

/* Discards all elements without freeing capacity. */
void ds_ring_buffer_clear(ds_ring_buffer *rb);

/* Adds value at the back; grows as needed. */
ds_status ds_ring_buffer_push(ds_ring_buffer *rb, const void *value);

/* Adds value at the front; grows as needed. */
ds_status ds_ring_buffer_push_front(ds_ring_buffer *rb, const void *value);

/* Copies the front element to out and removes it. */
void *ds_ring_buffer_pop(ds_ring_buffer *rb, void *out);

/* Copies the front element to out without removing it. */
void *ds_ring_buffer_peek(const ds_ring_buffer *rb, void *out);

/* Copies the back element to out and removes it. */
void *ds_ring_buffer_pop_back(ds_ring_buffer *rb, void *out);

/* Copies the back element to out without removing it. */
void *ds_ring_buffer_peek_back(const ds_ring_buffer *rb, void *out);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API.
 * Use at file scope with a trailing semicolon. Value parameters use the
 * element type. Wrappers inherit the runtime contract.
 */
#define DS_RING_BUFFER_DEFINE(name, type)                                                          \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_ring_buffer base;                                                                       \
    } name;                                                                                        \
    static inline void name##_init(name *rb) {                                                     \
        ds_ring_buffer_init(&rb->base, sizeof(name##_elem));                                       \
    }                                                                                              \
    static inline void name##_free(name *rb) {                                                     \
        ds_ring_buffer_free(&rb->base);                                                            \
    }                                                                                              \
    static inline size_t name##_len(const name *rb) {                                              \
        return ds_ring_buffer_len(&rb->base);                                                      \
    }                                                                                              \
    static inline size_t name##_cap(const name *rb) {                                              \
        return ds_ring_buffer_cap(&rb->base);                                                      \
    }                                                                                              \
    static inline ds_status name##_reserve(name *rb, size_t min_cap) {                             \
        return ds_ring_buffer_reserve(&rb->base, min_cap);                                         \
    }                                                                                              \
    static inline void name##_clear(name *rb) {                                                    \
        ds_ring_buffer_clear(&rb->base);                                                           \
    }                                                                                              \
    static inline ds_status name##_push(name *rb, name##_elem value) {                             \
        return ds_ring_buffer_push(&rb->base, &value);                                             \
    }                                                                                              \
    static inline ds_status name##_push_front(name *rb, name##_elem value) {                       \
        return ds_ring_buffer_push_front(&rb->base, &value);                                       \
    }                                                                                              \
    static inline name##_elem name##_pop(name *rb) {                                               \
        name##_elem value;                                                                         \
        ds_ring_buffer_pop(&rb->base, &value);                                                     \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_peek(const name *rb) {                                        \
        name##_elem value;                                                                         \
        ds_ring_buffer_peek(&rb->base, &value);                                                    \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_pop_back(name *rb) {                                          \
        name##_elem value;                                                                         \
        ds_ring_buffer_pop_back(&rb->base, &value);                                                \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_peek_back(const name *rb) {                                   \
        name##_elem value;                                                                         \
        ds_ring_buffer_peek_back(&rb->base, &value);                                               \
        return value;                                                                              \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_RING_BUFFER_H */
