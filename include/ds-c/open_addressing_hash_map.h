#ifndef DS_C_OPEN_ADDRESSING_HASH_MAP_H
#define DS_C_OPEN_ADDRESSING_HASH_MAP_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

enum ds_open_addressing_hash_map_slot_state {
    DS_OPEN_ADDRESSING_HASH_MAP_EMPTY,
    DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED,
    DS_OPEN_ADDRESSING_HASH_MAP_TOMBSTONE,
};

/*
 * Invariants:
 *   slots is nullptr when cap == 0; otherwise it points to cap slots.
 *   Each slot is EMPTY, OCCUPIED, or TOMBSTONE.
 *   len is the number of OCCUPIED slots; tombstones is the number of TOMBSTONE
 *   slots; len + tombstones <= cap.
 *   OCCUPIED keys are unique.
 *   For an OCCUPIED slot at index i, probing from hash(key) % cap forward
 *   cyclically reaches i before any EMPTY slot.
 */
struct ds_open_addressing_hash_map_slot {
    int32_t key;
    int32_t value;
    enum ds_open_addressing_hash_map_slot_state state;
};

struct ds_open_addressing_hash_map {
    struct ds_open_addressing_hash_map_slot *slots;
    size_t cap;
    size_t len;
    size_t tombstones;
};

void ds_open_addressing_hash_map_init(struct ds_open_addressing_hash_map *map);

void ds_open_addressing_hash_map_free(struct ds_open_addressing_hash_map *map);

void ds_open_addressing_hash_map_clear(struct ds_open_addressing_hash_map *map);

enum ds_status ds_open_addressing_hash_map_set(struct ds_open_addressing_hash_map *map, int32_t key, int32_t value);

bool ds_open_addressing_hash_map_get(const struct ds_open_addressing_hash_map *map, int32_t key, int32_t *out);

bool ds_open_addressing_hash_map_remove(struct ds_open_addressing_hash_map *map, int32_t key);

#endif /* DS_C_OPEN_ADDRESSING_HASH_MAP_H */
