#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/hash_map.h"
#include "ds-c/status.h"
#include "test_allocator.h"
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

static bool key_has_value(const ds_hash_map *map, int key, int expected) {
    int value = 0;
    return ds_hash_map_find(map, &key, &value) && value == expected;
}

typedef struct fail_alloc_ctx {
    track_state *st;
    size_t calls;
    size_t fail_at;
} fail_alloc_ctx;

static void *fail_alloc_fn(void *ctx, size_t size) {
    fail_alloc_ctx *fa = ctx;
    fa->calls++;
    if (fa->fail_at != 0 && fa->calls == fa->fail_at) {
        return nullptr;
    }
    return track_alloc(fa->st, size);
}

static void fail_free_fn(void *ctx, void *ptr, size_t size) {
    fail_alloc_ctx *fa = ctx;
    track_free(fa->st, ptr, size);
}

static ds_allocator fail_make_allocator(fail_alloc_ctx *fa) {
    ds_allocator alloc = {
        .ctx = fa,
        .alloc = fail_alloc_fn,
        .realloc = nullptr,
        .free = fail_free_fn,
    };
    return alloc;
}

TEST(test_init_and_empty) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, nullptr);
    CHECK(ds_hash_map_len(&map) == 0);
    CHECK(ds_hash_map_is_empty(&map));
    CHECK(ds_hash_map_bucket_count(&map) == 0);

    int key = 1;
    int out = 77;
    CHECK(!ds_hash_map_find(&map, &key, &out));
    CHECK(out == 77);
    CHECK(!ds_hash_map_erase(&map, &key));
    CHECK(ds_hash_map_resize(&map, 0) == DS_OK);
    CHECK(ds_hash_map_bucket_count(&map) == 0);

    ds_hash_map_clear(&map);
    CHECK(ds_hash_map_len(&map) == 0);
    ds_hash_map_free(&map);
    CHECK(ds_hash_map_len(&map) == 0);
    CHECK(ds_hash_map_bucket_count(&map) == 0);
    ds_hash_map_free(&map);
}

