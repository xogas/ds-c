#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/hash_map.h"
#include "ds-c/status.h"

enum {
    HASH_MAP_INITIAL_BUCKETS = 8,
};

struct ds_hash_map_node {
    struct ds_hash_map_node *next;
    size_t hash;
    /* Forces the following key to a max_align_t boundary. */
    max_align_t alignment;
};

static_assert(
    sizeof(struct ds_hash_map_node) % alignof(max_align_t) == 0,
    "hash map node key must be max_align_t aligned"
);

static unsigned char *hash_map_node_key(struct ds_hash_map_node *node) {
    return (unsigned char *)node + sizeof(*node);
}

static const unsigned char *hash_map_node_ckey(const struct ds_hash_map_node *node) {
    return (const unsigned char *)node + sizeof(*node);
}

static void *hash_map_node_value(const ds_hash_map *map, struct ds_hash_map_node *node) {
    return (unsigned char *)node + map->value_offset;
}

static const void *hash_map_node_cvalue(
    const ds_hash_map *map, const struct ds_hash_map_node *node
) {
    return (const unsigned char *)node + map->value_offset;
}

static bool hash_map_layout(
    size_t key_size, size_t value_size, size_t *value_offset, size_t *node_bytes
) {
    size_t align = alignof(max_align_t);
    size_t rounded_key_size = 0;
    if (!ds_checked_size_add(key_size, align - 1, &rounded_key_size)) {
        return false;
    }
    rounded_key_size -= rounded_key_size % align;

    size_t value_start = 0;
    if (!ds_checked_size_add(sizeof(struct ds_hash_map_node), rounded_key_size, &value_start)) {
        return false;
    }
    size_t total = 0;
    if (!ds_checked_size_add(value_start, value_size, &total)) {
        return false;
    }
    *value_offset = value_start;
    *node_bytes = total;
    return true;
}

static ds_status hash_map_next_buckets(const ds_hash_map *map, size_t needed, size_t *out) {
    size_t max_buckets = ds_capacity_limit(sizeof(*map->buckets));
    if (needed > max_buckets) {
        return DS_ERR_OVERFLOW;
    }

    size_t count = map->bucket_count == 0 ? HASH_MAP_INITIAL_BUCKETS : map->bucket_count;
    if (count > max_buckets) {
        count = max_buckets;
    }
    while (count < needed) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(count, 2, &doubled) || doubled > max_buckets) {
            count = needed;
            break;
        }
        count = doubled;
    }
    *out = count;
    return DS_OK;
}

static ds_status hash_map_rehash_to(ds_hash_map *map, size_t bucket_count) {
    assert(bucket_count > 0);
    if (bucket_count > ds_capacity_limit(sizeof(*map->buckets))) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (!ds_checked_size_mul(bucket_count, sizeof(*map->buckets), &bytes)) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_hash_map_node **new_buckets = map->alloc.alloc(map->alloc.ctx, bytes);
    if (new_buckets == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < bucket_count; i++) {
        new_buckets[i] = nullptr;
    }

    for (size_t i = 0; i < map->bucket_count; i++) {
        struct ds_hash_map_node *node = map->buckets[i];
        while (node != nullptr) {
            struct ds_hash_map_node *next = node->next;
            size_t index = node->hash % bucket_count;
            node->next = new_buckets[index];
            new_buckets[index] = node;
            node = next;
        }
    }

    if (map->buckets != nullptr) {
        size_t old_bytes = map->bucket_count * sizeof(*map->buckets);
        map->alloc.free(map->alloc.ctx, map->buckets, old_bytes);
    }
    map->buckets = new_buckets;
    map->bucket_count = bucket_count;
    return DS_OK;
}

static struct ds_hash_map_node *hash_map_lookup(
    const ds_hash_map *map, const void *key, size_t hash
) {
    if (map->bucket_count == 0) {
        return nullptr;
    }
    struct ds_hash_map_node *node = map->buckets[hash % map->bucket_count];
    while (node != nullptr) {
        if (node->hash == hash && map->equal(hash_map_node_ckey(node), key, map->ctx)) {
            return node;
        }
        node = node->next;
    }
    return nullptr;
}

