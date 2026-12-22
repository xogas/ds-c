#ifndef DS_C_UNION_FIND_H
#define DS_C_UNION_FIND_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Index-based disjoint-set union (union-find).
 *
 * Each element is a size_t index in [0, len). There is no element type and
 * no typed handle; adding an index creates a singleton set. The structure
 * owns its node storage and the caller owns the ds_union_find object.
 *
 * add appends a new singleton at index len and stores that index in non-null
 * out. It may allocate and grows capacity as needed; reserve preallocates
 * without adding sets. Growth starts at 8 nodes and doubles. Capacity is
 * limited so node storage byte counts and pointer differences fit; requests
 * beyond the limit fail with DS_ERR_OVERFLOW. Allocating operations return
 * DS_ERR_NOMEM on allocation failure and leave len, cap, storage, all sets,
 * and out unchanged.
 *
 * find returns the root of index after path-compressing the path to that
 * root. unite merges by size and returns true when two sets are merged or
 * false when lhs and rhs already share a root; equal sizes keep the root of
 * lhs. find requires index < len; unite requires lhs < len and rhs < len.
 * find and unite may rewrite parent links but do not change set membership
 * or len. add preserves existing sets.
 *
 * clear discards every set by setting len to 0 while retaining capacity; all
 * previously returned indices become invalid. free releases storage and is
 * idempotent. Indices remain valid across add and reserve. No borrowed
 * pointers are exposed.
 *
 * Complexity (excluding allocator callbacks): init, clear, len, cap, and
 * is_empty are O(1); add is amortized O(1); reserve is O(cap) worst case when
 * storage moves; find and unite are O(log len) worst case and
 * O(alpha(len)) amortized. free is O(1) plus the allocator callback.
 *
 * Thread safety: not thread-safe. Concurrent access to the same structure
 * requires external synchronization. Separate structures may be used
 * concurrently only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_union_find_node ds_union_find_node;

typedef struct ds_union_find {
    /* Owned node storage; nullptr when cap == 0. */
    ds_union_find_node *nodes;
    size_t len;
    size_t cap;
    ds_allocator alloc;
} ds_union_find;

/* Inits non-null uf to an empty state; copies alloc; nullptr = default. */
void ds_union_find_init(ds_union_find *uf, const ds_allocator *alloc);

/* Frees node storage and resets uf; idempotent; caller owns uf. */
void ds_union_find_free(ds_union_find *uf);

/* Discards all sets by setting len to 0; keeps capacity; indices become
 * invalid. */
void ds_union_find_clear(ds_union_find *uf);

/* Returns the number of indices. */
size_t ds_union_find_len(const ds_union_find *uf);

/* Returns allocated capacity in indices. */
size_t ds_union_find_cap(const ds_union_find *uf);

/* Returns true when len is 0. */
bool ds_union_find_is_empty(const ds_union_find *uf);

/* Ensures cap >= min_cap, rounding up; may allocate; over-limit ->
 * DS_ERR_OVERFLOW; uf unchanged on failure. */
ds_status ds_union_find_reserve(ds_union_find *uf, size_t min_cap);

/* Appends a new singleton set and stores its index in non-null out; may
 * allocate; uf and out unchanged on failure. */
ds_status ds_union_find_add(ds_union_find *uf, size_t *out);

/* Returns the root of index; path-compresses; index < len. */
size_t ds_union_find_find(ds_union_find *uf, size_t index);

/* Unites sets containing lhs and rhs; true when merged, false when already
 * same; equal sizes keep lhs's root; lhs, rhs < len. */
bool ds_union_find_unite(ds_union_find *uf, size_t lhs, size_t rhs);

#endif /* DS_C_UNION_FIND_H */
