#ifndef DS_C_TRIE_H
#define DS_C_TRIE_H

#include <stddef.h>

#include "datastruct/status.h"

struct ds_trie_node;

/*
 * Uncompressed byte trie mapping byte strings to fixed-size values.
 *
 * Caller owns *trie; the trie owns all nodes and value buffers. Keys are raw
 * bytes with an explicit length; embedded NUL bytes are allowed. The key
 * pointer may be null only when key_len is 0. Values are copied as bytes and
 * resources referenced by those bytes remain caller-owned. value_size may be
 * 0, in which case value and out_value pointers may be null. Value bytes have
 * caller alignment no stricter than alignof(max_align_t).
 *
 * Each node has 256 child slots. An empty key is stored at the root. A node
 * holds at most one value; nodes with no value are prefixes of other keys.
 *
 * insert adds or replaces a key; inserted may be null. A replacement does not
 * allocate. find copies the value and returns true, or returns false without
 * changing out_value when absent. erase removes a key and frees nodes that no
 * longer lead to a value. has_prefix returns true when at least one stored
 * key starts with prefix. No borrowed pointers or iterators are exposed.
 *
 * insert allocates one node per missing key byte and may allocate one value
 * buffer; failures roll back the new nodes and leave trie and inserted
 * unchanged. insert returns DS_ERR_OVERFLOW when the key count would overflow
 * and DS_ERR_NOMEM when allocation fails. Storage uses malloc and free
 * directly. clear frees all nodes and keeps value_size; free is idempotent.
 *
 * Complexity: insert, find, erase, and has_prefix are O(key_len), with insert
 * also doing O(key_len) allocation in the worst case; clear and free are
 * O(nodes). The trie is not thread-safe.
 */
typedef struct ds_trie {
    /* Owned root node; nullptr when empty. */
    struct ds_trie_node *root;
    size_t len;
    size_t value_size;
} ds_trie;

/* value_size may be 0; init does not allocate. */
void ds_trie_init(ds_trie *trie, size_t value_size);

/* Frees all nodes and zeroes trie; idempotent. */
void ds_trie_free(ds_trie *trie);

/* Frees all nodes and entries, retaining value_size. */
void ds_trie_clear(ds_trie *trie);

size_t ds_trie_len(const ds_trie *trie);

bool ds_trie_is_empty(const ds_trie *trie);

ds_status ds_trie_insert(
    ds_trie *trie, const void *key, size_t key_len, const void *value, bool *inserted
);

bool ds_trie_find(const ds_trie *trie, const void *key, size_t key_len, void *out_value);

bool ds_trie_erase(ds_trie *trie, const void *key, size_t key_len);

bool ds_trie_has_prefix(const ds_trie *trie, const void *prefix, size_t prefix_len);

#endif /* DS_C_TRIE_H */
