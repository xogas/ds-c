#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "datastruct/open_hash_map.h"
#include "datastruct/status.h"
#include "internal.h"

enum {
    OPEN_HASH_MAP_INITIAL_CAPACITY = 8,
};

enum {
    OPEN_HASH_MAP_EMPTY = 0,
    OPEN_HASH_MAP_OCCUPIED = 1,
    OPEN_HASH_MAP_TOMBSTONE = 2,
};

struct open_hash_map_meta {
    size_t hash;
    unsigned char state;
};

static_assert(
    alignof(struct open_hash_map_meta) <= alignof(max_align_t),
    "open hash map metadata alignment exceeds max_align_t"
);

static bool open_hash_map_layout(
    size_t key_size, size_t value_size, size_t *key_offset, size_t *value_offset, size_t *slot_bytes
) {
    const size_t alignment = alignof(max_align_t);
    size_t key_start = 0;
    if (!ds_internal_align_up(sizeof(struct open_hash_map_meta), alignment, &key_start)) {
        return false;
    }
    size_t rounded_key = 0;
    if (!ds_internal_align_up(key_size, alignment, &rounded_key)) {
        return false;
    }
    size_t value_start = 0;
    if (ckd_add(&value_start, key_start, rounded_key)) {
        return false;
    }
    size_t total = 0;
    if (ckd_add(&total, value_start, value_size)) {
        return false;
    }
    size_t rounded_total = 0;
    if (!ds_internal_align_up(total, alignment, &rounded_total)) {
        return false;
    }

    *key_offset = key_start;
    *value_offset = value_start;
    *slot_bytes = rounded_total;
    return true;
}

static size_t open_hash_map_next_index(size_t index, size_t cap) {
    index++;
    return index == cap ? 0 : index;
}

static unsigned char *open_hash_map_slot(ds_open_hash_map *map, size_t index) {
    return map->slots + index * map->slot_bytes;
}

static const unsigned char *open_hash_map_cslot(const ds_open_hash_map *map, size_t index) {
    return map->slots + index * map->slot_bytes;
}

static struct open_hash_map_meta *open_hash_map_meta(ds_open_hash_map *map, size_t index) {
    return (struct open_hash_map_meta *)open_hash_map_slot(map, index);
}

static ds_status open_hash_map_rehash(ds_open_hash_map *map, size_t new_cap) {
    assert(map != nullptr);
    assert(new_cap > 0);
    assert(new_cap > map->len);
    if (map->slot_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }
    if (new_cap > ds_internal_capacity_limit(map->slot_bytes)) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_bytes = 0;
    if (ckd_mul(&new_bytes, new_cap, map->slot_bytes)) {
        return DS_ERR_OVERFLOW;
    }
    unsigned char *new_slots = malloc(new_bytes);
    if (new_slots == nullptr) {
        return DS_ERR_NOMEM;
    }

    for (size_t i = 0; i < new_cap; i++) {
        struct open_hash_map_meta *meta =
            (struct open_hash_map_meta *)(new_slots + i * map->slot_bytes);
        meta->hash = 0;
        meta->state = OPEN_HASH_MAP_EMPTY;
    }

    if (map->slots != nullptr) {
        for (size_t i = 0; i < map->cap; i++) {
            const unsigned char *old_slot = open_hash_map_cslot(map, i);
            const struct open_hash_map_meta *old_meta = (const struct open_hash_map_meta *)old_slot;
            if (old_meta->state != OPEN_HASH_MAP_OCCUPIED) {
                continue;
            }

            size_t index = old_meta->hash % new_cap;
            while (((struct open_hash_map_meta *)(new_slots + index * map->slot_bytes))->state ==
                   OPEN_HASH_MAP_OCCUPIED) {
                index = open_hash_map_next_index(index, new_cap);
            }
            unsigned char *new_slot = new_slots + index * map->slot_bytes;
            struct open_hash_map_meta *new_meta = (struct open_hash_map_meta *)new_slot;
            memcpy(new_slot + map->key_offset, old_slot + map->key_offset, map->key_size);
            if (map->value_size > 0) {
                memcpy(new_slot + map->value_offset, old_slot + map->value_offset, map->value_size);
            }
            new_meta->hash = old_meta->hash;
            new_meta->state = OPEN_HASH_MAP_OCCUPIED;
        }
    }

    free(map->slots);
    map->slots = new_slots;
    map->cap = new_cap;
    map->tombstones = 0;
    return DS_OK;
}

static bool open_hash_map_lookup(
    const ds_open_hash_map *map, const void *key, size_t hash, size_t *out_index
) {
    assert(map->cap > 0);
    size_t index = hash % map->cap;
    for (size_t step = 0; step < map->cap; step++) {
        const unsigned char *slot = open_hash_map_cslot(map, index);
        const struct open_hash_map_meta *meta = (const struct open_hash_map_meta *)slot;
        if (meta->state == OPEN_HASH_MAP_EMPTY) {
            return false;
        }
        if (meta->state == OPEN_HASH_MAP_OCCUPIED && meta->hash == hash &&
            map->equal(slot + map->key_offset, key, map->ctx)) {
            *out_index = index;
            return true;
        }
        index = open_hash_map_next_index(index, map->cap);
    }
    return false;
}