TEST(test_insert_find_replace) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, nullptr);
    int key1 = 1;
    int key2 = 2;
    int value10 = 10;
    int value20 = 20;
    int value11 = 11;
    bool inserted = false;

    CHECK(ds_hash_map_insert(&map, &key1, &value10, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 1);
    CHECK(ds_hash_map_insert(&map, &key2, &value20, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 2);
    CHECK(key_has_value(&map, 1, 10));
    CHECK(key_has_value(&map, 2, 20));

    inserted = true;
    CHECK(ds_hash_map_insert(&map, &key1, &value11, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_hash_map_len(&map) == 2);
    CHECK(key_has_value(&map, 1, 11));
    CHECK(key_has_value(&map, 2, 20));

    int out = 99;
    int missing = 3;
    CHECK(!ds_hash_map_find(&map, &missing, &out));
    CHECK(out == 99);
    CHECK(!ds_hash_map_erase(&map, &missing));

    key1 = 999;
    value11 = 999;
    CHECK(key_has_value(&map, 1, 11));
    CHECK(ctx.hash_calls > 0);
    CHECK(ctx.equal_calls > 0);
    ds_hash_map_free(&map);
}

TEST(test_collisions_erase_clear) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    hash_ctx ctx = {.modulus = 1};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, &alloc);
    for (int i = 1; i <= 5; i++) {
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_hash_map_len(&map) == 5);
    CHECK(ds_hash_map_bucket_count(&map) == 8);
    CHECK(ctx.equal_calls > 0);

    int key5 = 5;
    int key3 = 3;
    int key1 = 1;
    CHECK(ds_hash_map_erase(&map, &key5));
    CHECK(!key_has_value(&map, 5, 50));
    CHECK(key_has_value(&map, 4, 40));
    CHECK(ds_hash_map_erase(&map, &key3));
    CHECK(!key_has_value(&map, 3, 30));
    CHECK(key_has_value(&map, 2, 20));
    CHECK(ds_hash_map_erase(&map, &key1));
    CHECK(!key_has_value(&map, 1, 10));
    CHECK(ds_hash_map_len(&map) == 2);
    CHECK(key_has_value(&map, 2, 20));
    CHECK(key_has_value(&map, 4, 40));
    CHECK(!ds_hash_map_erase(&map, &key1));

    int value30 = 30;
    bool inserted = false;
    CHECK(ds_hash_map_insert(&map, &key3, &value30, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(key_has_value(&map, 3, 30));
    CHECK(ds_hash_map_len(&map) == 3);

    size_t bucket_count = ds_hash_map_bucket_count(&map);
    size_t bucket_bytes = bucket_count * sizeof(*map.buckets);
    ds_hash_map_clear(&map);
    CHECK(ds_hash_map_len(&map) == 0);
    CHECK(ds_hash_map_is_empty(&map));
    CHECK(ds_hash_map_bucket_count(&map) == bucket_count);
    CHECK(st.live_bytes == bucket_bytes);
    CHECK(!key_has_value(&map, 2, 20));
    CHECK(!ds_hash_map_erase(&map, &key3));

    int key4 = 4;
    int value44 = 44;
    CHECK(ds_hash_map_insert(&map, &key4, &value44, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(key_has_value(&map, 4, 44));
    CHECK(ds_hash_map_len(&map) == 1);
    ds_hash_map_free(&map);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_resize_and_growth) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, nullptr);
    for (int i = 1; i <= 20; i++) {
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_hash_map_len(&map) == 20);
    CHECK(ds_hash_map_bucket_count(&map) == 32);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_has_value(&map, i, i * 10));
    }

    CHECK(ds_hash_map_resize(&map, 64) == DS_OK);
    CHECK(ds_hash_map_bucket_count(&map) == 64);
    CHECK(ds_hash_map_len(&map) == 20);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_has_value(&map, i, i * 10));
    }

    CHECK(ds_hash_map_resize(&map, 5) == DS_OK);
    CHECK(ds_hash_map_bucket_count(&map) == 5);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_has_value(&map, i, i * 10));
    }
    CHECK(ds_hash_map_resize(&map, 5) == DS_OK);
    CHECK(ds_hash_map_bucket_count(&map) == 5);

    int key21 = 21;
    int value210 = 210;
    bool inserted = false;
    CHECK(ds_hash_map_insert(&map, &key21, &value210, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_bucket_count(&map) == 40);
    CHECK(key_has_value(&map, 21, 210));

    CHECK(ds_hash_map_resize(&map, 0) == DS_OK);
    CHECK(ds_hash_map_len(&map) == 0);
    CHECK(ds_hash_map_bucket_count(&map) == 0);
    CHECK(!key_has_value(&map, 1, 10));

    int key7 = 7;
    int value70 = 70;
    CHECK(ds_hash_map_insert(&map, &key7, &value70, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_bucket_count(&map) == 8);
    CHECK(key_has_value(&map, 7, 70));
    ds_hash_map_free(&map);
}

TEST(test_zero_size_values) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), 0, int_hash, int_equal, &ctx, nullptr);
    int key = 1;
    bool inserted = false;
    CHECK(ds_hash_map_insert(&map, &key, nullptr, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 1);
    inserted = true;
    CHECK(ds_hash_map_insert(&map, &key, nullptr, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_hash_map_find(&map, &key, nullptr));
    int missing = 2;
    CHECK(!ds_hash_map_find(&map, &missing, nullptr));
    CHECK(ds_hash_map_erase(&map, &key));
    CHECK(!ds_hash_map_erase(&map, &key));
    CHECK(ds_hash_map_is_empty(&map));
    ds_hash_map_free(&map);
}

TEST(test_overflow) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, nullptr);
    CHECK(ds_hash_map_resize(&map, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_hash_map_bucket_count(&map) == 0);
    CHECK(ds_hash_map_len(&map) == 0);
    ds_hash_map_free(&map);

    ds_hash_map huge;
    ds_hash_map_init(&huge, SIZE_MAX, sizeof(int), int_hash, int_equal, &ctx, nullptr);
    int key = 1;
    int value = 10;
    bool inserted = true;
    CHECK(ds_hash_map_insert(&huge, &key, &value, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&huge) == 0);
    CHECK(ds_hash_map_bucket_count(&huge) == 0);
    ds_hash_map_free(&huge);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    fail_alloc_ctx fa = {.st = &st};
    ds_allocator alloc = fail_make_allocator(&fa);
    hash_ctx ctx = {.modulus = 4};
    ds_hash_map map;
    ds_hash_map_init(&map, sizeof(int), sizeof(int), int_hash, int_equal, &ctx, &alloc);

    int key1 = 1;
    int value10 = 10;
    bool inserted = false;
    CHECK(ds_hash_map_insert(&map, &key1, &value10, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_bucket_count(&map) == 8);

    int key2 = 2;
    int value20 = 20;
    size_t live_before = st.live_bytes;
    inserted = true;
    fa.fail_at = fa.calls + 1;
    CHECK(ds_hash_map_insert(&map, &key2, &value20, &inserted) == DS_ERR_NOMEM);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 1);
    CHECK(ds_hash_map_bucket_count(&map) == 8);
    CHECK(key_has_value(&map, 1, 10));
    CHECK(!key_has_value(&map, 2, 20));
    CHECK(st.live_bytes == live_before);

    fa.fail_at = 0;
    CHECK(ds_hash_map_insert(&map, &key2, &value20, &inserted) == DS_OK);
    CHECK(inserted);
    for (int i = 3; i <= 8; i++) {
        int value = i * 10;
        CHECK(ds_hash_map_insert(&map, &i, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_hash_map_len(&map) == 8);
    CHECK(ds_hash_map_bucket_count(&map) == 8);

    int key9 = 9;
    int value90 = 90;
    live_before = st.live_bytes;
    inserted = true;
    fa.fail_at = fa.calls + 2;
    CHECK(ds_hash_map_insert(&map, &key9, &value90, &inserted) == DS_ERR_NOMEM);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 8);
    CHECK(ds_hash_map_bucket_count(&map) == 8);
    CHECK(!key_has_value(&map, 9, 90));
    for (int i = 1; i <= 8; i++) {
        CHECK(key_has_value(&map, i, i * 10));
    }
    CHECK(st.live_bytes == live_before);

    fa.fail_at = 0;
    CHECK(ds_hash_map_insert(&map, &key9, &value90, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_map_len(&map) == 9);
    CHECK(ds_hash_map_bucket_count(&map) == 16);
    CHECK(key_has_value(&map, 9, 90));

    live_before = st.live_bytes;
    fa.fail_at = fa.calls + 1;
    CHECK(ds_hash_map_resize(&map, 32) == DS_ERR_NOMEM);
    CHECK(ds_hash_map_len(&map) == 9);
    CHECK(ds_hash_map_bucket_count(&map) == 16);
    CHECK(key_has_value(&map, 1, 10));
    CHECK(st.live_bytes == live_before);
    fa.fail_at = 0;
    CHECK(ds_hash_map_resize(&map, 32) == DS_OK);
    CHECK(ds_hash_map_bucket_count(&map) == 32);
    CHECK(key_has_value(&map, 9, 90));

    ds_hash_map_free(&map);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

int main(void) {
    test_state ts = {0};
    printf("hash_map tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_find_replace);
    RUN_TEST(&ts, test_collisions_erase_clear);
    RUN_TEST(&ts, test_resize_and_growth);
    RUN_TEST(&ts, test_zero_size_values);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
