#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds/open_hash_map.h"
#include "status.h"
#include "test_common.h"

typedef struct hash_ctx {
    size_t hash_calls;
    size_t equal_calls;
    size_t modulus;
} hash_ctx;

static size_t int_hash(const void *key, void *ctx) {
    hash_ctx *hc = ctx;
    int value = 0;
    memcpy(&value, key, sizeof(value));
    hc->hash_calls++;
    return ((size_t)value) % hc->modulus;
}

static bool int_equal(const void *lhs, const void *rhs, void *ctx) {
    hash_ctx *hc = ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    hc->equal_calls++;
    return left == right;
}

typedef struct aligned_ctx {
    bool key_misaligned;
} aligned_ctx;

static size_t aligned_hash(const void *key, void *ctx) {
    (void)ctx;
    test_aligned_int value = { 0 };
    memcpy(&value, key, sizeof(value));
    return (size_t)value.value;
}

static bool aligned_equal(const void *lhs, const void *rhs, void *ctx) {
    aligned_ctx *aligned = ctx;
    if ((uintptr_t)lhs % alignof(test_aligned_int) != 0) {
        aligned->key_misaligned = true;
    }
    if ((uintptr_t)rhs % alignof(test_aligned_int) != 0) {
        aligned->key_misaligned = true;
    }
    test_aligned_int left = { 0 };
    test_aligned_int right = { 0 };
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return left.value == right.value;
}

