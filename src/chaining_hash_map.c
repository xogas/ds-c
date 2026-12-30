#include "ds-c/chaining_hash_map.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t chaining_hash_map_initial_buckets = 8;
static constexpr uint32_t chaining_hash_map_multiplier = UINT32_C(0x9E3779B1);

static size_t chaining_hash_map_bucket_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(struct ds_chaining_hash_map_node *);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(struct ds_chaining_hash_map_node *);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static size_t chaining_hash_map_index(int32_t key, size_t bucket_count) {
    uint32_t hash = (uint32_t)key * chaining_hash_map_multiplier;
    return (size_t)hash % bucket_count;
}

static struct ds_chaining_hash_map_node *chaining_hash_map_node_new(int32_t key, int32_t value) {
    struct ds_chaining_hash_map_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->key = key;
    node->value = value;
    node->next = nullptr;
    return node;
}

static enum ds_status chaining_hash_map_grow(
    struct ds_chaining_hash_map *map, struct ds_chaining_hash_map_node *new_node
) {
    size_t limit = chaining_hash_map_bucket_limit();
    size_t new_bucket_count = 0;
    if (map->bucket_count == 0) {
        new_bucket_count = chaining_hash_map_initial_buckets;
    } else if (map->bucket_count > limit / 2) {
        new_bucket_count = limit;
    } else {
        new_bucket_count = map->bucket_count * 2;
    }
    if (new_bucket_count > limit) {
        new_bucket_count = limit;
    }
    if (new_bucket_count <= map->bucket_count) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, new_bucket_count, sizeof(*map->buckets))) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_chaining_hash_map_node **new_buckets = malloc(bytes);
    if (new_buckets == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < new_bucket_count; i++) {
        new_buckets[i] = nullptr;
    }

    for (size_t i = 0; i < map->bucket_count; i++) {
        struct ds_chaining_hash_map_node *node = map->buckets[i];
        while (node != nullptr) {
            struct ds_chaining_hash_map_node *next = node->next;
            size_t index = chaining_hash_map_index(node->key, new_bucket_count);
            node->next = new_buckets[index];
            new_buckets[index] = node;
            node = next;
        }
    }
    size_t index = chaining_hash_map_index(new_node->key, new_bucket_count);
    new_node->next = new_buckets[index];
    new_buckets[index] = new_node;

    free(map->buckets);
    map->buckets = new_buckets;
    map->bucket_count = new_bucket_count;
    map->len++;
    return DS_OK;
}

void ds_chaining_hash_map_init(struct ds_chaining_hash_map *map) {
    assert(map != nullptr);
    map->buckets = nullptr;
    map->bucket_count = 0;
    map->len = 0;
}

void ds_chaining_hash_map_clear(struct ds_chaining_hash_map *map) {
    assert(map != nullptr);
    for (size_t i = 0; i < map->bucket_count; i++) {
        struct ds_chaining_hash_map_node *node = map->buckets[i];
        while (node != nullptr) {
            struct ds_chaining_hash_map_node *next = node->next;
            free(node);
            node = next;
        }
        map->buckets[i] = nullptr;
    }
    map->len = 0;
}

void ds_chaining_hash_map_free(struct ds_chaining_hash_map *map) {
    assert(map != nullptr);
    ds_chaining_hash_map_clear(map);
    free(map->buckets);
    map->buckets = nullptr;
    map->bucket_count = 0;
    map->len = 0;
}

enum ds_status ds_chaining_hash_map_set(struct ds_chaining_hash_map *map, int32_t key, int32_t value) {
    assert(map != nullptr);
    if (map->bucket_count > 0) {
        struct ds_chaining_hash_map_node *node = map->buckets[chaining_hash_map_index(key, map->bucket_count)];
        while (node != nullptr) {
            if (node->key == key) {
                node->value = value;
                return DS_OK;
            }
            node = node->next;
        }
    }

    struct ds_chaining_hash_map_node *new_node = chaining_hash_map_node_new(key, value);
    if (new_node == nullptr) {
        return DS_ERR_NOMEM;
    }
    if (map->bucket_count == 0 || map->len >= map->bucket_count - map->bucket_count / 4) {
        enum ds_status st = chaining_hash_map_grow(map, new_node);
        if (st != DS_OK) {
            free(new_node);
            return st;
        }
        return DS_OK;
    }

    size_t index = chaining_hash_map_index(key, map->bucket_count);
    new_node->next = map->buckets[index];
    map->buckets[index] = new_node;
    map->len++;
    return DS_OK;
}

bool ds_chaining_hash_map_get(const struct ds_chaining_hash_map *map, int32_t key, int32_t *out) {
    assert(map != nullptr);
    assert(out != nullptr);
    if (map->bucket_count == 0) {
        return false;
    }
    struct ds_chaining_hash_map_node *node = map->buckets[chaining_hash_map_index(key, map->bucket_count)];
    while (node != nullptr) {
        if (node->key == key) {
            *out = node->value;
            return true;
        }
        node = node->next;
    }
    return false;
}

bool ds_chaining_hash_map_remove(struct ds_chaining_hash_map *map, int32_t key) {
    assert(map != nullptr);
    if (map->bucket_count == 0) {
        return false;
    }
    size_t index = chaining_hash_map_index(key, map->bucket_count);
    struct ds_chaining_hash_map_node **link = &map->buckets[index];
    while (*link != nullptr) {
        struct ds_chaining_hash_map_node *node = *link;
        if (node->key == key) {
            *link = node->next;
            free(node);
            map->len--;
            return true;
        }
        link = &node->next;
    }
    return false;
}
