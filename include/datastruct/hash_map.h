#ifndef DS_C_HASH_MAP_H
#define DS_C_HASH_MAP_H

#include <stddef.h>

#include "datastruct/status.h"

typedef size_t (*ds_hash_map_hash_fn)(const void *key, void *ctx);
typedef bool (*ds_hash_map_equal_fn)(const void *lhs, const void *rhs, void *ctx);

struct ds_hash_map_node;

/*
 * Type-erased hash map with separate chaining.
 *
 * Caller owns *map; the map owns its bucket array and one allocation per
 * entry. Keys and values are copied as bytes. Resources referenced by those
 * bytes remain caller-owned. No borrowed pointers or iterators are exposed.
 *
 * Key and value types must be complete, unqualified, non-array object types
 * with alignof(T) <= alignof(max_align_t). key_size must be > 0; value_size
 * may be 0, in which case value and out_value pointers may be null. Runtime
 * calls cannot verify sizes.
 *
 * hash and equal must be non-null and receive the same ctx passed to init.
 * Equal keys must produce equal hash values, and hash/equal behavior for
 * stored keys must remain stable while the map is live. ctx must outlive the
 * map and be stable while the map is live. Callbacks may inspect key bytes
 * during the call, but must not modify the map or retain key pointers.
 *
 * insert adds or replaces an entry; inserted may be null. A replacement does
 * not allocate. find copies the value and returns true, or returns false
 * without changing out_value when absent. erase returns true when a key was
 * removed. No entry pointers are returned.
 *
 * Buckets start at 8 when the first key is inserted and grow when a new key
 * would make len exceed bucket_count. Storage uses malloc and free directly.
 * insert returns DS_ERR_OVERFLOW for length, node-layout, or bucket-capacity
 * overflow, and DS_ERR_NOMEM for allocation failure; on failure map and
 * inserted are unchanged. There is no explicit resize operation.
 *
 * Complexity excluding hash/equal callbacks: init, len, is_empty, and
 * bucket_count are O(1); insert, find, and erase are O(1) average and O(len)
 * worst case; a growth may additionally rehash O(len + bucket_count); clear
 * and free are O(len + bucket_count).
 *
 * The map is not thread-safe. Concurrent access requires external
 * synchronization. Separate maps may be used concurrently only when their
 * callbacks and shared contexts are safe.
 */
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
} ds_hash_map;

/* Init for key_size > 0, value_size >= 0, and non-null callbacks. */
void ds_hash_map_init(
    ds_hash_map *map,
    size_t key_size,
    size_t value_size,
    ds_hash_map_hash_fn hash,
    ds_hash_map_equal_fn equal,
    void *ctx
);

/* Frees all entries and buckets and zeroes map; idempotent. */
void ds_hash_map_free(ds_hash_map *map);

/* Frees all entries and retains bucket storage. */
void ds_hash_map_clear(ds_hash_map *map);

size_t ds_hash_map_len(const ds_hash_map *map);

bool ds_hash_map_is_empty(const ds_hash_map *map);

size_t ds_hash_map_bucket_count(const ds_hash_map *map);

ds_status ds_hash_map_insert(ds_hash_map *map, const void *key, const void *value, bool *inserted);

bool ds_hash_map_find(const ds_hash_map *map, const void *key, void *out_value);

bool ds_hash_map_erase(ds_hash_map *map, const void *key);

#endif /* DS_C_HASH_MAP_H */
