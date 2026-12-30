#include "ds-c/bst.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static struct ds_bst_node *bst_node_new(int32_t key, int32_t value) {
    struct ds_bst_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->key = key;
    node->value = value;
    node->left = nullptr;
    node->right = nullptr;
    return node;
}

static void bst_free_nodes(struct ds_bst_node *node) {
    if (node == nullptr) {
        return;
    }
    bst_free_nodes(node->left);
    bst_free_nodes(node->right);
    free(node);
}

void ds_bst_init(struct ds_bst *tree) {
    assert(tree != nullptr);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_bst_clear(struct ds_bst *tree) {
    assert(tree != nullptr);
    bst_free_nodes(tree->root);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_bst_free(struct ds_bst *tree) {
    assert(tree != nullptr);
    ds_bst_clear(tree);
}

enum ds_status ds_bst_set(struct ds_bst *tree, int32_t key, int32_t value) {
    assert(tree != nullptr);
    struct ds_bst_node **link = &tree->root;
    while (*link != nullptr) {
        struct ds_bst_node *node = *link;
        if (key == node->key) {
            node->value = value;
            return DS_OK;
        }
        link = key < node->key ? &node->left : &node->right;
    }

    struct ds_bst_node *new_node = bst_node_new(key, value);
    if (new_node == nullptr) {
        return DS_ERR_NOMEM;
    }
    *link = new_node;
    tree->len++;
    return DS_OK;
}

bool ds_bst_get(const struct ds_bst *tree, int32_t key, int32_t *out) {
    assert(tree != nullptr);
    assert(out != nullptr);
    const struct ds_bst_node *node = tree->root;
    while (node != nullptr) {
        if (key == node->key) {
            *out = node->value;
            return true;
        }
        node = key < node->key ? node->left : node->right;
    }
    return false;
}

bool ds_bst_remove(struct ds_bst *tree, int32_t key) {
    assert(tree != nullptr);
    struct ds_bst_node **link = &tree->root;
    while (*link != nullptr) {
        struct ds_bst_node *node = *link;
        if (key < node->key) {
            link = &node->left;
        } else if (key > node->key) {
            link = &node->right;
        } else {
            break;
        }
    }
    if (*link == nullptr) {
        return false;
    }

    struct ds_bst_node *node = *link;
    if (node->left == nullptr) {
        *link = node->right;
        free(node);
    } else if (node->right == nullptr) {
        *link = node->left;
        free(node);
    } else {
        struct ds_bst_node **successor_link = &node->right;
        while ((*successor_link)->left != nullptr) {
            successor_link = &(*successor_link)->left;
        }
        struct ds_bst_node *successor = *successor_link;
        node->key = successor->key;
        node->value = successor->value;
        *successor_link = successor->right;
        free(successor);
    }
    tree->len--;
    return true;
}
