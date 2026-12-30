#ifndef DS_C_BST_H
#define DS_C_BST_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   root is the root of a binary search tree, or nullptr when len == 0.
 *   len is the number of nodes.
 *   Keys are unique. For every node, all keys in its left subtree are less
 *   than its key, and all keys in its right subtree are greater.
 */
struct ds_bst_node {
    int32_t key;
    int32_t value;
    struct ds_bst_node *left;
    struct ds_bst_node *right;
};

struct ds_bst {
    struct ds_bst_node *root;
    size_t len;
};

void ds_bst_init(struct ds_bst *tree);

void ds_bst_free(struct ds_bst *tree);

void ds_bst_clear(struct ds_bst *tree);

enum ds_status ds_bst_set(struct ds_bst *tree, int32_t key, int32_t value);

bool ds_bst_get(const struct ds_bst *tree, int32_t key, int32_t *out);

bool ds_bst_remove(struct ds_bst *tree, int32_t key);

#endif /* DS_C_BST_H */
