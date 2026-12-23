#ifndef DS_C_PRIORITY_QUEUE_H
#define DS_C_PRIORITY_QUEUE_H

#include <stddef.h>

#include "ds/heap.h"
#include "status.h"

/*
 * Priority queue over ds_heap. Caller owns *pq; pq owns its backing storage.
 * Elements are copied bytewise and never cleaned up. Resources referenced by
 * those bytes remain caller-owned.
 *
 * elem_size must be > 0. Element type must be a complete, unqualified,
 * non-array object type with alignof(T) <= alignof(max_align_t); runtime calls
 * cannot verify elem_size.
 *
 * compare must be non-null and receive the same ctx passed to init. It returns
 * negative, zero, or positive as lhs has higher, equal, or lower priority than
 * rhs. peek copies an element of highest priority without removing it; pop
 * copies and removes an element of highest priority; equal priorities are not
 * ordered. compare must not modify the queue or retain element pointers. ctx
 * must outlive the queue and remain stable.
 *
 * value and out pointers must be non-null and must not overlap the backing
 * storage. push returns DS_ERR_NOMEM or DS_ERR_OVERFLOW and leaves pq unchanged
 * on failure. pop and peek return false on an empty queue without changing pq
 * or out. clear discards all elements and retains capacity, compare, and ctx.
 * free is idempotent. Calls are not thread-safe.
 *
 * Complexity excluding compare calls: init, len, peek, and clear are O(1);
 * push is O(log len) amortized; pop is O(log len); free is O(1).
 */
typedef struct ds_priority_queue {
    ds_heap base;
} ds_priority_queue;

/* Init for elem_size > 0 and a non-null compare callback. */
void ds_priority_queue_init(
    ds_priority_queue *pq, size_t elem_size, ds_heap_compare_fn compare, void *ctx
);

/* Idempotent; zeroes pq. */
void ds_priority_queue_free(ds_priority_queue *pq);

size_t ds_priority_queue_len(const ds_priority_queue *pq);

ds_status ds_priority_queue_push(ds_priority_queue *pq, const void *value);

/* Copies the highest-priority element to out and removes it; false when empty. */
bool ds_priority_queue_pop(ds_priority_queue *pq, void *out);

/* Copies the highest-priority element to out without removing it; false when empty. */
bool ds_priority_queue_peek(const ds_priority_queue *pq, void *out);

/* Removes all elements; capacity is retained. */
void ds_priority_queue_clear(ds_priority_queue *pq);

#endif /* DS_C_PRIORITY_QUEUE_H */
