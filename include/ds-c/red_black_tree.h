#ifndef DS_C_RED_BLACK_TREE_H
#define DS_C_RED_BLACK_TREE_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

enum ds_red_black_tree_color {
    DS_RED_BLACK_TREE_RED,
    DS_RED_BLACK_TREE_BLACK,
};

/*
 * Invariants:
 *   root is the root of a red-black tree, or nullptr when len == 0.
 *   len is the number of nodes.
 *   Keys are unique. For every node, all keys in its left subtree are less
 *   than its key, and all keys in its right subtree are greater.
 *   Every node is red or black; root is black. Every nullptr child is black.
 *   A red node has only black children.
 *   Every path from a node to a descendant nullptr leaf has the same number
 *   of black nodes.
 *   parent pointers mirror left/right links; root->parent is nullptr.
 */
struct ds_red_black_tree_node {
    int32_t key;
    int32_t value;
    enum ds_red_black_tree_color color;
    struct ds_red_black_tree_node *left;
    struct ds_red_black_tree_node *right;
    struct ds_red_black_tree_node *parent;
};

struct ds_red_black_tree {
    struct ds_red_black_tree_node *root;
    size_t len;
};

void ds_red_black_tree_init(struct ds_red_black_tree *tree);

void ds_red_black_tree_free(struct ds_red_black_tree *tree);

void ds_red_black_tree_clear(struct ds_red_black_tree *tree);

enum ds_status ds_red_black_tree_set(struct ds_red_black_tree *tree, int32_t key, int32_t value);

bool ds_red_black_tree_get(const struct ds_red_black_tree *tree, int32_t key, int32_t *out);

bool ds_red_black_tree_remove(struct ds_red_black_tree *tree, int32_t key);

#endif /* DS_C_RED_BLACK_TREE_H */
