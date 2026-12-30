#include "ds-c/avl.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static struct ds_avl_node *avl_node_new(int32_t key, int32_t value) {
    struct ds_avl_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->key = key;
    node->value = value;
    node->height = 1;
    node->left = nullptr;
    node->right = nullptr;
    return node;
}

static int32_t avl_height(const struct ds_avl_node *node) {
    return node == nullptr ? 0 : node->height;
}

static void avl_update_height(struct ds_avl_node *node) {
    int32_t left = avl_height(node->left);
    int32_t right = avl_height(node->right);
    node->height = (left > right ? left : right) + 1;
}

static int32_t avl_balance_factor(const struct ds_avl_node *node) {
    return avl_height(node->left) - avl_height(node->right);
}

static struct ds_avl_node *avl_rotate_left(struct ds_avl_node *node) {
    struct ds_avl_node *new_root = node->right;
    node->right = new_root->left;
    new_root->left = node;
    avl_update_height(node);
    avl_update_height(new_root);
    return new_root;
}

static struct ds_avl_node *avl_rotate_right(struct ds_avl_node *node) {
    struct ds_avl_node *new_root = node->left;
    node->left = new_root->right;
    new_root->right = node;
    avl_update_height(node);
    avl_update_height(new_root);
    return new_root;
}

static struct ds_avl_node *avl_rebalance(struct ds_avl_node *node) {
    avl_update_height(node);
    int32_t balance = avl_balance_factor(node);
    if (balance > 1) {
        if (avl_balance_factor(node->left) < 0) {
            node->left = avl_rotate_left(node->left);
        }
        return avl_rotate_right(node);
    }
    if (balance < -1) {
        if (avl_balance_factor(node->right) > 0) {
            node->right = avl_rotate_right(node->right);
        }
        return avl_rotate_left(node);
    }
    return node;
}

static enum ds_status avl_insert_node(struct ds_avl_node **node_link, int32_t key, int32_t value, bool *inserted) {
    struct ds_avl_node *node = *node_link;
    if (node == nullptr) {
        struct ds_avl_node *new_node = avl_node_new(key, value);
        if (new_node == nullptr) {
            return DS_ERR_NOMEM;
        }
        *node_link = new_node;
        *inserted = true;
        return DS_OK;
    }
    if (key == node->key) {
        node->value = value;
        return DS_OK;
    }

    enum ds_status st = DS_OK;
    if (key < node->key) {
        st = avl_insert_node(&node->left, key, value, inserted);
    } else {
        st = avl_insert_node(&node->right, key, value, inserted);
    }
    if (st != DS_OK) {
        return st;
    }
    if (*inserted) {
        *node_link = avl_rebalance(node);
    }
    return DS_OK;
}

static struct ds_avl_node *avl_min_node(struct ds_avl_node *node) {
    while (node->left != nullptr) {
        node = node->left;
    }
    return node;
}

static struct ds_avl_node *avl_remove_node(struct ds_avl_node *node, int32_t key, bool *removed) {
    if (node == nullptr) {
        return nullptr;
    }
    if (key < node->key) {
        node->left = avl_remove_node(node->left, key, removed);
    } else if (key > node->key) {
        node->right = avl_remove_node(node->right, key, removed);
    } else {
        if (node->left == nullptr || node->right == nullptr) {
            struct ds_avl_node *child = node->left != nullptr ? node->left : node->right;
            free(node);
            *removed = true;
            return child;
        }
        struct ds_avl_node *successor = avl_min_node(node->right);
        node->key = successor->key;
        node->value = successor->value;
        bool successor_removed = false;
        node->right = avl_remove_node(node->right, successor->key, &successor_removed);
        *removed = true;
    }
    if (!*removed) {
        return node;
    }
    return avl_rebalance(node);
}

static void avl_free_nodes(struct ds_avl_node *node) {
    if (node == nullptr) {
        return;
    }
    avl_free_nodes(node->left);
    avl_free_nodes(node->right);
    free(node);
}

void ds_avl_init(struct ds_avl *tree) {
    assert(tree != nullptr);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_avl_clear(struct ds_avl *tree) {
    assert(tree != nullptr);
    avl_free_nodes(tree->root);
    tree->root = nullptr;
    tree->len = 0;
}

void ds_avl_free(struct ds_avl *tree) {
    assert(tree != nullptr);
    ds_avl_clear(tree);
}

enum ds_status ds_avl_set(struct ds_avl *tree, int32_t key, int32_t value) {
    assert(tree != nullptr);
    bool inserted = false;
    enum ds_status st = avl_insert_node(&tree->root, key, value, &inserted);
    if (st != DS_OK) {
        return st;
    }
    if (inserted) {
        tree->len++;
    }
    return DS_OK;
}

bool ds_avl_get(const struct ds_avl *tree, int32_t key, int32_t *out) {
    assert(tree != nullptr);
    assert(out != nullptr);
    const struct ds_avl_node *node = tree->root;
    while (node != nullptr) {
        if (key == node->key) {
            *out = node->value;
            return true;
        }
        node = key < node->key ? node->left : node->right;
    }
    return false;
}

bool ds_avl_remove(struct ds_avl *tree, int32_t key) {
    assert(tree != nullptr);
    bool removed = false;
    tree->root = avl_remove_node(tree->root, key, &removed);
    if (removed) {
        tree->len--;
    }
    return removed;
}
