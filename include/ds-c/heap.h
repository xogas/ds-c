#ifndef DS_C_HEAP_H
#define DS_C_HEAP_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) binary min-heap.
 *
 * The heap owns its contiguous element storage; the caller owns the
 * ds_heap object and resources referenced by elements. Element type
 * contract: a complete object type without top-level qualifiers, with
 * alignof <= alignof(max_align_t); array types are not supported. Runtime
 * functions cannot verify the type; callers must keep elem_size consistent.
 *
 * Elements are copied byte-for-byte. compare returns negative when lhs has
 * higher priority than rhs, zero when they tie, and positive when lhs has
 * lower priority. This is a min-heap: the root compares no greater than its
 * children, and pop returns elements in nondecreasing compare order. Equal-
 * priority elements may be popped in any order. For a max-heap, invert
 * compare. compare and ctx must remain stable while elements are stored;
 * callbacks must not modify the heap or retain element pointers beyond the
 * call.
 *
 * Capacity is limited to min(SIZE_MAX / elem_size, PTRDIFF_MAX / elem_size)
 * elements. Growth starts at 8 elements and doubles; reserve may round up.
 * Requests beyond the limit fail with DS_ERR_OVERFLOW.
 *
 * No operation returns a borrowed element pointer. peek and pop copy the
 * root into caller-owned out. Value, output, and build array pointers must
 * not overlap heap storage.
 *
 * build replaces all contents with count copied values and heapifies them;
 * count == 0 clears the heap.
 *
 * reserve, push, and build may allocate. Failure returns DS_ERR_NOMEM or
 * DS_ERR_OVERFLOW and leaves length, capacity, contents, and ownership
 * unchanged. pop and peek require a non-empty heap; pop and peek require a
 * non-null out pointer.
 *
 * Overwriting elements through build, removing through pop, clearing, or
 * freeing requires caller cleanup of element resources first.
 *
 * Complexity (excluding compare and allocator callbacks; one copied element
 * costs O(elem_size) bytes): init, clear, queries, and peek are O(1); push
 * and pop are O(log len) plus element copies; build is O(len) plus reserve;
 * reserve is O(cap) worst case; free is O(1) excluding the allocator
 * callback.
 *
 * Thread safety: not thread-safe. Concurrent access to the same heap
 * requires external synchronization. Separate heaps may be used concurrently
 * only if allocator callbacks, compare callbacks, and shared contexts are
 * safe.
 */
typedef int (*ds_heap_compare_fn)(const void *lhs, const void *rhs, void *ctx);

typedef struct ds_heap {
    /* Owned element storage; nullptr when cap == 0. */
    unsigned char *data;
    size_t len;
    size_t cap;
    size_t elem_size;
    ds_heap_compare_fn compare;
    void *ctx;
    ds_allocator alloc;
} ds_heap;

/* Inits non-null heap for elem_size > 0 and non-null compare; copies alloc;
 * nullptr = default; ctx is caller-owned. */
void ds_heap_init(
    ds_heap *heap, size_t elem_size, ds_heap_compare_fn compare, void *ctx,
    const ds_allocator *alloc
);

/* Frees storage and resets heap; idempotent; caller owns heap. */
void ds_heap_free(ds_heap *heap);

/* Sets len to 0 without freeing storage. */
void ds_heap_clear(ds_heap *heap);

/* Returns the number of elements. */
size_t ds_heap_len(const ds_heap *heap);

/* Returns allocated capacity in elements. */
size_t ds_heap_cap(const ds_heap *heap);

/* Returns true when heap contains no elements. */
bool ds_heap_is_empty(const ds_heap *heap);

/* Ensures cap >= min_cap; may allocate; failure leaves heap unchanged. */
ds_status ds_heap_reserve(ds_heap *heap, size_t min_cap);

/* Replaces contents with count copied values and heapifies; count == 0 clears;
 * values may be null only when count == 0; may allocate; failure leaves heap
 * unchanged. */
ds_status ds_heap_build(ds_heap *heap, const void *values, size_t count);

/* Inserts a copy of value; may allocate; failure leaves heap unchanged. */
ds_status ds_heap_push(ds_heap *heap, const void *value);

/* Removes and copies the minimum into non-null out; returns out; non-empty. */
void *ds_heap_pop(ds_heap *heap, void *out);

/* Copies the minimum into non-null out without removing it; returns out;
 * non-empty. */
void *ds_heap_peek(const ds_heap *heap, void *out);

#endif /* DS_C_HEAP_H */
