#ifndef DS_C_CHAINING_HASH_MAP_H
#define DS_C_CHAINING_HASH_MAP_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   buckets is nullptr when bucket_count == 0; otherwise it points to
 *   bucket_count bucket heads.
 *   Each entry is a node in exactly one bucket; keys are unique.
 *   len is the number of entries.
 */
struct ds_chaining_hash_map_node {
    int32_t key;
    int32_t value;
    struct ds_chaining_hash_map_node *next;
};

struct ds_chaining_hash_map {
    struct ds_chaining_hash_map_node **buckets;
    size_t bucket_count;
    size_t len;
};

void ds_chaining_hash_map_init(struct ds_chaining_hash_map *map);

void ds_chaining_hash_map_free(struct ds_chaining_hash_map *map);

void ds_chaining_hash_map_clear(struct ds_chaining_hash_map *map);

enum ds_status ds_chaining_hash_map_set(struct ds_chaining_hash_map *map, int32_t key, int32_t value);

bool ds_chaining_hash_map_get(const struct ds_chaining_hash_map *map, int32_t key, int32_t *out);

bool ds_chaining_hash_map_remove(struct ds_chaining_hash_map *map, int32_t key);

#endif /* DS_C_CHAINING_HASH_MAP_H */
