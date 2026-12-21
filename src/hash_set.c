#include <assert.h>
#include <stddef.h>

#include "ds-c/allocator.h"
#include "ds-c/hash_map.h"
#include "ds-c/hash_set.h"
#include "ds-c/status.h"

void ds_hash_set_init(
    ds_hash_set *set,
    size_t key_size,
    ds_hash_map_hash_fn hash,
    ds_hash_map_equal_fn equal,
    void *ctx,
    const ds_allocator *alloc
) {
    assert(set != nullptr);
    ds_hash_map_init(&set->map, key_size, 0, hash, equal, ctx, alloc);
}

void ds_hash_set_free(ds_hash_set *set) {
    assert(set != nullptr);
    ds_hash_map_free(&set->map);
}

void ds_hash_set_clear(ds_hash_set *set) {
    assert(set != nullptr);
    ds_hash_map_clear(&set->map);
}

size_t ds_hash_set_len(const ds_hash_set *set) {
    assert(set != nullptr);
    return ds_hash_map_len(&set->map);
}

bool ds_hash_set_is_empty(const ds_hash_set *set) {
    assert(set != nullptr);
    return ds_hash_map_is_empty(&set->map);
}

size_t ds_hash_set_bucket_count(const ds_hash_set *set) {
    assert(set != nullptr);
    return ds_hash_map_bucket_count(&set->map);
}

ds_status ds_hash_set_insert(ds_hash_set *set, const void *key, bool *inserted) {
    assert(set != nullptr);
    return ds_hash_map_insert(&set->map, key, nullptr, inserted);
}

bool ds_hash_set_find(const ds_hash_set *set, const void *key) {
    assert(set != nullptr);
    return ds_hash_map_find(&set->map, key, nullptr);
}

bool ds_hash_set_erase(ds_hash_set *set, const void *key) {
    assert(set != nullptr);
    return ds_hash_map_erase(&set->map, key);
}

ds_status ds_hash_set_resize(ds_hash_set *set, size_t bucket_count) {
    assert(set != nullptr);
    return ds_hash_map_resize(&set->map, bucket_count);
}
