#ifndef DS_C_HASH_MAP_H
#define DS_C_HASH_MAP_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime byte-oriented hash map with separate chaining.
 *
 * Keys and values are copied as bytes into separately allocated nodes. The
 * map owns its bucket array and nodes; resources referenced by key or value
 * bytes remain caller-owned. The caller owns the ds_hash_map object. Each new
 * entry allocates one node; the bucket array is allocated separately.
 *
 * Key/value contract: a complete object type without top-level qualifiers,
 * with alignof <= alignof(max_align_t). Array types are not supported.
 * key_size must be greater than 0. value_size may be 0, in which case values
 * are empty and value pointers may be null. Runtime functions cannot verify
 * the types; callers must keep key_size and value_size consistent with the
 * callback contract.
 *
 * hash and equal must be non-null and receive the same ctx passed to init.
 * Equal keys must produce equal hash values. ctx must outlive the map and
 * remain stable while the map is live; callbacks must not modify the map or
 * retain key pointers beyond the call. A callback may inspect key bytes only
 * for the duration of the call.
 *
 * Insert adds a new key or replaces the value of an existing equal key and
 * reports inserted=false for a replacement. Find copies the value and leaves
 * out_value unchanged when the key is absent. Erase reports whether a key was
 * removed. Deletion unlinks the node before freeing it and leaves the map
 * valid. No borrowed pointers or iterators are exposed.
 *
 * Buckets start at 8 when first needed and double when a new key would make
 * len exceed bucket_count. resize changes bucket_count and rehashes entries;
 * resize 0 frees all entries and bucket storage. resize failures leave the map
 * unchanged. Bucket count is limited by the pointer-array capacity limit.
 * insert returns DS_ERR_OVERFLOW for length, node-layout, or bucket-capacity
 * overflow and DS_ERR_NOMEM for allocation failure.
 *
 * Overwriting, erasing, clearing, or freeing keys or values with referenced
 * resources requires caller cleanup first; the map has no cleanup callback.
 *
 * Complexity (excluding hash/equal and allocator callbacks): init, len,
 * bucket_count, and is_empty are O(1); insert, find, and erase are O(1)
 * average and O(len) worst case; resize is O(len + bucket_count) worst case;
 * clear and free are O(len + bucket_count).
 *
 * Thread safety: not thread-safe. Concurrent access to the same map requires
 * external synchronization. Separate maps may be used concurrently only if
 * allocator callbacks, hash/equal callbacks, and shared contexts are safe.
 */
typedef size_t (*ds_hash_map_hash_fn)(const void *key, void *ctx);
typedef bool (*ds_hash_map_equal_fn)(const void *lhs, const void *rhs, void *ctx);

struct ds_hash_map_node;

typedef struct ds_hash_map {
    /* Owned bucket array; nullptr when bucket_count == 0. */
    struct ds_hash_map_node **buckets;
    size_t len;
    size_t bucket_count;
    size_t key_size;
    size_t value_size;
    size_t value_offset;
    size_t node_bytes;
    ds_hash_map_hash_fn hash;
    ds_hash_map_equal_fn equal;
    void *ctx;
    ds_allocator alloc;
} ds_hash_map;

/* Inits non-null map for key_size > 0, value_size >= 0, non-null callbacks;
 * copies alloc; nullptr = default. */
void ds_hash_map_init(
    ds_hash_map *map,
    size_t key_size,
    size_t value_size,
    ds_hash_map_hash_fn hash,
    ds_hash_map_equal_fn equal,
    void *ctx,
    const ds_allocator *alloc
);

/* Frees all nodes and buckets and resets map; idempotent; caller owns map. */
void ds_hash_map_free(ds_hash_map *map);

/* Frees all nodes and retains bucket storage; map becomes empty. */
void ds_hash_map_clear(ds_hash_map *map);

/* Returns the number of entries. */
size_t ds_hash_map_len(const ds_hash_map *map);

/* Returns true when map contains no entries. */
bool ds_hash_map_is_empty(const ds_hash_map *map);

/* Returns the current bucket count. */
size_t ds_hash_map_bucket_count(const ds_hash_map *map);

/* Inserts or replaces an entry; may allocate node and bucket storage; sets
 * non-null inserted to true for a new key and false for a replacement; map and
 * inserted are unchanged on failure. */
ds_status ds_hash_map_insert(ds_hash_map *map, const void *key, const void *value, bool *inserted);

/* Finds key; copies value into non-null out_value (or ignores out_value when
 * value_size == 0) and returns true; returns false with out_value unchanged
 * when absent. */
bool ds_hash_map_find(const ds_hash_map *map, const void *key, void *out_value);

/* Removes key and frees its node; returns true when removed. */
bool ds_hash_map_erase(ds_hash_map *map, const void *key);

/* Sets bucket_count and rehashes entries; bucket_count 0 frees all entries
 * and bucket storage; may allocate; failure leaves map unchanged. */
ds_status ds_hash_map_resize(ds_hash_map *map, size_t bucket_count);

#endif /* DS_C_HASH_MAP_H */
