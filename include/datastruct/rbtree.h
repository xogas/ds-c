#ifndef DS_C_RBTREE_H
#define DS_C_RBTREE_H

#include <stddef.h>

#include "datastruct/status.h"

typedef int (*ds_rbtree_compare_fn)(const void *lhs, const void *rhs, void *ctx);

struct ds_rbtree_node;

/*
 * Runtime byte-oriented ordered map implemented as a red-black tree.
 *
 * Caller owns *tree; the tree owns one allocation per entry. Keys and values
 * are copied inline. Resources referenced by those bytes remain caller-owned.
 * No borrowed pointers or iterators are exposed.
 *
 * key_size must be > 0; value_size may be 0. Key and value types must have
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify sizes. When
 * value_size is 0, value and out_value pointers may be null.
 *
 * compare must be non-null and receive the same ctx passed to init. It returns
 * negative, zero, or positive as lhs orders below, equal to, or above rhs.
 * Equal keys produce zero; insert replaces the value of an equal key. ctx must
 * outlive the tree and remain stable. compare must not modify the tree or
 * retain key pointers.
 *
 * insert adds or replaces an entry; inserted may be null. find copies the
 * value and returns true, or returns false without changing out_value when
 * absent. erase removes a key and frees its node. The tree maintains standard
 * red-black invariants; callers cannot observe colors.
 *
 * insert allocates one node. Storage uses malloc and free directly. insert
 * returns DS_ERR_OVERFLOW when the key count or node layout would overflow,
 * and DS_ERR_NOMEM when allocation fails; failures leave tree and inserted
 * unchanged. clear frees all nodes and keeps the configured sizes and
 * callback. free is idempotent.
 *
 * Complexity excluding compare calls: init, len, and is_empty are O(1);
 * insert, find, and erase are O(log len) worst case; clear and free are
 * O(len). The tree is not thread-safe.
 */
typedef struct ds_rbtree {
    /* Owned root node; nullptr when empty. */
    struct ds_rbtree_node *root;
    size_t len;
    size_t key_size;
    size_t value_size;
    size_t value_offset;
    size_t node_bytes;
    ds_rbtree_compare_fn compare;
    void *ctx;
} ds_rbtree;

/* Init for key_size > 0, value_size >= 0, and a non-null compare callback. */
void ds_rbtree_init(
    ds_rbtree *tree, size_t key_size, size_t value_size, ds_rbtree_compare_fn compare, void *ctx
);

/* Frees all nodes and zeroes tree; idempotent. */
void ds_rbtree_free(ds_rbtree *tree);

/* Frees all nodes, retaining key_size, value_size, compare, and ctx. */
void ds_rbtree_clear(ds_rbtree *tree);

size_t ds_rbtree_len(const ds_rbtree *tree);

bool ds_rbtree_is_empty(const ds_rbtree *tree);

ds_status ds_rbtree_insert(ds_rbtree *tree, const void *key, const void *value, bool *inserted);

bool ds_rbtree_find(const ds_rbtree *tree, const void *key, void *out_value);

bool ds_rbtree_erase(ds_rbtree *tree, const void *key);

#endif /* DS_C_RBTREE_H */
