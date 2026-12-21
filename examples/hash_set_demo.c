#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/hash_set.h"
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
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), hash_int, equal_int, nullptr, nullptr);
    int key1 = 1;
    int key2 = 2;
    int key3 = 3;
    bool inserted = false;
    if (ds_hash_set_insert(&set, &key1, &inserted) != DS_OK ||
        ds_hash_set_insert(&set, &key2, &inserted) != DS_OK) {
        ds_hash_set_free(&set);
        return 1;
    }
    inserted = false;
    if (ds_hash_set_insert(&set, &key1, &inserted) != DS_OK) {
        ds_hash_set_free(&set);
        return 1;
    }
    printf("len=%zu buckets=%zu\n", ds_hash_set_len(&set), ds_hash_set_bucket_count(&set));
    printf(
        "key1=%d duplicate_inserted=%d key3=%d\n",
        (int)ds_hash_set_find(&set, &key1),
        (int)inserted,
        (int)ds_hash_set_find(&set, &key3)
    );
    printf("erase key2=%d\n", (int)ds_hash_set_erase(&set, &key2));
    ds_hash_set_free(&set);
    return 0;
}
