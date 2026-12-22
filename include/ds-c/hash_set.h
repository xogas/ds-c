#ifndef DS_C_HASH_SET_H
#define DS_C_HASH_SET_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime byte-oriented hash set with separate chaining.
 *
 * Keys are copied as bytes into separately allocated nodes. The set owns
 * its bucket array and nodes; resources referenced by key bytes remain
 * caller-owned. The caller owns the ds_hash_set object. Each new key
 * allocates one node; the bucket array is allocated separately.
 *
 * Key contract: a complete object type without top-level qualifiers, with
 * alignof <= alignof(max_align_t). Array types are not supported.
 * key_size must be greater than 0. Runtime functions cannot verify the
 * type; callers must keep key_size consistent with the callback contract.
 *
 * hash and equal must be non-null and receive the same ctx passed to init.
 * Equal keys must produce equal hash values. ctx must outlive the set and
 * remain stable while the set is live; callbacks must not modify the set or
 * retain key pointers beyond the call. A callback may inspect key bytes
 * only for the duration of the call.
 *
 * Insert reports a duplicate with inserted=false and leaves the set
 * unchanged. Find reports membership, and erase reports whether a key was
 * removed. Deletion unlinks the node before freeing it and leaves the set
 * valid. No borrowed pointers or iterators are exposed.
 *
 * Buckets start at 8 when first needed and double when a new key would
 * make len exceed bucket_count. resize changes bucket_count and rehashes
 * keys; resize 0 frees all entries and bucket storage. resize failures
 * leave the set unchanged. Bucket count is limited by the pointer-array
 * capacity limit. insert returns DS_ERR_OVERFLOW for length, node-layout,
 * or bucket-capacity overflow and DS_ERR_NOMEM for allocation failure.
 *
 * Complexity (excluding hash/equal and allocator callbacks): init, len,
 * bucket_count, and is_empty are O(1); insert, find, and erase are O(1)
 * average and O(len) worst case; resize is O(len + bucket_count) worst
 * case; clear and free are O(len + bucket_count).
 *
 * Thread safety: not thread-safe. Concurrent access to the same set requires
 * external synchronization. Separate sets may be used concurrently only if
 * allocator callbacks, hash/equal callbacks, and shared contexts are safe.
 */
typedef size_t (*ds_hash_set_hash_fn)(const void *key, void *ctx);
typedef bool (*ds_hash_set_equal_fn)(const void *lhs, const void *rhs, void *ctx);

struct ds_hash_set_node;

typedef struct ds_hash_set {
    /* Owned bucket array; nullptr when bucket_count == 0. */
    struct ds_hash_set_node **buckets;
    size_t len;
    size_t bucket_count;
    size_t key_size;
    size_t node_bytes;
    ds_hash_set_hash_fn hash;
    ds_hash_set_equal_fn equal;
    void *ctx;
    ds_allocator alloc;
} ds_hash_set;

/* Inits non-null set for key_size > 0 and non-null callbacks; copies alloc;
 * nullptr = default. */
void ds_hash_set_init(
    ds_hash_set *set,
    size_t key_size,
    ds_hash_set_hash_fn hash,
    ds_hash_set_equal_fn equal,
    void *ctx,
    const ds_allocator *alloc
);

/* Frees all keys and buckets and resets set; idempotent; caller owns set. */
void ds_hash_set_free(ds_hash_set *set);

/* Frees all keys and retains bucket storage; set becomes empty. */
void ds_hash_set_clear(ds_hash_set *set);

/* Returns the number of keys. */
size_t ds_hash_set_len(const ds_hash_set *set);

/* Returns true when set contains no keys. */
bool ds_hash_set_is_empty(const ds_hash_set *set);

/* Returns the current bucket count. */
size_t ds_hash_set_bucket_count(const ds_hash_set *set);

/* Inserts a key; may allocate node and bucket storage; sets non-null inserted
 * to true for a new key and false for a duplicate; set and inserted are
 * unchanged on failure. */
ds_status ds_hash_set_insert(ds_hash_set *set, const void *key, bool *inserted);

/* Returns true when key is present. */
bool ds_hash_set_find(const ds_hash_set *set, const void *key);

/* Removes key and frees its node; returns true when removed. */
bool ds_hash_set_erase(ds_hash_set *set, const void *key);

/* Sets bucket_count and rehashes keys; bucket_count 0 frees all keys and
 * bucket storage; may allocate; failure leaves set unchanged. */
ds_status ds_hash_set_resize(ds_hash_set *set, size_t bucket_count);

#endif /* DS_C_HASH_SET_H */
