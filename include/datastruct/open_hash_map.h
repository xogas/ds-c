#ifndef DS_C_OPEN_HASH_MAP_H
#define DS_C_OPEN_HASH_MAP_H

#include <stddef.h>

#include "datastruct/status.h"

typedef size_t (*ds_open_hash_map_hash_fn)(const void *key, void *ctx);
typedef bool (*ds_open_hash_map_equal_fn)(const void *lhs, const void *rhs, void *ctx);

/*
 * Type-erased open-addressing hash map with linear probing and tombstones.
 *
 * Caller owns *map; the map owns one slot block. Keys and values are copied as
 * bytes. Resources referenced by those bytes remain caller-owned. No borrowed
 * pointers or iterators are exposed.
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
 * find and erase scan linearly from the hash slot and skip tombstones. An
 * empty slot ends a search. erase writes a tombstone and does not shrink
 * capacity. insert adds or replaces an entry; inserted may be null. If a new
 * key would make live entries plus tombstones exceed 3/4 of capacity, insert
 * rehashes: it keeps capacity when tombstones alone caused the pressure, and
 * otherwise doubles capacity. Initial capacity is 8. A replacement does not
 * allocate.
 *
 * Storage uses malloc and free directly. insert returns DS_ERR_OVERFLOW for
 * length, layout, or capacity overflow, and DS_ERR_NOMEM for allocation
 * failure; on failure map and inserted are unchanged. There is no explicit
 * resize operation.
 *
 * Complexity excluding hash/equal callbacks: init, len, is_empty, and
 * capacity are O(1); find and erase are O(1) average and O(capacity) worst
 * case; insert is O(1) average and may rehash O(len + capacity); clear is
 * O(capacity); free is O(1).
 *
 * The map is not thread-safe. Concurrent access requires external
 * synchronization. Separate maps may be used concurrently only when their
 * callbacks and shared contexts are safe.
 */
typedef struct ds_open_hash_map {
    /* Owned slot block; nullptr when cap == 0. */
    unsigned char *slots;
    size_t len;
    size_t cap;
    size_t tombstones;
    size_t key_size;
    size_t value_size;
    size_t key_offset;
    size_t value_offset;
    size_t slot_bytes;
    ds_open_hash_map_hash_fn hash;
    ds_open_hash_map_equal_fn equal;
    void *ctx;
} ds_open_hash_map;

/* Init for key_size > 0, value_size >= 0, and non-null callbacks. */
void ds_open_hash_map_init(
    ds_open_hash_map *map,
    size_t key_size,
    size_t value_size,
    ds_open_hash_map_hash_fn hash,
    ds_open_hash_map_equal_fn equal,
    void *ctx
);

/* Frees the slot block and zeroes map; idempotent. */
void ds_open_hash_map_free(ds_open_hash_map *map);

/* Removes all entries and retains the slot block. */
void ds_open_hash_map_clear(ds_open_hash_map *map);

size_t ds_open_hash_map_len(const ds_open_hash_map *map);

bool ds_open_hash_map_is_empty(const ds_open_hash_map *map);

size_t ds_open_hash_map_capacity(const ds_open_hash_map *map);

ds_status ds_open_hash_map_insert(
    ds_open_hash_map *map, const void *key, const void *value, bool *inserted
);

bool ds_open_hash_map_find(const ds_open_hash_map *map, const void *key, void *out_value);

bool ds_open_hash_map_erase(ds_open_hash_map *map, const void *key);

#endif /* DS_C_OPEN_HASH_MAP_H */
