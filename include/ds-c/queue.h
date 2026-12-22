#ifndef DS_C_QUEUE_H
#define DS_C_QUEUE_H

#include <stddef.h>

#include "allocator.h"
#include "deque.h"
#include "status.h"

/*
 * Runtime (type-erased) FIFO queue adapter over ds_deque.
 *
 * The queue adds no storage of its own: base is a ds_deque, and
 * allocation, element alignment, ownership, pointer invalidation, and
 * failure behavior are inherited from deque.h. The adapter exposes only
 * FIFO operations; no index, borrowed pointer, two-ended operation, or
 * capacity control is provided.
 *
 * Elements are copied byte-for-byte and are never cleaned up. push copies
 * value (borrowed) to the back and may allocate; failure returns
 * DS_ERR_NOMEM or DS_ERR_OVERFLOW and leaves the queue unchanged. pop and
 * peek require a non-empty queue, copy the front into non-null out, and
 * return out; pop removes it and peek leaves it. Value and output pointers
 * must not overlap the queue's storage; typed handles copy through local
 * objects.
 *
 * clear removes all elements but keeps storage. free is idempotent and
 * resets the queue. The caller owns the ds_queue object and any resources
 * referenced by its elements.
 *
 * Complexity (excluding allocator callbacks; one copied element costs
 * O(elem_size) bytes): init, free, clear, queries, peek, and pop are O(1);
 * push is amortized O(1).
 *
 * Thread safety: not thread-safe. Concurrent access to the same queue
 * requires external synchronization. Separate queues may be used concurrently
 * only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_queue {
    /* Owned deque storage; the queue adds no separate storage. */
    ds_deque base;
} ds_queue;

/* Inits non-null q for elem_size > 0; copies alloc; nullptr = default. */
void ds_queue_init(ds_queue *q, size_t elem_size, const ds_allocator *alloc);

/* Frees storage and resets q to zero; idempotent; caller owns q. */
void ds_queue_free(ds_queue *q);

/* Sets len to 0 without freeing storage. */
void ds_queue_clear(ds_queue *q);

/* Returns the number of elements. */
size_t ds_queue_len(const ds_queue *q);

/* Returns true when q contains no elements. */
bool ds_queue_is_empty(const ds_queue *q);

/* Copies value (borrowed) to the back; may allocate; unchanged on failure. */
ds_status ds_queue_push(ds_queue *q, const void *value);

/* Removes the front into non-null out; returns out; q must be non-empty. */
void *ds_queue_pop(ds_queue *q, void *out);

/* Copies the front into non-null out; returns out; q must be non-empty. */
void *ds_queue_peek(const ds_queue *q, void *out);

/*
 * Typed queue handles.
 *
 * DS_QUEUE_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name         - handle type wrapping ds_queue
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * push returns ds_status; pop and peek require a non-empty queue and return
 * the front element by copy. Value parameters are converted to the element
 * type at the function call. The generated functions are static inline,
 * have internal linkage, and inherit the runtime API's ownership, lifetime,
 * failure, invalidation, complexity, and thread-safety contracts.
 */
#define DS_QUEUE_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_queue base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *q) {                                                      \
        ds_queue_init(&q->base, sizeof(name##_elem), nullptr);                                     \
    }                                                                                              \
    static inline void name##_init_with(name *q, const ds_allocator *alloc) {                      \
        ds_queue_init(&q->base, sizeof(name##_elem), (alloc));                                     \
    }                                                                                              \
    static inline void name##_free(name *q) {                                                      \
        ds_queue_free(&q->base);                                                                   \
    }                                                                                              \
    static inline void name##_clear(name *q) {                                                     \
        ds_queue_clear(&q->base);                                                                  \
    }                                                                                              \
    static inline size_t name##_len(const name *q) {                                               \
        return ds_queue_len(&q->base);                                                             \
    }                                                                                              \
    static inline bool name##_is_empty(const name *q) {                                            \
        return ds_queue_is_empty(&q->base);                                                        \
    }                                                                                              \
    static inline ds_status name##_push(name *q, name##_elem value) {                              \
        return ds_queue_push(&q->base, &value);                                                    \
    }                                                                                              \
    static inline name##_elem name##_pop(name *q) {                                                \
        name##_elem value;                                                                         \
        ds_queue_pop(&q->base, &value);                                                            \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_peek(const name *q) {                                         \
        name##_elem value;                                                                         \
        ds_queue_peek(&q->base, &value);                                                           \
        return value;                                                                              \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_QUEUE_H */
