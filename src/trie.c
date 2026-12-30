#include "ds-c/trie.h"

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static struct ds_trie_node *trie_node_new(struct ds_trie_node *parent, unsigned char byte) {
    struct ds_trie_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    for (size_t i = 0; i <= UCHAR_MAX; i++) {
        node->child[i] = nullptr;
    }
    node->parent = parent;
    node->value = 0;
    node->byte = byte;
    node->child_count = 0;
    node->has_value = false;
    return node;
}

static void trie_rollback(struct ds_trie_node *node, struct ds_trie_node *stop) {
    while (node != stop) {
        struct ds_trie_node *parent = node->parent;
        if (parent != nullptr) {
            assert(parent->child[node->byte] == node);
            parent->child[node->byte] = nullptr;
            parent->child_count--;
        }
        free(node);
        node = parent;
    }
}

static void trie_free_all(struct ds_trie *trie) {
    struct ds_trie_node *node = trie->root;
    while (node != nullptr) {
        if (node->child_count > 0) {
            struct ds_trie_node *child = nullptr;
            for (size_t i = 0; i <= UCHAR_MAX; i++) {
                if (node->child[i] != nullptr) {
                    child = node->child[i];
                    break;
                }
            }
            assert(child != nullptr);
            node = child;
            continue;
        }
        struct ds_trie_node *parent = node->parent;
        if (parent != nullptr) {
            assert(parent->child[node->byte] == node);
            parent->child[node->byte] = nullptr;
            parent->child_count--;
        }
        free(node);
        node = parent;
    }
    trie->root = nullptr;
}

void ds_trie_init(struct ds_trie *trie) {
    assert(trie != nullptr);
    trie->root = nullptr;
    trie->len = 0;
}

void ds_trie_clear(struct ds_trie *trie) {
    assert(trie != nullptr);
    trie_free_all(trie);
    trie->len = 0;
}

void ds_trie_free(struct ds_trie *trie) {
    assert(trie != nullptr);
    ds_trie_clear(trie);
}

enum ds_status ds_trie_set(struct ds_trie *trie, const char *key, size_t key_len, int32_t value) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);

    struct ds_trie_node *root = trie->root;
    bool root_created = false;
    if (root == nullptr) {
        root = trie_node_new(nullptr, 0);
        if (root == nullptr) {
            return DS_ERR_NOMEM;
        }
        root_created = true;
    }

    struct ds_trie_node *node = root;
    struct ds_trie_node *stop = nullptr;
    bool created_any = root_created;
    for (size_t i = 0; i < key_len; i++) {
        unsigned char byte = (unsigned char)key[i];
        struct ds_trie_node *child = node->child[byte];
        if (child == nullptr) {
            child = trie_node_new(node, byte);
            if (child == nullptr) {
                if (created_any) {
                    trie_rollback(node, stop);
                }
                return DS_ERR_NOMEM;
            }
            if (!created_any) {
                created_any = true;
                stop = node;
            }
            node->child[byte] = child;
            node->child_count++;
        }
        node = child;
    }

    if (root_created) {
        trie->root = root;
    }
    if (!node->has_value) {
        node->has_value = true;
        trie->len++;
    }
    node->value = value;
    return DS_OK;
}

bool ds_trie_get(const struct ds_trie *trie, const char *key, size_t key_len, int32_t *out) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);
    assert(out != nullptr);
    if (trie->root == nullptr) {
        return false;
    }

    const struct ds_trie_node *node = trie->root;
    for (size_t i = 0; i < key_len; i++) {
        node = node->child[(unsigned char)key[i]];
        if (node == nullptr) {
            return false;
        }
    }
    if (!node->has_value) {
        return false;
    }
    *out = node->value;
    return true;
}

bool ds_trie_remove(struct ds_trie *trie, const char *key, size_t key_len) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);
    if (trie->root == nullptr) {
        return false;
    }

    struct ds_trie_node *node = trie->root;
    for (size_t i = 0; i < key_len; i++) {
        node = node->child[(unsigned char)key[i]];
        if (node == nullptr) {
            return false;
        }
    }
    if (!node->has_value) {
        return false;
    }

    node->has_value = false;
    trie->len--;
    while (node != trie->root && !node->has_value && node->child_count == 0) {
        struct ds_trie_node *parent = node->parent;
        parent->child[node->byte] = nullptr;
        parent->child_count--;
        free(node);
        node = parent;
    }
    if (!trie->root->has_value && trie->root->child_count == 0) {
        free(trie->root);
        trie->root = nullptr;
    }
    return true;
}

bool ds_trie_has_prefix(const struct ds_trie *trie, const char *prefix, size_t prefix_len) {
    assert(trie != nullptr);
    assert(prefix != nullptr || prefix_len == 0);
    if (trie->root == nullptr) {
        return false;
    }

    const struct ds_trie_node *node = trie->root;
    for (size_t i = 0; i < prefix_len; i++) {
        node = node->child[(unsigned char)prefix[i]];
        if (node == nullptr) {
            return false;
        }
    }
    return true;
}