static ds_status hash_map_new_node(
    ds_hash_map *map, const void *key, const void *value, size_t hash, struct ds_hash_map_node **out
) {
    if (map->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_hash_map_node *node = map->alloc.alloc(map->alloc.ctx, map->node_bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->next = nullptr;
    node->hash = hash;
    memcpy(hash_map_node_key(node), key, map->key_size);
    if (map->value_size > 0) {
        memcpy(hash_map_node_value(map, node), value, map->value_size);
    }
    *out = node;
    return DS_OK;
}

static void hash_map_free_node(ds_hash_map *map, struct ds_hash_map_node *node) {
    map->alloc.free(map->alloc.ctx, node, map->node_bytes);
}

void ds_hash_map_init(
    ds_hash_map *map,
    size_t key_size,
    size_t value_size,
    ds_hash_map_hash_fn hash,
    ds_hash_map_equal_fn equal,
    void *ctx,
    const ds_allocator *alloc
) {
    assert(map != nullptr);
    assert(key_size > 0);
    assert(hash != nullptr);
    assert(equal != nullptr);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    size_t value_offset = 0;
    size_t node_bytes = 0;
    if (!hash_map_layout(key_size, value_size, &value_offset, &node_bytes)) {
        value_offset = 0;
        node_bytes = 0;
    }

    map->buckets = nullptr;
    map->len = 0;
    map->bucket_count = 0;
    map->key_size = key_size;
    map->value_size = value_size;
    map->value_offset = value_offset;
    map->node_bytes = node_bytes;
    map->hash = hash;
    map->equal = equal;
    map->ctx = ctx;
    map->alloc = *alloc;
}

void ds_hash_map_free(ds_hash_map *map) {
    assert(map != nullptr);
    ds_hash_map_clear(map);
    if (map->buckets != nullptr) {
        size_t bytes = map->bucket_count * sizeof(*map->buckets);
        map->alloc.free(map->alloc.ctx, map->buckets, bytes);
    }
    *map = (ds_hash_map){0};
}

void ds_hash_map_clear(ds_hash_map *map) {
    assert(map != nullptr);
    for (size_t i = 0; i < map->bucket_count; i++) {
        struct ds_hash_map_node *node = map->buckets[i];
        while (node != nullptr) {
            struct ds_hash_map_node *next = node->next;
            hash_map_free_node(map, node);
            node = next;
        }
        map->buckets[i] = nullptr;
    }
    map->len = 0;
}

size_t ds_hash_map_len(const ds_hash_map *map) {
    assert(map != nullptr);
    return map->len;
}

bool ds_hash_map_is_empty(const ds_hash_map *map) {
    assert(map != nullptr);
    return map->len == 0;
}

size_t ds_hash_map_bucket_count(const ds_hash_map *map) {
    assert(map != nullptr);
    return map->bucket_count;
}

ds_status ds_hash_map_insert(ds_hash_map *map, const void *key, const void *value, bool *inserted) {
    assert(map != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || map->value_size == 0);
    if (map->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    size_t hash = map->hash(key, map->ctx);
    struct ds_hash_map_node *existing = hash_map_lookup(map, key, hash);
    if (existing != nullptr) {
        if (map->value_size > 0) {
            memcpy(hash_map_node_value(map, existing), value, map->value_size);
        }
        if (inserted != nullptr) {
            *inserted = false;
        }
        return DS_OK;
    }

    size_t new_len = 0;
    if (!ds_checked_size_add(map->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    bool grow = map->bucket_count == 0 || new_len > map->bucket_count;
    size_t new_bucket_count = map->bucket_count;
    if (grow) {
        ds_status st = hash_map_next_buckets(map, new_len, &new_bucket_count);
        if (st != DS_OK) {
            return st;
        }
    }

    struct ds_hash_map_node *node = nullptr;
    ds_status st = hash_map_new_node(map, key, value, hash, &node);
    if (st != DS_OK) {
        return st;
    }
    if (grow) {
        st = hash_map_rehash_to(map, new_bucket_count);
        if (st != DS_OK) {
            hash_map_free_node(map, node);
            return st;
        }
    }

    size_t index = node->hash % map->bucket_count;
    node->next = map->buckets[index];
    map->buckets[index] = node;
    map->len = new_len;
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_hash_map_find(const ds_hash_map *map, const void *key, void *out_value) {
    assert(map != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || map->value_size == 0);
    if (map->len == 0) {
        return false;
    }

    size_t hash = map->hash(key, map->ctx);
    struct ds_hash_map_node *node = hash_map_lookup(map, key, hash);
    if (node == nullptr) {
        return false;
    }
    if (map->value_size > 0) {
        memcpy(out_value, hash_map_node_cvalue(map, node), map->value_size);
    }
    return true;
}

bool ds_hash_map_erase(ds_hash_map *map, const void *key) {
    assert(map != nullptr);
    assert(key != nullptr);
    if (map->len == 0) {
        return false;
    }

    size_t hash = map->hash(key, map->ctx);
    size_t index = hash % map->bucket_count;
    struct ds_hash_map_node **link = &map->buckets[index];
    while (*link != nullptr) {
        struct ds_hash_map_node *node = *link;
        if (node->hash == hash && map->equal(hash_map_node_ckey(node), key, map->ctx)) {
            *link = node->next;
            hash_map_free_node(map, node);
            map->len--;
            return true;
        }
        link = &node->next;
    }
    return false;
}

ds_status ds_hash_map_resize(ds_hash_map *map, size_t bucket_count) {
    assert(map != nullptr);
    if (bucket_count == 0) {
        ds_hash_map_clear(map);
        if (map->buckets != nullptr) {
            size_t bytes = map->bucket_count * sizeof(*map->buckets);
            map->alloc.free(map->alloc.ctx, map->buckets, bytes);
            map->buckets = nullptr;
        }
        map->bucket_count = 0;
        return DS_OK;
    }
    if (bucket_count > ds_capacity_limit(sizeof(*map->buckets))) {
        return DS_ERR_OVERFLOW;
    }
    if (bucket_count == map->bucket_count) {
        return DS_OK;
    }
    return hash_map_rehash_to(map, bucket_count);
}
