#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "datastruct/open_hash_map.h"
#include "datastruct/status.h"

static size_t int_hash(const void *key, void *ctx) {
    (void)ctx;
    int value = 0;
    memcpy(&value, key, sizeof(value));
    return (size_t)value;
}

static bool int_equal(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return left == right;
}

int main(void) {
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, nullptr);

    for (int key = 1; key <= 5; key++) {
        int value = key * 10;
        bool inserted = false;
        if (ds_open_hash_map_insert(&map, &key, &value, &inserted) != DS_OK) {
            ds_open_hash_map_free(&map);
            return 1;
        }
        printf("insert key=%d value=%d new=%d\n", key, value, (int)inserted);
    }

    int key = 2;
    int value = 25;
    if (ds_open_hash_map_insert(&map, &key, &value, nullptr) != DS_OK) {
        ds_open_hash_map_free(&map);
        return 1;
    }
    int found = 0;
    bool ok = ds_open_hash_map_find(&map, &key, &found);
    printf("find key=2 found=%d value=%d\n", (int)ok, found);
    int erase_key = 1;
    printf("erase key=1 removed=%d\n", (int)ds_open_hash_map_erase(&map, &erase_key));
    printf(
        "len=%zu capacity=%zu tombstones=%zu\n",
        ds_open_hash_map_len(&map),
        ds_open_hash_map_capacity(&map),
        map.tombstones
    );

    ds_open_hash_map_free(&map);
    return 0;
}
