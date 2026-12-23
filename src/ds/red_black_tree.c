#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "ds/red_black_tree.h"
#include "internal.h"
#include "status.h"

struct ds_red_black_tree_node {
    struct ds_red_black_tree_node *left;
    struct ds_red_black_tree_node *right;
    struct ds_red_black_tree_node *parent;
    bool red;
    max_align_t alignment;
};

static_assert(
    sizeof(struct ds_red_black_tree_node) % alignof(max_align_t) == 0,
    "red-black tree node key must be max_align_t aligned"
);

static unsigned char *red_black_tree_node_key(struct ds_red_black_tree_node *node) {
    return (unsigned char *)node + sizeof(*node);
}

static const unsigned char *red_black_tree_node_ckey(const struct ds_red_black_tree_node *node) {
    return (const unsigned char *)node + sizeof(*node);
}

static void *red_black_tree_node_value(
    const ds_red_black_tree *tree, struct ds_red_black_tree_node *node
) {
    return (unsigned char *)node + tree->value_offset;
}

static const void *red_black_tree_node_cvalue(
    const ds_red_black_tree *tree, const struct ds_red_black_tree_node *node
) {
    return (const unsigned char *)node + tree->value_offset;
}

static bool red_black_tree_layout(
    size_t key_size, size_t value_size, size_t *value_offset, size_t *node_bytes
) {
    size_t rounded_key_size = 0;
    if (!ds_internal_align_up(key_size, alignof(max_align_t), &rounded_key_size)) {
        return false;
    }

    size_t value_start = 0;
    if (ckd_add(&value_start, sizeof(struct ds_red_black_tree_node), rounded_key_size)) {
        return false;
    }
    size_t total = 0;
    if (ckd_add(&total, value_start, value_size)) {
        return false;
    }

    *value_offset = value_start;
    *node_bytes = total;
    return true;
}

