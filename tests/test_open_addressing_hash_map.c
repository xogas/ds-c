#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/open_addressing_hash_map.h"
#include "ds-c/status.h"
#include "test.h"

static bool open_map_valid(const struct ds_open_addressing_hash_map *map) {
    if (map->cap == 0) {
        return map->slots == nullptr && map->len == 0 && map->tombstones == 0;
    }
    if (map->slots == nullptr) {
        return false;
    }
    size_t occupied = 0;
    size_t tombstones = 0;
    for (size_t i = 0; i < map->cap; i++) {
        switch (map->slots[i].state) {
            case DS_OPEN_ADDRESSING_HASH_MAP_EMPTY:
                break;
            case DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED:
                occupied++;
                break;
            case DS_OPEN_ADDRESSING_HASH_MAP_TOMBSTONE:
                tombstones++;
                break;
            default:
                return false;
        }
    }
    if (occupied != map->len || tombstones != map->tombstones) {
        return false;
    }
    if (map->len + map->tombstones > map->cap) {
        return false;
    }
    for (size_t i = 0; i < map->cap; i++) {
        if (map->slots[i].state != DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED) {
            continue;
        }
        for (size_t j = i + 1; j < map->cap; j++) {
            if (map->slots[j].state == DS_OPEN_ADDRESSING_HASH_MAP_OCCUPIED && map->slots[j].key == map->slots[i].key) {
                return false;
            }
        }
    }
    return true;
}

TEST(test_init_and_empty) {
    struct ds_open_addressing_hash_map map;
    ds_open_addressing_hash_map_init(&map);
    TEST_ASSERT(map.slots == nullptr);
    TEST_ASSERT(map.cap == 0);
    TEST_ASSERT(map.len == 0);
    TEST_ASSERT(map.tombstones == 0);

    int32_t out = -1;
    TEST_ASSERT(!ds_open_addressing_hash_map_get(&map, 1, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!ds_open_addressing_hash_map_remove(&map, 1));

    ds_open_addressing_hash_map_clear(&map);
    TEST_ASSERT(map.len == 0);
    ds_open_addressing_hash_map_free(&map);
    TEST_ASSERT(map.slots == nullptr);
    TEST_ASSERT(map.cap == 0);
    TEST_ASSERT(map.len == 0);
    TEST_ASSERT(map.tombstones == 0);
    ds_open_addressing_hash_map_free(&map);
}

TEST(test_set_get_replace_remove) {
    struct ds_open_addressing_hash_map map;
    ds_open_addressing_hash_map_init(&map);

    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, 1, 10) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, 2, 20) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, 0, 30) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, -1, 40) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, INT32_MIN, 50) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, INT32_MAX, 60) == DS_OK);
    TEST_ASSERT(map.len == 6);
    TEST_ASSERT(map.cap == 8);
    TEST_ASSERT(open_map_valid(&map));

    int32_t out = 0;
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, 1, &out));
    TEST_ASSERT(out == 10);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, 2, &out));
    TEST_ASSERT(out == 20);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, 0, &out));
    TEST_ASSERT(out == 30);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, -1, &out));
    TEST_ASSERT(out == 40);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, INT32_MIN, &out));
    TEST_ASSERT(out == 50);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, INT32_MAX, &out));
    TEST_ASSERT(out == 60);
    TEST_ASSERT(!ds_open_addressing_hash_map_get(&map, 99, &out));

    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, 1, 11) == DS_OK);
    TEST_ASSERT(map.len == 6);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, 1, &out));
    TEST_ASSERT(out == 11);

    TEST_ASSERT(ds_open_addressing_hash_map_remove(&map, 2));
    TEST_ASSERT(map.len == 5);
    TEST_ASSERT(map.tombstones == 1);
    TEST_ASSERT(!ds_open_addressing_hash_map_get(&map, 2, &out));
    TEST_ASSERT(!ds_open_addressing_hash_map_remove(&map, 2));
    TEST_ASSERT(ds_open_addressing_hash_map_remove(&map, INT32_MIN));
    TEST_ASSERT(map.len == 4);
    TEST_ASSERT(open_map_valid(&map));

    size_t cap_before = map.cap;
    ds_open_addressing_hash_map_clear(&map);
    TEST_ASSERT(map.len == 0);
    TEST_ASSERT(map.tombstones == 0);
    TEST_ASSERT(map.cap == cap_before);
    TEST_ASSERT(open_map_valid(&map));
    TEST_ASSERT(ds_open_addressing_hash_map_set(&map, 7, 70) == DS_OK);
    TEST_ASSERT(ds_open_addressing_hash_map_get(&map, 7, &out));
    TEST_ASSERT(out == 70);
    TEST_ASSERT(open_map_valid(&map));
    ds_open_addressing_hash_map_free(&map);
}

TEST(test_growth_and_tombstones) {
    struct ds_open_addressing_hash_map map;
    ds_open_addressing_hash_map_init(&map);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_open_addressing_hash_map_set(&map, i, i * 3) == DS_OK);
    }
    TEST_ASSERT(map.len == 100);
    TEST_ASSERT(map.cap >= 100);
    TEST_ASSERT(open_map_valid(&map));

    int32_t out = 0;
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_open_addressing_hash_map_get(&map, i, &out));
        TEST_ASSERT(out == i * 3);
    }
    for (int32_t i = 0; i < 100; i += 2) {
        TEST_ASSERT(ds_open_addressing_hash_map_remove(&map, i));
    }
    TEST_ASSERT(map.len == 50);
    TEST_ASSERT(map.tombstones == 50);
    TEST_ASSERT(open_map_valid(&map));
    for (int32_t i = 0; i < 100; i++) {
        bool found = ds_open_addressing_hash_map_get(&map, i, &out);
        TEST_ASSERT(found == (i % 2 != 0));
        if (found) {
            TEST_ASSERT(out == i * 3);
        }
    }

    for (int32_t i = 0; i < 100; i += 2) {
        TEST_ASSERT(ds_open_addressing_hash_map_set(&map, i, i + 1000) == DS_OK);
    }
    TEST_ASSERT(map.len == 100);
    TEST_ASSERT(map.tombstones == 0);
    TEST_ASSERT(open_map_valid(&map));
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_open_addressing_hash_map_get(&map, i, &out));
        TEST_ASSERT(out == (i % 2 == 0 ? i + 1000 : i * 3));
    }
    ds_open_addressing_hash_map_free(&map);
}

int main(void) {
    struct test_state state = { 0 };
    printf("open_addressing_hash_map tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_get_replace_remove);
    RUN_TEST(&state, test_growth_and_tombstones);
    TEST_SUMMARY(&state);
}
