#include "ds-c/open_addressing_hash_map.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t open_addressing_hash_map_initial_capacity = 8;
static constexpr uint32_t open_addressing_hash_map_multiplier = UINT32_C(0x9E3779B1);

static size_t open_addressing_hash_map_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(struct ds_open_addressing_hash_map_slot);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(struct ds_open_addressing_hash_map_slot);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static size_t open_addressing_hash_map_index(int32_t key, size_t cap) {
    uint32_t hash = (uint32_t)key * open_addressing_hash_map_multiplier;
    return (size_t)hash % cap;
}

static size_t open_addressing_hash_map_next_capacity(size_t cap, size_t limit) {
    size_t next = 0;
    if (cap == 0) {
        next = open_addressing_hash_map_initial_capacity;
    } else if (cap > limit / 2) {
        next = limit;
    } else {
        next = cap * 2;
    }
    if (next > limit) {
        next = limit;
    }
    return next;
}

static enum ds_status open_addressing_hash_map_rehash(struct ds_open_addressing_hash_map *map, size_t new_cap) {
    size_t bytes = 0;
    if (ckd_mul(&bytes, new_cap, sizeof(*map->slots))) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_open_addressing_hash_map_slot *new_slots = malloc(bytes);
    if (new_slots == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < new_cap; i++) {
        new_slots[i].key = 0;
        new_slots[i].value = 0;
        new_slots[i].state = DS_OPEN_ADDRESSING_HASH_MAP_EMPTY;
    }

    for (size_t i = 0; i < map->cap; i++) {
        if (map->slots[i].state != DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED) {
            continue;
        }
        int32_t key = map->slots[i].key;
        size_t index = open_addressing_hash_map_index(key, new_cap);
        while (new_slots[index].state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED) {
            index = (index + 1) % new_cap;
        }
        new_slots[index].key = key;
        new_slots[index].value = map->slots[i].value;
        new_slots[index].state = DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED;
    }

    free(map->slots);
    map->slots = new_slots;
    map->cap = new_cap;
    map->tombstones = 0;
    return DS_OK;
}

void ds_open_addressing_hash_map_init(struct ds_open_addressing_hash_map *map) {
    assert(map != nullptr);
    map->slots = nullptr;
    map->cap = 0;
    map->len = 0;
    map->tombstones = 0;
}

void ds_open_addressing_hash_map_clear(struct ds_open_addressing_hash_map *map) {
    assert(map != nullptr);
    for (size_t i = 0; i < map->cap; i++) {
        map->slots[i].key = 0;
        map->slots[i].value = 0;
        map->slots[i].state = DS_OPEN_ADDRESSING_HASH_MAP_EMPTY;
    }
    map->len = 0;
    map->tombstones = 0;
}

void ds_open_addressing_hash_map_free(struct ds_open_addressing_hash_map *map) {
    assert(map != nullptr);
    free(map->slots);
    *map = (struct ds_open_addressing_hash_map){ .slots = nullptr, .cap = 0, .len = 0, .tombstones = 0 };
}

enum ds_status ds_open_addressing_hash_map_set(struct ds_open_addressing_hash_map *map, int32_t key, int32_t value) {
    assert(map != nullptr);
    if (map->cap > 0) {
        size_t index = open_addressing_hash_map_index(key, map->cap);
        for (size_t probes = 0; probes < map->cap; probes++) {
            struct ds_open_addressing_hash_map_slot *slot = &map->slots[index];
            if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_EMPTY) {
                break;
            }
            if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED && slot->key == key) {
                slot->value = value;
                return DS_OK;
            }
            index = (index + 1) % map->cap;
        }
    }

    if (map->cap == 0) {
        size_t new_cap = open_addressing_hash_map_next_capacity(0, open_addressing_hash_map_capacity_limit());
        if (new_cap == 0) {
            return DS_ERR_OVERFLOW;
        }
        enum ds_status st = open_addressing_hash_map_rehash(map, new_cap);
        if (st != DS_OK) {
            return st;
        }
    } else {
        size_t threshold = map->cap - map->cap / 4;
        if (map->len + 1 > threshold) {
            size_t new_cap =
                open_addressing_hash_map_next_capacity(map->cap, open_addressing_hash_map_capacity_limit());
            if (new_cap <= map->cap) {
                return DS_ERR_OVERFLOW;
            }
            enum ds_status st = open_addressing_hash_map_rehash(map, new_cap);
            if (st != DS_OK) {
                return st;
            }
        } else if (map->len + map->tombstones + 1 > threshold) {
            enum ds_status st = open_addressing_hash_map_rehash(map, map->cap);
            if (st != DS_OK) {
                return st;
            }
        }
    }

    size_t index = open_addressing_hash_map_index(key, map->cap);
    size_t insert_index = index;
    bool have_target = false;
    for (size_t probes = 0; probes < map->cap; probes++) {
        struct ds_open_addressing_hash_map_slot *slot = &map->slots[index];
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_EMPTY) {
            if (!have_target) {
                insert_index = index;
                have_target = true;
            }
            break;
        }
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_TOMBSTONE && !have_target) {
            insert_index = index;
            have_target = true;
        }
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED && slot->key == key) {
            slot->value = value;
            return DS_OK;
        }
        index = (index + 1) % map->cap;
    }
    if (!have_target) {
        return DS_ERR_OVERFLOW;
    }

    struct ds_open_addressing_hash_map_slot *target = &map->slots[insert_index];
    bool was_tombstone = target->state == DS_OPEN_ADDRESSING_HASH_MAP_TOMBSTONE;
    target->key = key;
    target->value = value;
    target->state = DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED;
    map->len++;
    if (was_tombstone) {
        map->tombstones--;
    }
    return DS_OK;
}

bool ds_open_addressing_hash_map_get(const struct ds_open_addressing_hash_map *map, int32_t key, int32_t *out) {
    assert(map != nullptr);
    assert(out != nullptr);
    if (map->cap == 0) {
        return false;
    }
    size_t index = open_addressing_hash_map_index(key, map->cap);
    for (size_t probes = 0; probes < map->cap; probes++) {
        const struct ds_open_addressing_hash_map_slot *slot = &map->slots[index];
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_EMPTY) {
            return false;
        }
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED && slot->key == key) {
            *out = slot->value;
            return true;
        }
        index = (index + 1) % map->cap;
    }
    return false;
}

bool ds_open_addressing_hash_map_remove(struct ds_open_addressing_hash_map *map, int32_t key) {
    assert(map != nullptr);
    if (map->cap == 0) {
        return false;
    }
    size_t index = open_addressing_hash_map_index(key, map->cap);
    for (size_t probes = 0; probes < map->cap; probes++) {
        struct ds_open_addressing_hash_map_slot *slot = &map->slots[index];
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_EMPTY) {
            return false;
        }
        if (slot->state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED && slot->key == key) {
            slot->state = DS_OPEN_ADDRESSING_HASH_MAP_TOMBSTONE;
            map->len--;
            map->tombstones++;
            return true;
        }
        index = (index + 1) % map->cap;
    }
    return false;
}
