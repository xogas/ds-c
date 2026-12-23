#ifndef DS_C_HEAP_H
#define DS_C_HEAP_H

#include <stddef.h>

#include "ds/vector.h"
#include "status.h"

typedef int (*ds_heap_compare_fn)(const void *lhs, const void *rhs, void *ctx);

/*
 * Type-erased binary heap backed by ds_vector.
 *
 * Caller owns *heap; heap owns its backing storage. Elements are copied
 * bytewise and never cleaned up. Resources referenced by those bytes remain
 * caller-owned. No borrowed pointers or iterators are exposed.
 *
 * elem_size must be > 0. Element type must be a complete, unqualified,
 * non-array object type with alignof(T) <= alignof(max_align_t); runtime calls
 * cannot verify elem_size.
 *
 * compare must be non-null and receive the same ctx passed to init. It returns
 * negative, zero, or positive as lhs has higher, equal, or lower priority than
 * rhs. The heap top is an element that compares less than or equal to every
 * other element; equal elements are not ordered. compare must not modify the
 * heap or retain element pointers. ctx must outlive the heap and remain stable.
 *
 * value and out pointers must be non-null and must not overlap the backing
 * storage. push copies value and restores the heap order. pop copies the top
 * element to out and removes it; peek copies the top element without removing
 * it. pop and peek return false on an empty heap without changing heap or out.
 * push returns DS_ERR_NOMEM or DS_ERR_OVERFLOW and leaves heap unchanged on
 * failure. clear discards all elements and retains capacity, compare, and ctx.
 * free is idempotent. Calls are not thread-safe.
 *
 * Complexity excluding compare calls: init, len, peek, and clear are O(1);
 * push is O(log len) amortized; pop is O(log len); free is O(1).
 */
typedef struct ds_heap {
    ds_vector base;
    ds_heap_compare_fn compare;
    void *ctx;
} ds_heap;

/* Init for elem_size > 0 and a non-null compare callback. */
void ds_heap_init(ds_heap *heap, size_t elem_size, ds_heap_compare_fn compare, void *ctx);

/* Idempotent; zeroes heap. */
void ds_heap_free(ds_heap *heap);

size_t ds_heap_len(const ds_heap *heap);

ds_status ds_heap_push(ds_heap *heap, const void *value);

/* Copies the top element to out and removes it; returns false when empty. */
bool ds_heap_pop(ds_heap *heap, void *out);

/* Copies the top element to out without removing it; returns false when empty. */
bool ds_heap_peek(const ds_heap *heap, void *out);

/* Removes all elements; capacity is retained. */
void ds_heap_clear(ds_heap *heap);

#endif /* DS_C_HEAP_H */
