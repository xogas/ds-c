#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/hash_set.h"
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

static bool key_present(const ds_hash_set *set, int key) {
    return ds_hash_set_find(set, &key);
}

TEST(test_init_and_empty) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, nullptr);
    CHECK(set.map.value_size == 0);
    CHECK(ds_hash_set_len(&set) == 0);
    CHECK(ds_hash_set_is_empty(&set));
    CHECK(ds_hash_set_bucket_count(&set) == 0);

    int key = 1;
    CHECK(!ds_hash_set_find(&set, &key));
    CHECK(!ds_hash_set_erase(&set, &key));
    CHECK(ds_hash_set_resize(&set, 0) == DS_OK);
    ds_hash_set_clear(&set);
    CHECK(ds_hash_set_len(&set) == 0);
    ds_hash_set_free(&set);
    CHECK(ds_hash_set_len(&set) == 0);
    CHECK(ds_hash_set_bucket_count(&set) == 0);
    ds_hash_set_free(&set);
}

TEST(test_insert_find_duplicate_erase) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, nullptr);
    int key1 = 1;
    int key2 = 2;
    bool inserted = false;

    CHECK(ds_hash_set_insert(&set, &key1, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_set_insert(&set, &key2, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_set_len(&set) == 2);
    CHECK(key_present(&set, 1));
    CHECK(key_present(&set, 2));

    inserted = true;
    CHECK(ds_hash_set_insert(&set, &key1, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_hash_set_len(&set) == 2);
    CHECK(key_present(&set, 1));

    int missing = 9;
    CHECK(!key_present(&set, 9));
    CHECK(!ds_hash_set_erase(&set, &missing));
    CHECK(ds_hash_set_erase(&set, &key2));
    CHECK(!key_present(&set, 2));
    CHECK(ds_hash_set_len(&set) == 1);
    CHECK(ds_hash_set_erase(&set, &key1));
    CHECK(!key_present(&set, 1));
    CHECK(!ds_hash_set_erase(&set, &key1));
    CHECK(ds_hash_set_len(&set) == 0);
    CHECK(ds_hash_set_is_empty(&set));
    CHECK(ctx.hash_calls > 0);
    CHECK(ctx.equal_calls > 0);
    ds_hash_set_free(&set);
}

TEST(test_collisions_erase_clear) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    hash_ctx ctx = {.modulus = 1};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, &alloc);
    for (int i = 1; i <= 5; i++) {
        bool inserted = false;
        CHECK(ds_hash_set_insert(&set, &i, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_hash_set_len(&set) == 5);
    CHECK(ds_hash_set_bucket_count(&set) == 8);
    CHECK(ctx.equal_calls > 0);

    int key5 = 5;
    int key3 = 3;
    int key1 = 1;
    CHECK(ds_hash_set_erase(&set, &key5));
    CHECK(!key_present(&set, 5));
    CHECK(key_present(&set, 4));
    CHECK(ds_hash_set_erase(&set, &key3));
    CHECK(!key_present(&set, 3));
    CHECK(key_present(&set, 2));
    CHECK(ds_hash_set_erase(&set, &key1));
    CHECK(!key_present(&set, 1));
    CHECK(ds_hash_set_len(&set) == 2);

    size_t bucket_count = ds_hash_set_bucket_count(&set);
    size_t bucket_bytes = bucket_count * sizeof(*set.map.buckets);
    ds_hash_set_clear(&set);
    CHECK(ds_hash_set_len(&set) == 0);
    CHECK(ds_hash_set_bucket_count(&set) == bucket_count);
    CHECK(st.live_bytes == bucket_bytes);
    CHECK(!key_present(&set, 2));
    CHECK(!ds_hash_set_erase(&set, &key1));

    int key4 = 4;
    bool inserted = false;
    CHECK(ds_hash_set_insert(&set, &key4, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(key_present(&set, 4));
    ds_hash_set_free(&set);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_resize_and_growth) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, nullptr);
    for (int i = 1; i <= 20; i++) {
        bool inserted = false;
        CHECK(ds_hash_set_insert(&set, &i, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_hash_set_len(&set) == 20);
    CHECK(ds_hash_set_bucket_count(&set) == 32);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_present(&set, i));
    }

    CHECK(ds_hash_set_resize(&set, 64) == DS_OK);
    CHECK(ds_hash_set_bucket_count(&set) == 64);
    CHECK(ds_hash_set_len(&set) == 20);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_present(&set, i));
    }
    CHECK(ds_hash_set_resize(&set, 5) == DS_OK);
    CHECK(ds_hash_set_bucket_count(&set) == 5);
    for (int i = 1; i <= 20; i++) {
        CHECK(key_present(&set, i));
    }
    CHECK(ds_hash_set_resize(&set, 5) == DS_OK);

    CHECK(ds_hash_set_resize(&set, 0) == DS_OK);
    CHECK(ds_hash_set_len(&set) == 0);
    CHECK(ds_hash_set_bucket_count(&set) == 0);
    CHECK(!key_present(&set, 1));

    int key7 = 7;
    bool inserted = false;
    CHECK(ds_hash_set_insert(&set, &key7, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_set_bucket_count(&set) == 8);
    CHECK(key_present(&set, 7));
    ds_hash_set_free(&set);
}

TEST(test_overflow) {
    hash_ctx ctx = {.modulus = 4};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, nullptr);
    CHECK(ds_hash_set_resize(&set, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_hash_set_bucket_count(&set) == 0);
    CHECK(ds_hash_set_len(&set) == 0);
    ds_hash_set_free(&set);

    ds_hash_set huge;
    ds_hash_set_init(&huge, SIZE_MAX, int_hash, int_equal, &ctx, nullptr);
    int key = 1;
    bool inserted = true;
    CHECK(ds_hash_set_insert(&huge, &key, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_hash_set_len(&huge) == 0);
    CHECK(ds_hash_set_bucket_count(&huge) == 0);
    ds_hash_set_free(&huge);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    hash_ctx ctx = {.modulus = 4};
    ds_hash_set set;
    ds_hash_set_init(&set, sizeof(int), int_hash, int_equal, &ctx, &alloc);

    int key1 = 1;
    bool inserted = false;
    CHECK(ds_hash_set_insert(&set, &key1, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_set_len(&set) == 1);

    int key2 = 2;
    size_t live_before = st.live_bytes;
    inserted = true;
    st.fail_alloc = true;
    CHECK(ds_hash_set_insert(&set, &key2, &inserted) == DS_ERR_NOMEM);
    CHECK(inserted);
    CHECK(ds_hash_set_len(&set) == 1);
    CHECK(ds_hash_set_bucket_count(&set) == 8);
    CHECK(key_present(&set, 1));
    CHECK(!key_present(&set, 2));
    CHECK(st.live_bytes == live_before);
    st.fail_alloc = false;
    CHECK(ds_hash_set_insert(&set, &key2, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_hash_set_len(&set) == 2);

    live_before = st.live_bytes;
    st.fail_alloc = true;
    CHECK(ds_hash_set_resize(&set, 32) == DS_ERR_NOMEM);
    CHECK(ds_hash_set_bucket_count(&set) == 8);
    CHECK(ds_hash_set_len(&set) == 2);
    CHECK(key_present(&set, 1));
    CHECK(st.live_bytes == live_before);
    st.fail_alloc = false;
    CHECK(ds_hash_set_resize(&set, 32) == DS_OK);
    CHECK(ds_hash_set_bucket_count(&set) == 32);
    CHECK(key_present(&set, 2));

    ds_hash_set_free(&set);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

int main(void) {
    test_state ts = {0};
    printf("hash_set tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_find_duplicate_erase);
    RUN_TEST(&ts, test_collisions_erase_clear);
    RUN_TEST(&ts, test_resize_and_growth);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
