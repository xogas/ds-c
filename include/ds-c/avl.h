#ifndef DS_C_AVL_H
#define DS_C_AVL_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   root is the root of an AVL tree, or nullptr when len == 0.
 *   len is the number of nodes.
 *   Keys are unique. For every node, all keys in its left subtree are less
 *   than its key, and all keys in its right subtree are greater.
 *   Each node stores its subtree height: nullptr has height 0, a leaf has
 *   height 1.
 *   For every node, |height(left) - height(right)| <= 1.
 */
struct ds_avl_node {
    int32_t key;
    int32_t value;
    int32_t height;
    struct ds_avl_node *left;
    struct ds_avl_node *right;
};

struct ds_avl {
    struct ds_avl_node *root;
    size_t len;
};

void ds_avl_init(struct ds_avl *tree);

void ds_avl_free(struct ds_avl *tree);

void ds_avl_clear(struct ds_avl *tree);

enum ds_status ds_avl_set(struct ds_avl *tree, int32_t key, int32_t value);

bool ds_avl_get(const struct ds_avl *tree, int32_t key, int32_t *out);

bool ds_avl_remove(struct ds_avl *tree, int32_t key);

#endif /* DS_C_AVL_H */