static ds_status red_black_tree_new_node(
    ds_red_black_tree *tree, const void *key, const void *value, struct ds_red_black_tree_node **out
) {
    if (tree->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_red_black_tree_node *node = malloc(tree->node_bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->left = nullptr;
    node->right = nullptr;
    node->parent = nullptr;
    node->red = true;
    memcpy(red_black_tree_node_key(node), key, tree->key_size);
    if (tree->value_size > 0) {
        memcpy(red_black_tree_node_value(tree, node), value, tree->value_size);
    }
    *out = node;
    return DS_OK;
}

static bool red_black_tree_is_red(const struct ds_red_black_tree_node *node) {
    return node != nullptr && node->red;
}

static void red_black_tree_rotate_left(
    ds_red_black_tree *tree, struct ds_red_black_tree_node *node
) {
    assert(tree != nullptr);
    assert(node != nullptr);
    assert(node->right != nullptr);

    struct ds_red_black_tree_node *right = node->right;
    node->right = right->left;
    if (right->left != nullptr) {
        right->left->parent = node;
    }
    right->parent = node->parent;
    if (node->parent == nullptr) {
        tree->root = right;
    } else if (node == node->parent->left) {
        node->parent->left = right;
    } else {
        node->parent->right = right;
    }
    right->left = node;
    node->parent = right;
}

static void red_black_tree_rotate_right(
    ds_red_black_tree *tree, struct ds_red_black_tree_node *node
) {
    assert(tree != nullptr);
    assert(node != nullptr);
    assert(node->left != nullptr);

    struct ds_red_black_tree_node *left = node->left;
    node->left = left->right;
    if (left->right != nullptr) {
        left->right->parent = node;
    }
    left->parent = node->parent;
    if (node->parent == nullptr) {
        tree->root = left;
    } else if (node == node->parent->right) {
        node->parent->right = left;
    } else {
        node->parent->left = left;
    }
    left->right = node;
    node->parent = left;
}

static void red_black_tree_insert_fixup(
    ds_red_black_tree *tree, struct ds_red_black_tree_node *node
) {
    while (node->parent != nullptr && node->parent->red) {
        struct ds_red_black_tree_node *parent = node->parent;
        struct ds_red_black_tree_node *grandparent = parent->parent;
        assert(grandparent != nullptr);

        if (parent == grandparent->left) {
            struct ds_red_black_tree_node *uncle = grandparent->right;
            if (red_black_tree_is_red(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                node = grandparent;
            } else {
                if (node == parent->right) {
                    node = parent;
                    red_black_tree_rotate_left(tree, node);
                    parent = node->parent;
                }
                parent->red = false;
                grandparent->red = true;
                red_black_tree_rotate_right(tree, grandparent);
            }
        } else {
            struct ds_red_black_tree_node *uncle = grandparent->left;
            if (red_black_tree_is_red(uncle)) {
                parent->red = false;
                uncle->red = false;
                grandparent->red = true;
                node = grandparent;
            } else {
                if (node == parent->left) {
                    node = parent;
                    red_black_tree_rotate_right(tree, node);
                    parent = node->parent;
                }
                parent->red = false;
                grandparent->red = true;
                red_black_tree_rotate_left(tree, grandparent);
            }
        }
    }
    if (tree->root != nullptr) {
        tree->root->red = false;
    }
}

static void red_black_tree_delete_fixup(
    ds_red_black_tree *tree,
    struct ds_red_black_tree_node *node,
    struct ds_red_black_tree_node *parent
) {
    while (node != tree->root && !red_black_tree_is_red(node)) {
        assert(parent != nullptr);

        if (node == parent->left) {
            struct ds_red_black_tree_node *sibling = parent->right;
            if (sibling == nullptr) {
                node = parent;
                parent = node->parent;
                continue;
            }
            if (sibling->red) {
                sibling->red = false;
                parent->red = true;
                red_black_tree_rotate_left(tree, parent);
                sibling = parent->right;
            }
            if (!red_black_tree_is_red(sibling->left) && !red_black_tree_is_red(sibling->right)) {
                sibling->red = true;
                node = parent;
                parent = node->parent;
            } else {
                if (!red_black_tree_is_red(sibling->right)) {
                    if (sibling->left != nullptr) {
                        sibling->left->red = false;
                    }
                    sibling->red = true;
                    red_black_tree_rotate_right(tree, sibling);
                    sibling = parent->right;
                }
                sibling->red = parent->red;
                parent->red = false;
                if (sibling->right != nullptr) {
                    sibling->right->red = false;
                }
                red_black_tree_rotate_left(tree, parent);
                node = tree->root;
            }
        } else {
            struct ds_red_black_tree_node *sibling = parent->left;
            if (sibling == nullptr) {
                node = parent;
                parent = node->parent;
                continue;
            }
            if (sibling->red) {
                sibling->red = false;
                parent->red = true;
                red_black_tree_rotate_right(tree, parent);
                sibling = parent->left;
            }
            if (!red_black_tree_is_red(sibling->left) && !red_black_tree_is_red(sibling->right)) {
                sibling->red = true;
                node = parent;
                parent = node->parent;
            } else {
                if (!red_black_tree_is_red(sibling->left)) {
                    if (sibling->right != nullptr) {
                        sibling->right->red = false;
                    }
                    sibling->red = true;
                    red_black_tree_rotate_left(tree, sibling);
                    sibling = parent->left;
                }
                sibling->red = parent->red;
                parent->red = false;
                if (sibling->left != nullptr) {
                    sibling->left->red = false;
                }
                red_black_tree_rotate_right(tree, parent);
                node = tree->root;
            }
        }
    }
    if (node != nullptr) {
        node->red = false;
    }
}

static struct ds_red_black_tree_node *red_black_tree_minimum(struct ds_red_black_tree_node *node) {
    assert(node != nullptr);
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

static struct ds_red_black_tree_node *red_black_tree_find_node(
    const ds_red_black_tree *tree, const void *key
) {
    struct ds_red_black_tree_node *node = tree->root;
    while (node != nullptr) {
        int order = tree->compare(key, red_black_tree_node_ckey(node), tree->ctx);
        if (order == 0) {
            return node;
        }
        node = order < 0 ? node->left : node->right;
    }
    return nullptr;
}

static void red_black_tree_free_all(ds_red_black_tree *tree) {
    struct ds_red_black_tree_node *node = tree->root;
    while (node != nullptr) {
        if (node->left != nullptr) {
            node = node->left;
            continue;
        }
        if (node->right != nullptr) {
            node = node->right;
            continue;
        }

        struct ds_red_black_tree_node *parent = node->parent;
        if (parent != nullptr) {
            if (parent->left == node) {
                parent->left = nullptr;
            } else {
                assert(parent->right == node);
                parent->right = nullptr;
            }
        }
        free(node);
        node = parent;
    }
    tree->root = nullptr;
}

void ds_red_black_tree_init(
    ds_red_black_tree *tree,
    size_t key_size,
    size_t value_size,
    ds_red_black_tree_compare_fn compare,
    void *ctx
) {
    assert(tree != nullptr);
    assert(key_size > 0);
    assert(compare != nullptr);

    size_t value_offset = 0;
    size_t node_bytes = 0;
    if (!red_black_tree_layout(key_size, value_size, &value_offset, &node_bytes)) {
        value_offset = 0;
        node_bytes = 0;
    }

    tree->root = nullptr;
    tree->len = 0;
    tree->key_size = key_size;
    tree->value_size = value_size;
    tree->value_offset = value_offset;
    tree->node_bytes = node_bytes;
    tree->compare = compare;
    tree->ctx = ctx;
}

void ds_red_black_tree_free(ds_red_black_tree *tree) {
    assert(tree != nullptr);
    ds_red_black_tree_clear(tree);
    *tree = (ds_red_black_tree){0};
}

void ds_red_black_tree_clear(ds_red_black_tree *tree) {
    assert(tree != nullptr);
    red_black_tree_free_all(tree);
    tree->len = 0;
}

size_t ds_red_black_tree_len(const ds_red_black_tree *tree) {
    assert(tree != nullptr);
    return tree->len;
}

bool ds_red_black_tree_is_empty(const ds_red_black_tree *tree) {
    assert(tree != nullptr);
    return tree->len == 0;
}

ds_status ds_red_black_tree_insert(
    ds_red_black_tree *tree, const void *key, const void *value, bool *inserted
) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || tree->value_size == 0);
    if (tree->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    struct ds_red_black_tree_node *current = tree->root;
    struct ds_red_black_tree_node *parent = nullptr;
    int order = 0;
    while (current != nullptr) {
        parent = current;
        order = tree->compare(key, red_black_tree_node_ckey(current), tree->ctx);
        if (order == 0) {
            if (tree->value_size > 0) {
                memcpy(red_black_tree_node_value(tree, current), value, tree->value_size);
            }
            if (inserted != nullptr) {
                *inserted = false;
            }
            return DS_OK;
        }
        current = order < 0 ? current->left : current->right;
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, tree->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_red_black_tree_node *node = nullptr;
    ds_status st = red_black_tree_new_node(tree, key, value, &node);
    if (st != DS_OK) {
        return st;
    }
    node->parent = parent;
    if (parent == nullptr) {
        tree->root = node;
    } else if (order < 0) {
        parent->left = node;
    } else {
        parent->right = node;
    }
    tree->len = new_len;
    red_black_tree_insert_fixup(tree, node);
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_red_black_tree_find(const ds_red_black_tree *tree, const void *key, void *out_value) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || tree->value_size == 0);

    struct ds_red_black_tree_node *node = red_black_tree_find_node(tree, key);
    if (node == nullptr) {
        return false;
    }
    if (tree->value_size > 0) {
        memcpy(out_value, red_black_tree_node_cvalue(tree, node), tree->value_size);
    }
    return true;
}

bool ds_red_black_tree_erase(ds_red_black_tree *tree, const void *key) {
    assert(tree != nullptr);
    assert(key != nullptr);

    struct ds_red_black_tree_node *node = red_black_tree_find_node(tree, key);
    if (node == nullptr) {
        return false;
    }

    if (node->left != nullptr && node->right != nullptr) {
        struct ds_red_black_tree_node *successor = red_black_tree_minimum(node->right);
        memcpy(red_black_tree_node_key(node), red_black_tree_node_ckey(successor), tree->key_size);
        if (tree->value_size > 0) {
            memcpy(
                red_black_tree_node_value(tree, node),
                red_black_tree_node_cvalue(tree, successor),
                tree->value_size
            );
        }
        node = successor;
    }

    struct ds_red_black_tree_node *child = node->left != nullptr ? node->left : node->right;
    struct ds_red_black_tree_node *child_parent = node->parent;
    if (child != nullptr) {
        child->parent = child_parent;
    }
    if (child_parent == nullptr) {
        tree->root = child;
    } else if (child_parent->left == node) {
        child_parent->left = child;
    } else {
        child_parent->right = child;
    }

    bool removed_red = node->red;
    if (!removed_red) {
        red_black_tree_delete_fixup(tree, child, child_parent);
    }
    free(node);
    tree->len--;
    if (tree->root != nullptr) {
        tree->root->red = false;
    }
    return true;
}
