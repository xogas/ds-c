#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "datastruct/status.h"
#include "datastruct/trie.h"

enum {
    TRIE_ALPHABET = 256,
};

struct ds_trie_node {
    struct ds_trie_node *child[TRIE_ALPHABET];
    struct ds_trie_node *parent;
    unsigned char *value;
    size_t child_count;
    unsigned char byte;
    bool has_value;
};

static struct ds_trie_node *trie_new_node(struct ds_trie_node *parent, unsigned char byte) {
    struct ds_trie_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    for (size_t i = 0; i < TRIE_ALPHABET; i++) {
        node->child[i] = nullptr;
    }
    node->parent = parent;
    node->value = nullptr;
    node->child_count = 0;
    node->byte = byte;
    node->has_value = false;
    return node;
}

static void trie_free_node(struct ds_trie_node *node) {
    free(node->value);
    free(node);
}

static void trie_rollback(struct ds_trie_node *node, struct ds_trie_node *stop) {
    while (node != stop) {
        struct ds_trie_node *parent = node->parent;
        if (parent != nullptr) {
            assert(parent->child[node->byte] == node);
            assert(parent->child_count > 0);
            parent->child[node->byte] = nullptr;
            parent->child_count--;
        }
        trie_free_node(node);
        node = parent;
    }
}

static void trie_free_all(ds_trie *trie) {
    struct ds_trie_node *node = trie->root;
    while (node != nullptr) {
        if (node->child_count > 0) {
            struct ds_trie_node *child = nullptr;
            for (size_t i = 0; i < TRIE_ALPHABET; i++) {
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
            assert(parent->child_count > 0);
            parent->child[node->byte] = nullptr;
            parent->child_count--;
        }
        trie_free_node(node);
        node = parent;
    }
    trie->root = nullptr;
}

static struct ds_trie_node *trie_lookup_node(
    const ds_trie *trie, const unsigned char *bytes, size_t key_len
) {
    if (trie->root == nullptr) {
        return nullptr;
    }
    struct ds_trie_node *node = trie->root;
    for (size_t i = 0; i < key_len; i++) {
        node = node->child[bytes[i]];
        if (node == nullptr) {
            return nullptr;
        }
    }
    return node;
}

static ds_status trie_alloc_value(const ds_trie *trie, const void *value, unsigned char **out) {
    *out = nullptr;
    if (trie->value_size == 0) {
        return DS_OK;
    }
    unsigned char *buffer = malloc(trie->value_size);
    if (buffer == nullptr) {
        return DS_ERR_NOMEM;
    }
    memcpy(buffer, value, trie->value_size);
    *out = buffer;
    return DS_OK;
}

void ds_trie_init(ds_trie *trie, size_t value_size) {
    assert(trie != nullptr);
    trie->root = nullptr;
    trie->len = 0;
    trie->value_size = value_size;
}

void ds_trie_free(ds_trie *trie) {
    assert(trie != nullptr);
    ds_trie_clear(trie);
    *trie = (ds_trie){0};
}

void ds_trie_clear(ds_trie *trie) {
    assert(trie != nullptr);
    trie_free_all(trie);
    trie->len = 0;
}

size_t ds_trie_len(const ds_trie *trie) {
    assert(trie != nullptr);
    return trie->len;
}

bool ds_trie_is_empty(const ds_trie *trie) {
    assert(trie != nullptr);
    return trie->len == 0;
}

ds_status ds_trie_insert(
    ds_trie *trie, const void *key, size_t key_len, const void *value, bool *inserted
) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);
    assert(value != nullptr || trie->value_size == 0);

    const unsigned char *bytes = key;
    struct ds_trie_node *node = trie->root;
    size_t i = 0;
    if (node != nullptr) {
        while (i < key_len) {
            struct ds_trie_node *child = node->child[bytes[i]];
            if (child == nullptr) {
                break;
            }
            node = child;
            i++;
        }
        if (i == key_len) {
            if (node->has_value) {
                if (trie->value_size > 0) {
                    memcpy(node->value, value, trie->value_size);
                }
                if (inserted != nullptr) {
                    *inserted = false;
                }
                return DS_OK;
            }

            size_t new_len = 0;
            if (ckd_add(&new_len, trie->len, 1)) {
                return DS_ERR_OVERFLOW;
            }
            unsigned char *new_value = nullptr;
            ds_status st = trie_alloc_value(trie, value, &new_value);
            if (st != DS_OK) {
                return st;
            }
            node->value = new_value;
            node->has_value = true;
            trie->len = new_len;
            if (inserted != nullptr) {
                *inserted = true;
            }
            return DS_OK;
        }
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, trie->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    unsigned char *new_value = nullptr;
    ds_status st = trie_alloc_value(trie, value, &new_value);
    if (st != DS_OK) {
        return st;
    }

    struct ds_trie_node *start_parent = nullptr;
    if (trie->root == nullptr) {
        struct ds_trie_node *root = trie_new_node(nullptr, 0);
        if (root == nullptr) {
            free(new_value);
            return DS_ERR_NOMEM;
        }
        trie->root = root;
        node = root;
    } else {
        start_parent = node;
    }

    struct ds_trie_node *current = node;
    for (size_t j = i; j < key_len; j++) {
        struct ds_trie_node *child = trie_new_node(current, bytes[j]);
        if (child == nullptr) {
            trie_rollback(current, start_parent);
            if (start_parent == nullptr) {
                trie->root = nullptr;
            }
            free(new_value);
            return DS_ERR_NOMEM;
        }
        current->child[bytes[j]] = child;
        current->child_count++;
        current = child;
    }

    current->value = new_value;
    current->has_value = true;
    trie->len = new_len;
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_trie_find(const ds_trie *trie, const void *key, size_t key_len, void *out_value) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);
    assert(out_value != nullptr || trie->value_size == 0);

    const unsigned char *bytes = key;
    struct ds_trie_node *node = trie_lookup_node(trie, bytes, key_len);
    if (node == nullptr || !node->has_value) {
        return false;
    }
    if (trie->value_size > 0) {
        memcpy(out_value, node->value, trie->value_size);
    }
    return true;
}

bool ds_trie_erase(ds_trie *trie, const void *key, size_t key_len) {
    assert(trie != nullptr);
    assert(key != nullptr || key_len == 0);

    const unsigned char *bytes = key;
    struct ds_trie_node *node = trie_lookup_node(trie, bytes, key_len);
    if (node == nullptr || !node->has_value) {
        return false;
    }

    free(node->value);
    node->value = nullptr;
    node->has_value = false;
    trie->len--;

    while (node != nullptr && !node->has_value && node->child_count == 0) {
        struct ds_trie_node *parent = node->parent;
        if (parent != nullptr) {
            assert(parent->child[node->byte] == node);
            assert(parent->child_count > 0);
            parent->child[node->byte] = nullptr;
            parent->child_count--;
        }
        trie_free_node(node);
        node = parent;
    }
    if (node == nullptr) {
        trie->root = nullptr;
    }
    return true;
}

bool ds_trie_has_prefix(const ds_trie *trie, const void *prefix, size_t prefix_len) {
    assert(trie != nullptr);
    assert(prefix != nullptr || prefix_len == 0);
    const unsigned char *bytes = prefix;
    return trie_lookup_node(trie, bytes, prefix_len) != nullptr;
}
