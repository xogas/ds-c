#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/hash_map.h"
#include "ds-c/status.h"

static size_t hash_int(const void *key, void *ctx) {
    (void)ctx;
    int value = 0;
    memcpy(&value, key, sizeof(value));
    return (size_t)value;
}

static bool equal_int(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return left == right;
}

int main(void) {
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), hash_int, equal_int, nullptr, nullptr);
    int key1 = 1;
    int key2 = 2;
    int key3 = 3;
    int value10 = 10;
    int value20 = 20;
    int value11 = 11;
    bool inserted = false;
    if (ds_hash_map_insert(&map, &key1, &value10, &inserted) != DS_OK ||
        ds_hash_map_insert(&map, &key2, &value20, &inserted) != DS_OK ||
        ds_hash_map_insert(&map, &key1, &value11, &inserted) != DS_OK) {
        ds_hash_map_free(&map);
        return 1;
    }

    int found = 0;
    bool ok = ds_hash_map_find(&map, &key1, &found);
    printf(
        "key1 found=%d value=%d len=%zu buckets=%zu\n",
        (int)ok,
        found,
        ds_hash_map_len(&map),
        ds_hash_map_bucket_count(&map)
    );
    ok = ds_hash_map_find(&map, &key3, &found);
    printf("key3 found=%d\n", (int)ok);
    printf("erase key2=%d\n", (int)ds_hash_map_erase(&map, &key2));
    ds_hash_map_free(&map);
    return 0;
}
