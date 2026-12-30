#ifndef DS_C_TRIE_H
#define DS_C_TRIE_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   root is the root node, or nullptr when len == 0; len is the number of
 *   stored keys.
 *   Each non-root node is the child[byte] of its parent; child_count is the
 *   number of non-null children.
 *   Keys are unique; has_value is true exactly at nodes representing stored
 *   keys, and such a node holds their { key, value } mapping.
 *   Nodes with has_value false are prefixes of stored keys; every node has at
 *   least one stored key in its subtree.
 *   The empty key, when stored, lives at root.
 */
struct ds_trie_node {
    struct ds_trie_node *child[UCHAR_MAX + 1];
    struct ds_trie_node *parent;
    int32_t value;
    unsigned char byte;
    size_t child_count;
    bool has_value;
};

struct ds_trie {
    struct ds_trie_node *root;
    size_t len;
};

void ds_trie_init(struct ds_trie *trie);

void ds_trie_free(struct ds_trie *trie);

void ds_trie_clear(struct ds_trie *trie);

enum ds_status ds_trie_set(struct ds_trie *trie, const char *key, size_t key_len, int32_t value);

bool ds_trie_get(const struct ds_trie *trie, const char *key, size_t key_len, int32_t *out);

bool ds_trie_remove(struct ds_trie *trie, const char *key, size_t key_len);

bool ds_trie_has_prefix(const struct ds_trie *trie, const char *prefix, size_t prefix_len);

#endif /* DS_C_TRIE_H */