TEST(test_aligned_layout) {
    aligned_ctx ctx = { 0 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(test_aligned_int), sizeof(test_aligned_int), aligned_hash, aligned_equal, &ctx);
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        test_aligned_int value = { .value = i * 10 };
        bool inserted = false;
        CHECK(ds_open_hash_map_insert(&map, &key, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        test_aligned_int out = { .value = -1 };
        CHECK(ds_open_hash_map_find(&map, &key, &out));
        CHECK(out.value == i * 10);
    }
    CHECK(!ctx.key_misaligned);
    ds_open_hash_map_free(&map);
}

static bool key_has_value(const ds_open_hash_map *map, int key, int expected) {
    int value = 0;
    return ds_open_hash_map_find(map, &key, &value) && value == expected;
}

TEST(test_init_and_empty) {
    hash_ctx ctx = { .modulus = 4 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx);
    CHECK(ds_open_hash_map_len(&map) == 0);
    CHECK(ds_open_hash_map_is_empty(&map));
    CHECK(ds_open_hash_map_capacity(&map) == 0);
    CHECK(map.tombstones == 0);

    int key = 1;
    int out = 77;
    CHECK(!ds_open_hash_map_find(&map, &key, &out));
    CHECK(out == 77);
    CHECK(!ds_open_hash_map_erase(&map, &key));

    ds_open_hash_map_clear(&map);
    CHECK(ds_open_hash_map_len(&map) == 0);
    CHECK(ds_open_hash_map_is_empty(&map));
    ds_open_hash_map_free(&map);
    CHECK(ds_open_hash_map_len(&map) == 0);
    CHECK(ds_open_hash_map_capacity(&map) == 0);
    ds_open_hash_map_free(&map);
}

TEST(test_insert_find_replace) {
    hash_ctx ctx = { .modulus = 4 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx);
    int key1 = 1;
    int key2 = 2;
    int value10 = 10;
    int value20 = 20;
    int value11 = 11;
    bool inserted = false;

    CHECK(ds_open_hash_map_insert(&map, &key1, &value10, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&map) == 1);
    CHECK(ds_open_hash_map_capacity(&map) == 8);
    CHECK(ds_open_hash_map_insert(&map, &key2, &value20, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&map) == 2);
    CHECK(key_has_value(&map, 1, 10));
    CHECK(key_has_value(&map, 2, 20));

    inserted = true;
    CHECK(ds_open_hash_map_insert(&map, &key1, &value11, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_open_hash_map_len(&map) == 2);
    CHECK(key_has_value(&map, 1, 11));
    CHECK(key_has_value(&map, 2, 20));

    key1 = 999;
    value11 = 999;
    CHECK(key_has_value(&map, 1, 11));

    int missing = 3;
    int out = 99;
    CHECK(!ds_open_hash_map_find(&map, &missing, &out));
    CHECK(out == 99);
    CHECK(!ds_open_hash_map_erase(&map, &missing));
    CHECK(ctx.hash_calls > 0);
    CHECK(ctx.equal_calls > 0);
    ds_open_hash_map_free(&map);
}

TEST(test_collisions_erase_clear) {
    hash_ctx ctx = { .modulus = 1 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx);
    for (int i = 1; i <= 5; i++) {
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_open_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_open_hash_map_len(&map) == 5);
    CHECK(ds_open_hash_map_capacity(&map) == 8);
    CHECK(ctx.equal_calls > 0);

    int key5 = 5;
    int key3 = 3;
    int key1 = 1;
    CHECK(ds_open_hash_map_erase(&map, &key5));
    CHECK(!key_has_value(&map, 5, 50));
    CHECK(key_has_value(&map, 4, 40));
    CHECK(ds_open_hash_map_erase(&map, &key3));
    CHECK(!key_has_value(&map, 3, 30));
    CHECK(key_has_value(&map, 2, 20));
    CHECK(ds_open_hash_map_erase(&map, &key1));
    CHECK(!key_has_value(&map, 1, 10));
    CHECK(ds_open_hash_map_len(&map) == 2);
    CHECK(map.tombstones == 3);
    CHECK(key_has_value(&map, 2, 20));
    CHECK(key_has_value(&map, 4, 40));
    CHECK(!ds_open_hash_map_erase(&map, &key1));

    int value30 = 30;
    bool inserted = false;
    CHECK(ds_open_hash_map_insert(&map, &key3, &value30, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(key_has_value(&map, 3, 30));
    CHECK(ds_open_hash_map_len(&map) == 3);
    CHECK(map.tombstones == 2);

    size_t capacity = ds_open_hash_map_capacity(&map);
    ds_open_hash_map_clear(&map);
    CHECK(ds_open_hash_map_len(&map) == 0);
    CHECK(ds_open_hash_map_is_empty(&map));
    CHECK(ds_open_hash_map_capacity(&map) == capacity);
    CHECK(map.tombstones == 0);
    CHECK(!key_has_value(&map, 2, 20));
    CHECK(!ds_open_hash_map_erase(&map, &key3));

    int key4 = 4;
    int value44 = 44;
    CHECK(ds_open_hash_map_insert(&map, &key4, &value44, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(key_has_value(&map, 4, 44));
    CHECK(ds_open_hash_map_len(&map) == 1);

    int key6 = 6;
    int value60 = 60;
    CHECK(ds_open_hash_map_insert(&map, &key6, &value60, nullptr) == DS_OK);
    CHECK(key_has_value(&map, 6, 60));
    ds_open_hash_map_free(&map);
}

TEST(test_growth) {
    hash_ctx ctx = { .modulus = 4 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx);
    for (int i = 1; i <= 20; i++) {
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_open_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_open_hash_map_len(&map) == 20);
    CHECK(ds_open_hash_map_capacity(&map) == 32);
    CHECK(map.tombstones == 0);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_has_value(&map, i, i * 10));
    }
    ds_open_hash_map_free(&map);
}

TEST(test_tombstone_cleanup) {
    hash_ctx ctx = { .modulus = 1 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx);
    for (int i = 1; i <= 6; i++) {
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_open_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    for (int i = 1; i <= 4; i++) {
        CHECK(ds_open_hash_map_erase(&map, &i));
    }
    CHECK(ds_open_hash_map_len(&map) == 2);
    CHECK(ds_open_hash_map_capacity(&map) == 8);
    CHECK(map.tombstones == 4);

    int key = 100;
    int value = 1000;
    bool inserted = false;
    CHECK(ds_open_hash_map_insert(&map, &key, &value, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&map) == 3);
    CHECK(ds_open_hash_map_capacity(&map) == 8);
    CHECK(map.tombstones == 0);
    CHECK(key_has_value(&map, 5, 50));
    CHECK(key_has_value(&map, 6, 60));
    CHECK(key_has_value(&map, 100, 1000));
    for (int i = 1; i <= 4; i++) {
        int removed = 0;
        CHECK(!ds_open_hash_map_find(&map, &i, &removed));
    }
    ds_open_hash_map_free(&map);
}

TEST(test_zero_size_values) {
    hash_ctx ctx = { .modulus = 4 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, sizeof(int), 0, int_hash, int_equal, &ctx);
    int key1 = 1;
    int key2 = 2;
    bool inserted = false;

    CHECK(ds_open_hash_map_insert(&map, &key1, nullptr, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&map) == 1);
    CHECK(ds_open_hash_map_find(&map, &key1, nullptr));
    CHECK(!ds_open_hash_map_find(&map, &key2, nullptr));

    inserted = true;
    CHECK(ds_open_hash_map_insert(&map, &key1, nullptr, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_open_hash_map_len(&map) == 1);

    CHECK(ds_open_hash_map_insert(&map, &key2, nullptr, nullptr) == DS_OK);
    CHECK(ds_open_hash_map_len(&map) == 2);
    CHECK(ds_open_hash_map_erase(&map, &key1));
    CHECK(!ds_open_hash_map_find(&map, &key1, nullptr));
    CHECK(ds_open_hash_map_find(&map, &key2, nullptr));
    ds_open_hash_map_free(&map);
}

TEST(test_overflow) {
    hash_ctx ctx = { .modulus = 1 };
    ds_open_hash_map map;
    ds_open_hash_map_init(&map, SIZE_MAX, 0, int_hash, int_equal, &ctx);
    int key = 1;
    bool inserted = true;
    CHECK(ds_open_hash_map_insert(&map, &key, nullptr, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&map) == 0);
    CHECK(ctx.hash_calls == 0);
    ds_open_hash_map_free(&map);

    hash_ctx ctx2 = { .modulus = 1 };
    ds_open_hash_map value_map;
    ds_open_hash_map_init(&value_map, sizeof(int), SIZE_MAX, int_hash, int_equal, &ctx2);
    inserted = true;
    int value = 0;
    CHECK(ds_open_hash_map_insert(&value_map, &key, &value, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_open_hash_map_len(&value_map) == 0);
    CHECK(ctx2.hash_calls == 0);
    ds_open_hash_map_free(&value_map);
}

int main(void) {
    test_state ts = { 0 };
    printf("open_hash_map tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_find_replace);
    RUN_TEST(&ts, test_collisions_erase_clear);
    RUN_TEST(&ts, test_growth);
    RUN_TEST(&ts, test_tombstone_cleanup);
    RUN_TEST(&ts, test_zero_size_values);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_aligned_layout);
    TEST_SUMMARY(&ts);
}
