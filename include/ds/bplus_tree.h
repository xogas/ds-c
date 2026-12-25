#ifndef DS_C_BPLUS_TREE_H
#define DS_C_BPLUS_TREE_H

#include <stddef.h>

#include "status.h"

typedef int (*ds_bplus_tree_compare_fn)(const void *lhs, const void *rhs, void *ctx);
typedef bool (*ds_bplus_tree_visit_fn)(const void *key, const void *value, void *ctx);

struct ds_bplus_tree_node;

/*
 * Runtime byte-oriented ordered map implemented as a B+tree.
 *
 * Caller owns *tree; tree owns its node allocations. Keys and values are copied
 * inline. Resources referenced by those bytes remain caller-owned. No
 * persistent pointers or iterators are exposed; traversal callbacks receive
 * transient pointers.
 *
 * key_size must be > 0; value_size may be 0. Key and value types must have
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify sizes. When
 * value_size is 0, value and out_value pointers may be null.
 *
 * min_degree must be >= 2. Each non-root internal node has between min_degree
 * and 2*min_degree children; the root internal node has at least 2 children.
 * Each non-root leaf stores between min_degree-1 and 2*min_degree-1 records;
 * the root leaf may store fewer. Leaves are linked in key order.
 *
 * compare must be non-null and receive the same ctx passed to init. It returns
 * negative, zero, or positive as lhs orders below, equal to, or above rhs.
 * Equal keys produce zero; insert replaces the value of an equal key. ctx must
 * outlive the tree and remain stable. compare must not modify the tree or
 * retain key pointers.
 *
 * insert adds or replaces an entry; inserted may be null. find copies the
 * value and returns true, or returns false without changing out_value when
 * absent. erase removes a key and returns true when it was present.
 *
 * for_each calls visit for each record in ascending key order. for_each_range
 * visits records with lower <= key < upper; lower and upper are optional and
 * null means unbounded. visit returns true to continue or false to stop. Both
 * traversal functions return true when traversal completed and false when
 * visit stopped it. key and value pointers are valid only during the callback;
 * visit must not modify the tree or retain pointers. value is null when
 * value_size is 0.
 *
 * insert allocates nodes. Storage uses malloc and free directly. insert returns
 * DS_ERR_OVERFLOW when lengths or node layouts overflow, and DS_ERR_NOMEM when
 * allocation fails; failures leave tree and inserted unchanged. erase, clear,
 * and free do not allocate. A replacement does not allocate. init computes
 * node layouts; if layout arithmetic overflows, insert returns
 * DS_ERR_OVERFLOW. clear frees all nodes and keeps configuration. free is
 * idempotent.
 *
 * Complexity excluding compare and visit calls, with t = min_degree: find
 * visits O(log_t len) nodes; insert and erase are O(t log_t len) worst case;
 * traversal is O(visited + log_t len); init, len, and is_empty are O(1);
 * clear and free are O(len). The tree is not thread-safe.
 */
typedef struct ds_bplus_tree {
    struct ds_bplus_tree_node *root;
    size_t len;
    size_t key_size;
    size_t value_size;
    size_t min_degree;
    size_t max_keys;
    size_t max_children;
    size_t leaf_capacity;
    size_t internal_capacity;
    size_t leaf_key_offset;
    size_t leaf_value_offset;
    size_t internal_min_offset;
    size_t leaf_node_bytes;
    size_t internal_node_bytes;
    ds_bplus_tree_compare_fn compare;
    void *ctx;
} ds_bplus_tree;

/* Init for key_size > 0, value_size >= 0, min_degree >= 2, non-null compare. */
void ds_bplus_tree_init(
    ds_bplus_tree *tree,
    size_t key_size,
    size_t value_size,
    size_t min_degree,
    ds_bplus_tree_compare_fn compare,
    void *ctx
);

/* Frees all nodes and zeroes tree; idempotent. */
void ds_bplus_tree_free(ds_bplus_tree *tree);

/* Frees all nodes, retaining key_size, value_size, min_degree, compare, and ctx. */
void ds_bplus_tree_clear(ds_bplus_tree *tree);

size_t ds_bplus_tree_len(const ds_bplus_tree *tree);

bool ds_bplus_tree_is_empty(const ds_bplus_tree *tree);

ds_status ds_bplus_tree_insert(ds_bplus_tree *tree, const void *key, const void *value, bool *inserted);

bool ds_bplus_tree_find(const ds_bplus_tree *tree, const void *key, void *out_value);

bool ds_bplus_tree_erase(ds_bplus_tree *tree, const void *key);

bool ds_bplus_tree_for_each(const ds_bplus_tree *tree, ds_bplus_tree_visit_fn visit, void *ctx);

bool ds_bplus_tree_for_each_range(
    const ds_bplus_tree *tree, const void *lower, const void *upper, ds_bplus_tree_visit_fn visit, void *ctx
);

#endif /* DS_C_BPLUS_TREE_H */
