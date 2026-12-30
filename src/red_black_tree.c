#include "ds-c/red_black_tree.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static enum ds_red_black_tree_color red_black_tree_color(const struct ds_red_black_tree_node *node) {
    return node == nullptr ? DS_RED_BLACK_TREE_BLACK : node->color;
}

static struct ds_red_black_tree_node *red_black_tree_node_new(int32_t key, int32_t value) {
    struct ds_red_black_tree_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->key = key;
    node->value = value;
    node->color = DS_RED_BLACK_TREE_RED;
    node->left = nullptr;
    node->right = nullptr;
    node->parent = nullptr;
    return node;
}

static void red_black_tree_rotate_left(struct ds_red_black_tree *tree, struct ds_red_black_tree_node *node) {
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

static void red_black_tree_rotate_right(struct ds_red_black_tree *tree, struct ds_red_black_tree_node *node) {
    struct ds_red_black_tree_node *left = node->left;
    node->left = left->right;
    if (left->right != nullptr) {
        left->right->parent = node;
    }
    left->parent = node->parent;
    if (node->parent == nullptr) {
        tree->root = left;
    } else if (node == node->parent->left) {
        node->parent->left = left;
    } else {
        node->parent->right = left;
    }
    left->right = node;
    node->parent = left;
}

static void red_black_tree_insert_fixup(struct ds_red_black_tree *tree, struct ds_red_black_tree_node *node) {
    while (node->parent != nullptr && node->parent->color == DS_RED_BLACK_TREE_RED) {
        struct ds_red_black_tree_node *parent = node->parent;
        struct ds_red_black_tree_node *grandparent = parent->parent;
        if (parent == grandparent->left) {
            struct ds_red_black_tree_node *uncle = grandparent->right;
            if (red_black_tree_color(uncle) == DS_RED_BLACK_TREE_RED) {
                parent->color = DS_RED_BLACK_TREE_BLACK;
                uncle->color = DS_RED_BLACK_TREE_BLACK;
                grandparent->color = DS_RED_BLACK_TREE_RED;
                node = grandparent;
            } else {
                if (node == parent->right) {
                    node = parent;
                    red_black_tree_rotate_left(tree, node);
                    parent = node->parent;
                }
                parent->color = DS_RED_BLACK_TREE_BLACK;
                grandparent->color = DS_RED_BLACK_TREE_RED;
                red_black_tree_rotate_right(tree, grandparent);
            }
        } else {
            struct ds_red_black_tree_node *uncle = grandparent->left;
            if (red_black_tree_color(uncle) == DS_RED_BLACK_TREE_RED) {
                parent->color = DS_RED_BLACK_TREE_BLACK;
                uncle->color = DS_RED_BLACK_TREE_BLACK;
                grandparent->color = DS_RED_BLACK_TREE_RED;
                node = grandparent;
            } else {
                if (node == parent->left) {
                    node = parent;
                    red_black_tree_rotate_right(tree, node);
                    parent = node->parent;
                }
                parent->color = DS_RED_BLACK_TREE_BLACK;
                grandparent->color = DS_RED_BLACK_TREE_RED;
                red_black_tree_rotate_left(tree, grandparent);
            }
        }
    }
    tree->root->color = DS_RED_BLACK_TREE_BLACK;
}

static void red_black_tree_delete_fixup(struct ds_red_black_tree *tree, struct ds_red_black_tree_node *x) {
    while (x != tree->root && x->color == DS_RED_BLACK_TREE_BLACK) {
        struct ds_red_black_tree_node *parent = x->parent;
        if (x == parent->left) {
            struct ds_red_black_tree_node *sibling = parent->right;
            if (red_black_tree_color(sibling) == DS_RED_BLACK_TREE_RED) {
                sibling->color = DS_RED_BLACK_TREE_BLACK;
                parent->color = DS_RED_BLACK_TREE_RED;
                red_black_tree_rotate_left(tree, parent);
                sibling = parent->right;
            }
            if (red_black_tree_color(sibling == nullptr ? nullptr : sibling->left) == DS_RED_BLACK_TREE_BLACK &&
                red_black_tree_color(sibling == nullptr ? nullptr : sibling->right) == DS_RED_BLACK_TREE_BLACK) {
                if (sibling != nullptr) {
                    sibling->color = DS_RED_BLACK_TREE_RED;
                }
                x = parent;
            } else {
                if (red_black_tree_color(sibling->right) == DS_RED_BLACK_TREE_BLACK) {
                    if (sibling->left != nullptr) {
                        sibling->left->color = DS_RED_BLACK_TREE_BLACK;
                    }
                    sibling->color = DS_RED_BLACK_TREE_RED;
                    red_black_tree_rotate_right(tree, sibling);
                    sibling = parent->right;
                }
                sibling->color = parent->color;
                parent->color = DS_RED_BLACK_TREE_BLACK;
                if (sibling->right != nullptr) {
                    sibling->right->color = DS_RED_BLACK_TREE_BLACK;
                }
                red_black_tree_rotate_left(tree, parent);
                x = tree->root;
            }
        } else {
            struct ds_red_black_tree_node *sibling = parent->left;
            if (red_black_tree_color(sibling) == DS_RED_BLACK_TREE_RED) {
                sibling->color = DS_RED_BLACK_TREE_BLACK;
                parent->color = DS_RED_BLACK_TREE_RED;
                red_black_tree_rotate_right(tree, parent);
                sibling = parent->left;
            }
            if (red_black_tree_color(sibling == nullptr ? nullptr : sibling->left) == DS_RED_BLACK_TREE_BLACK &&
                red_black_tree_color(sibling == nullptr ? nullptr : sibling->right) == DS_RED_BLACK_TREE_BLACK) {
                if (sibling != nullptr) {
                    sibling->color = DS_RED_BLACK_TREE_RED;
                }
                x = parent;
            } else {
                if (red_black_tree_color(sibling->left) == DS_RED_BLACK_TREE_BLACK) {
                    if (sibling->right != nullptr) {
                        sibling->right->color = DS_RED_BLACK_TREE_BLACK;
                    }
                    sibling->color = DS_RED_BLACK_TREE_RED;
                    red_black_tree_rotate_left(tree, sibling);
                    sibling = parent->left;
                }
                sibling->color = parent->color;
                parent->color = DS_RED_BLACK_TREE_BLACK;
                if (sibling->left != nullptr) {
                    sibling->left->color = DS_RED_BLACK_TREE_BLACK;
                }
                red_black_tree_rotate_right(tree, parent);
                x = tree->root;
            }
        }
    }
    x->color = DS_RED_BLACK_TREE_BLACK;
}

static void red_black_tree_delete_node(struct ds_red_black_tree *tree, struct ds_red_black_tree_node *node) {
    struct ds_red_black_tree_node *child = node->left != nullptr ? node->left : node->right;
    struct ds_red_black_tree_node *parent = node->parent;
    bool was_left = parent != nullptr && node == parent->left;
    bool fixup_needed = node->color == DS_RED_BLACK_TREE_BLACK;
    if (child != nullptr) {
        child->parent = parent;
    }
    if (parent == nullptr) {
        tree->root = child;
    } else if (was_left) {
        parent->left = child;
    } else {
        parent->right = child;
    }

    if (fixup_needed) {
        if (child != nullptr) {
            red_black_tree_delete_fixup(tree, child);
        } else {
            /* A black leaf has no child; use a temporary black dummy leaf for fixup. */
            struct ds_red_black_tree_node dummy = {
                .key = 0,
                .value = 0,
                .color = DS_RED_BLACK_TREE_BLACK,
                .left = nullptr,
                .right = nullptr,
                .parent = parent,
            };
            if (parent == nullptr) {
                tree->root = &dummy;
            } else if (was_left) {
                parent->left = &dummy;
            } else {
                parent->right = &dummy;
            }
            red_black_tree_delete_fixup(tree, &dummy);
            if (dummy.parent == nullptr) {
                tree->root = nullptr;
            } else if (dummy.parent->left == &dummy) {
                dummy.parent->left = nullptr;
            } else if (dummy.parent->right == &dummy) {
                dummy.parent->right = nullptr;
            }
        }
    }
    free(node);
}

static void red_black_tree_free_nodes(struct ds_red_black_tree_node *node) {
    if (node == nullptr) {
        return;
    }
    red_black_tree_free_nodes(node->left);
    red_black_tree_free_nodes(node->right);
    free(node);
}

void ds_red_black_tree_init(struct ds_red_black_tree *tree) {
    assert(tree != nullptr);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_red_black_tree_clear(struct ds_red_black_tree *tree) {
    assert(tree != nullptr);
    red_black_tree_free_nodes(tree->root);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_red_black_tree_free(struct ds_red_black_tree *tree) {
    assert(tree != nullptr);
    ds_red_black_tree_clear(tree);
}

enum ds_status ds_red_black_tree_set(struct ds_red_black_tree *tree, int32_t key, int32_t value) {
    assert(tree != nullptr);
    struct ds_red_black_tree_node *parent = nullptr;
    struct ds_red_black_tree_node **link = &tree->root;
    while (*link != nullptr) {
        struct ds_red_black_tree_node *node = *link;
        if (key == node->key) {
            node->value = value;
            return DS_OK;
        }
        parent = node;
        link = key < node->key ? &node->left : &node->right;
    }

    struct ds_red_black_tree_node *new_node = red_black_tree_node_new(key, value);
    if (new_node == nullptr) {
        return DS_ERR_NOMEM;
    }
    new_node->parent = parent;
    *link = new_node;
    tree->len++;
    red_black_tree_insert_fixup(tree, new_node);
    return DS_OK;
}

bool ds_red_black_tree_get(const struct ds_red_black_tree *tree, int32_t key, int32_t *out) {
    assert(tree != nullptr);
    assert(out != nullptr);
    const struct ds_red_black_tree_node *node = tree->root;
    while (node != nullptr) {
        if (key == node->key) {
            *out = node->value;
            return true;
        }
        node = key < node->key ? node->left : node->right;
    }
    return false;
}

bool ds_red_black_tree_remove(struct ds_red_black_tree *tree, int32_t key) {
    assert(tree != nullptr);
    struct ds_red_black_tree_node *target = tree->root;
    while (target != nullptr) {
        if (key == target->key) {
            break;
        }
        target = key < target->key ? target->left : target->right;
    }
    if (target == nullptr) {
        return false;
    }

    struct ds_red_black_tree_node *node = target;
    if (target->left != nullptr && target->right != nullptr) {
        node = target->right;
        while (node->left != nullptr) {
            node = node->left;
        }
        target->key = node->key;
        target->value = node->value;
    }
    red_black_tree_delete_node(tree, node);
    tree->len--;
    return true;
}
