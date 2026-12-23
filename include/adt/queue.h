#ifndef DS_C_QUEUE_H
#define DS_C_QUEUE_H

#include <stddef.h>

#include "ds/ring_buffer.h"
#include "status.h"

/*
 * FIFO queue over ds_ring_buffer. Caller owns *q; q owns its backing storage.
 * Elements are copied bytewise and never cleaned up.
 *
 * Element type must be a complete, unqualified, non-array object type with
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify elem_size.
 * Allocation failure returns DS_ERR_NOMEM; over-limit pushes return
 * DS_ERR_OVERFLOW; push failures leave q unchanged. Pop and peek return false
 * on an empty queue without changing q or out. Calls are not thread-safe.
 *
 * Value and out pointers must be non-null. No pointer into backing storage is
 * exposed.
 *
 * Complexity: push amortized O(1); pop, peek, len, clear, and free O(1).
 */
typedef struct ds_queue {
    ds_ring_buffer base;
} ds_queue;

/* elem_size must be > 0. */
void ds_queue_init(ds_queue *q, size_t elem_size);

/* Idempotent; zeroes q. */
void ds_queue_free(ds_queue *q);

size_t ds_queue_len(const ds_queue *q);

ds_status ds_queue_push(ds_queue *q, const void *value);

/* Removes the front element into out; returns false when empty. */
bool ds_queue_pop(ds_queue *q, void *out);

/* Copies the front element into out without removing it; returns false when empty. */
bool ds_queue_peek(const ds_queue *q, void *out);

/* Removes all elements; capacity is retained. */
void ds_queue_clear(ds_queue *q);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API.
 * Use at file scope with a trailing semicolon. push takes the element type;
 * pop and peek write through an out pointer of the element type and return
 * false when empty. Wrappers inherit the runtime contract.
 */
#define DS_QUEUE_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_queue base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *q) {                                                      \
        ds_queue_init(&q->base, sizeof(name##_elem));                                              \
    }                                                                                              \
    static inline void name##_free(name *q) {                                                      \
        ds_queue_free(&q->base);                                                                   \
    }                                                                                              \
    static inline size_t name##_len(const name *q) {                                               \
        return ds_queue_len(&q->base);                                                             \
    }                                                                                              \
    static inline ds_status name##_push(name *q, name##_elem value) {                              \
        return ds_queue_push(&q->base, &value);                                                    \
    }                                                                                              \
    static inline bool name##_pop(name *q, name##_elem *out) {                                     \
        return ds_queue_pop(&q->base, out);                                                        \
    }                                                                                              \
    static inline bool name##_peek(const name *q, name##_elem *out) {                              \
        return ds_queue_peek(&q->base, out);                                                       \
    }                                                                                              \
    static inline void name##_clear(name *q) {                                                     \
        ds_queue_clear(&q->base);                                                                  \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_QUEUE_H */