void ds_open_hash_map_init(
    ds_open_hash_map *map,
    size_t key_size,
    size_t value_size,
    ds_open_hash_map_hash_fn hash,
    ds_open_hash_map_equal_fn equal,
    void *ctx
) {
    assert(map != nullptr);
    assert(key_size > 0);
    assert(hash != nullptr);
    assert(equal != nullptr);

    size_t key_offset = 0;
    size_t value_offset = 0;
    size_t slot_bytes = 0;
    if (!open_hash_map_layout(key_size, value_size, &key_offset, &value_offset, &slot_bytes)) {
        key_offset = 0;
        value_offset = 0;
        slot_bytes = 0;
    }

    map->slots = nullptr;
    map->len = 0;
    map->cap = 0;
    map->tombstones = 0;
    map->key_size = key_size;
    map->value_size = value_size;
    map->key_offset = key_offset;
    map->value_offset = value_offset;
    map->slot_bytes = slot_bytes;
    map->hash = hash;
    map->equal = equal;
    map->ctx = ctx;
}

void ds_open_hash_map_free(ds_open_hash_map *map) {
    assert(map != nullptr);
    free(map->slots);
    *map = (ds_open_hash_map){0};
}

void ds_open_hash_map_clear(ds_open_hash_map *map) {
    assert(map != nullptr);
    if (map->slots != nullptr) {
        for (size_t i = 0; i < map->cap; i++) {
            struct open_hash_map_meta *meta = open_hash_map_meta(map, i);
            meta->hash = 0;
            meta->state = OPEN_HASH_MAP_EMPTY;
        }
    }
    map->len = 0;
    map->tombstones = 0;
}

size_t ds_open_hash_map_len(const ds_open_hash_map *map) {
    assert(map != nullptr);
    return map->len;
}

bool ds_open_hash_map_is_empty(const ds_open_hash_map *map) {
    assert(map != nullptr);
    return map->len == 0;
}

size_t ds_open_hash_map_capacity(const ds_open_hash_map *map) {
    assert(map != nullptr);
    return map->cap;
}

ds_status ds_open_hash_map_insert(
    ds_open_hash_map *map, const void *key, const void *value, bool *inserted
) {
    assert(map != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || map->value_size == 0);
    if (map->slot_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    size_t hash = map->hash(key, map->ctx);
    if (map->len > 0) {
        size_t found_index = 0;
        if (open_hash_map_lookup(map, key, hash, &found_index)) {
            if (map->value_size > 0) {
                unsigned char *value_out = open_hash_map_slot(map, found_index) + map->value_offset;
                memcpy(value_out, value, map->value_size);
            }
            if (inserted != nullptr) {
                *inserted = false;
            }
            return DS_OK;
        }
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, map->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    size_t max_cap = ds_internal_capacity_limit(map->slot_bytes);
    size_t new_cap = map->cap;
    bool need_rehash = false;
    if (map->cap == 0) {
        new_cap = OPEN_HASH_MAP_INITIAL_CAPACITY;
        if (new_cap > max_cap || new_len >= new_cap) {
            return DS_ERR_OVERFLOW;
        }
        need_rehash = true;
    } else {
        size_t used = 0;
        if (ckd_add(&used, map->len, map->tombstones)) {
            return DS_ERR_OVERFLOW;
        }
        size_t used_next = 0;
        if (ckd_add(&used_next, used, 1)) {
            return DS_ERR_OVERFLOW;
        }
        size_t threshold = map->cap - map->cap / 4;
        if (used_next > threshold) {
            need_rehash = true;
            if (new_len > threshold) {
                size_t doubled = 0;
                if (ckd_mul(&doubled, map->cap, 2) || doubled > max_cap) {
                    doubled = max_cap;
                }
                new_cap = doubled;
                if (new_len >= new_cap) {
                    return DS_ERR_OVERFLOW;
                }
            }
        }
    }

    if (need_rehash) {
        ds_status st = open_hash_map_rehash(map, new_cap);
        if (st != DS_OK) {
            return st;
        }
    }

    size_t index = hash % map->cap;
    while (open_hash_map_meta(map, index)->state == OPEN_HASH_MAP_OCCUPIED) {
        index = open_hash_map_next_index(index, map->cap);
    }
    unsigned char *slot = open_hash_map_slot(map, index);
    struct open_hash_map_meta *meta = (struct open_hash_map_meta *)slot;
    bool was_tombstone = meta->state == OPEN_HASH_MAP_TOMBSTONE;
    memcpy(slot + map->key_offset, key, map->key_size);
    if (map->value_size > 0) {
        memcpy(slot + map->value_offset, value, map->value_size);
    }
    meta->hash = hash;
    meta->state = OPEN_HASH_MAP_OCCUPIED;
    if (was_tombstone) {
        assert(map->tombstones > 0);
        map->tombstones--;
    }
    map->len = new_len;
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_open_hash_map_find(const ds_open_hash_map *map, const void *key, void *out_value) {
    assert(map != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || map->value_size == 0);
    if (map->len == 0) {
        return false;
    }

    size_t hash = map->hash(key, map->ctx);
    size_t index = 0;
    if (!open_hash_map_lookup(map, key, hash, &index)) {
        return false;
    }
    if (map->value_size > 0) {
        memcpy(out_value, open_hash_map_cslot(map, index) + map->value_offset, map->value_size);
    }
    return true;
}

bool ds_open_hash_map_erase(ds_open_hash_map *map, const void *key) {
    assert(map != nullptr);
    assert(key != nullptr);
    if (map->len == 0) {
        return false;
    }

    size_t hash = map->hash(key, map->ctx);
    size_t index = 0;
    if (!open_hash_map_lookup(map, key, hash, &index)) {
        return false;
    }

    open_hash_map_meta(map, index)->state = OPEN_HASH_MAP_TOMBSTONE;
    map->len--;
    map->tombstones++;
    return true;
}
