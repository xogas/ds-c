#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds/bplus_tree.h"
#include "status.h"
#include "test_common.h"

enum {
    COLLECT_MAX = 1024,
    RANDOM_N = 256,
    RANDOM_STEPS = 4000,
    CHECK_EVERY = 100,
};

struct collect {
    int keys[COLLECT_MAX];
    int values[COLLECT_MAX];
    size_t count;
    size_t stop_after;
    bool stop_early;
    bool saw_null_value;
};

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int a = *(const int *)lhs;
    int b = *(const int *)rhs;
    return (a > b) - (a < b);
}

typedef struct aligned_key_ctx {
    bool key_misaligned;
} aligned_key_ctx;

static int aligned_key_compare(const void *lhs, const void *rhs, void *ctx) {
    aligned_key_ctx *aligned = ctx;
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
    return (left.value > right.value) - (left.value < right.value);
}

typedef struct aligned_value_ctx {
    bool value_misaligned;
} aligned_value_ctx;

static bool aligned_value_visit(const void *key, const void *value, void *ctx) {
    (void)key;
    aligned_value_ctx *aligned = ctx;
    if (value == nullptr || (uintptr_t)value % alignof(test_aligned_int) != 0) {
        aligned->value_misaligned = true;
    }
    return true;
}

TEST(test_aligned_keys) {
    aligned_key_ctx ctx = { 0 };
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(test_aligned_int), sizeof(int), 2, aligned_key_compare, &ctx);
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        int value = i * 10;
        bool inserted = false;
        CHECK(ds_bplus_tree_insert(&tree, &key, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(!ctx.key_misaligned);
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        int out = -1;
        CHECK(ds_bplus_tree_find(&tree, &key, &out));
        CHECK(out == i * 10);
    }
    ds_bplus_tree_free(&tree);
}

TEST(test_aligned_values) {
    aligned_value_ctx ctx = { 0 };
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(test_aligned_int), 3, int_compare, nullptr);
    for (int i = 0; i < 64; i++) {
        int key = i;
        test_aligned_int value = { .value = i * 10 };
        bool inserted = false;
        CHECK(ds_bplus_tree_insert(&tree, &key, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_bplus_tree_for_each(&tree, aligned_value_visit, &ctx));
    CHECK(!ctx.value_misaligned);
    for (int i = 0; i < 64; i++) {
        int key = i;
        test_aligned_int out = { .value = -1 };
        CHECK(ds_bplus_tree_find(&tree, &key, &out));
        CHECK(out.value == i * 10);
    }
    ds_bplus_tree_free(&tree);
}

static bool collect_visit(const void *key, const void *value, void *ctx) {
    struct collect *collect = ctx;
    if (collect->count < COLLECT_MAX) {
        collect->keys[collect->count] = *(const int *)key;
        if (value != nullptr) {
            collect->values[collect->count] = *(const int *)value;
        } else {
            collect->saw_null_value = true;
        }
        collect->count++;
    }
    if (collect->stop_early && collect->count >= collect->stop_after) {
        return false;
    }
    return true;
}

static void collect_reset(struct collect *collect) {
    collect->count = 0;
    collect->stop_after = 0;
    collect->stop_early = false;
    collect->saw_null_value = false;
}

TEST(test_init_and_empty) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), 2, int_compare, nullptr);
    CHECK(ds_bplus_tree_len(&tree) == 0);
    CHECK(ds_bplus_tree_is_empty(&tree));

    int key = 1;
    int value = -1;
    CHECK(!ds_bplus_tree_find(&tree, &key, &value));
    CHECK(value == -1);
    CHECK(!ds_bplus_tree_erase(&tree, &key));

    struct collect collect = { 0 };
    CHECK(ds_bplus_tree_for_each(&tree, collect_visit, &collect));
    CHECK(collect.count == 0);
    collect_reset(&collect);
    CHECK(ds_bplus_tree_for_each_range(&tree, nullptr, nullptr, collect_visit, &collect));
    CHECK(collect.count == 0);

    ds_bplus_tree_clear(&tree);
    CHECK(ds_bplus_tree_len(&tree) == 0);
    ds_bplus_tree_free(&tree);
    CHECK(ds_bplus_tree_len(&tree) == 0);
    ds_bplus_tree_free(&tree);
}

TEST(test_insert_replace_find_erase) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), 2, int_compare, nullptr);
    int keys[] = { 5, 1, 4, 2, 3 };
    int values[] = { 50, 10, 40, 20, 30 };

    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        bool inserted = false;
        CHECK(ds_bplus_tree_insert(&tree, &keys[i], &values[i], &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_bplus_tree_len(&tree) == 5);
    CHECK(!ds_bplus_tree_is_empty(&tree));

    int out = 0;
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        CHECK(ds_bplus_tree_find(&tree, &keys[i], &out));
        CHECK(out == values[i]);
    }
    int missing = 99;
    out = -123;
    CHECK(!ds_bplus_tree_find(&tree, &missing, &out));
    CHECK(out == -123);

    int replacement = 400;
    bool inserted = true;
    CHECK(ds_bplus_tree_insert(&tree, &keys[2], &replacement, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_bplus_tree_len(&tree) == 5);
    CHECK(ds_bplus_tree_find(&tree, &keys[2], &out));
    CHECK(out == replacement);

    int extra_key = 6;
    int extra_value = 60;
    CHECK(ds_bplus_tree_insert(&tree, &extra_key, &extra_value, nullptr) == DS_OK);
    CHECK(ds_bplus_tree_len(&tree) == 6);
    CHECK(ds_bplus_tree_erase(&tree, &keys[2]));
    CHECK(!ds_bplus_tree_find(&tree, &keys[2], &out));
    CHECK(!ds_bplus_tree_erase(&tree, &keys[2]));
    CHECK(ds_bplus_tree_len(&tree) == 5);
    ds_bplus_tree_free(&tree);
}

TEST(test_ordered_traversal_and_range) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), 2, int_compare, nullptr);
    int keys[] = { 5, 1, 9, 3, 7, 2, 8, 4, 6 };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        int value = keys[i] * 10;
        CHECK(ds_bplus_tree_insert(&tree, &keys[i], &value, nullptr) == DS_OK);
    }

    struct collect collect = { 0 };
    CHECK(ds_bplus_tree_for_each(&tree, collect_visit, &collect));
    CHECK(collect.count == 9);
    CHECK(!collect.saw_null_value);
    for (size_t i = 0; i < collect.count; i++) {
        CHECK(collect.keys[i] == (int)i + 1);
        CHECK(collect.values[i] == ((int)i + 1) * 10);
    }

    collect_reset(&collect);
    int lower = 3;
    CHECK(ds_bplus_tree_for_each_range(&tree, &lower, nullptr, collect_visit, &collect));
    CHECK(collect.count == 7);
    for (size_t i = 0; i < collect.count; i++) {
        CHECK(collect.keys[i] == (int)i + 3);
    }

    collect_reset(&collect);
    int upper = 7;
    CHECK(ds_bplus_tree_for_each_range(&tree, nullptr, &upper, collect_visit, &collect));
    CHECK(collect.count == 6);
    for (size_t i = 0; i < collect.count; i++) {
        CHECK(collect.keys[i] == (int)i + 1);
    }

    collect_reset(&collect);
    CHECK(ds_bplus_tree_for_each_range(&tree, &lower, &upper, collect_visit, &collect));
    CHECK(collect.count == 4);
    for (size_t i = 0; i < collect.count; i++) {
        CHECK(collect.keys[i] == (int)i + 3);
    }

    collect_reset(&collect);
    int same = 7;
    CHECK(ds_bplus_tree_for_each_range(&tree, &same, &same, collect_visit, &collect));
    CHECK(collect.count == 0);

    collect_reset(&collect);
    int high = 8;
    int low = 3;
    CHECK(ds_bplus_tree_for_each_range(&tree, &high, &low, collect_visit, &collect));
    CHECK(collect.count == 0);

    collect_reset(&collect);
    int beyond = 10;
    CHECK(ds_bplus_tree_for_each_range(&tree, &beyond, nullptr, collect_visit, &collect));
    CHECK(collect.count == 0);

    collect_reset(&collect);
    int below = 1;
    CHECK(ds_bplus_tree_for_each_range(&tree, nullptr, &below, collect_visit, &collect));
    CHECK(collect.count == 0);

    collect_reset(&collect);
    collect.stop_early = true;
    collect.stop_after = 3;
    CHECK(!ds_bplus_tree_for_each(&tree, collect_visit, &collect));
    CHECK(collect.count == 3);
    CHECK(collect.keys[0] == 1);
    CHECK(collect.keys[1] == 2);
    CHECK(collect.keys[2] == 3);

    collect_reset(&collect);
    collect.stop_early = true;
    collect.stop_after = 2;
    CHECK(!ds_bplus_tree_for_each_range(&tree, &lower, nullptr, collect_visit, &collect));
    CHECK(collect.count == 2);
    CHECK(collect.keys[0] == 3);
    CHECK(collect.keys[1] == 4);
    ds_bplus_tree_free(&tree);
}

TEST(test_value_size_zero) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), 0, 2, int_compare, nullptr);
    int keys[] = { 3, 1, 2 };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        bool inserted = false;
        CHECK(ds_bplus_tree_insert(&tree, &keys[i], nullptr, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_bplus_tree_len(&tree) == 3);
    CHECK(ds_bplus_tree_find(&tree, &keys[0], nullptr));
    int missing = 7;
    CHECK(!ds_bplus_tree_find(&tree, &missing, nullptr));

    struct collect collect = { 0 };
    CHECK(ds_bplus_tree_for_each(&tree, collect_visit, &collect));
    CHECK(collect.count == 3);
    CHECK(collect.saw_null_value);
    CHECK(collect.keys[0] == 1);
    CHECK(collect.keys[1] == 2);
    CHECK(collect.keys[2] == 3);
    CHECK(ds_bplus_tree_erase(&tree, &keys[1]));
    CHECK(ds_bplus_tree_len(&tree) == 2);
    ds_bplus_tree_free(&tree);
}

TEST(test_erase_to_empty) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), 2, int_compare, nullptr);
    for (int i = 0; i < 100; i++) {
        int value = i * 3;
        CHECK(ds_bplus_tree_insert(&tree, &i, &value, nullptr) == DS_OK);
    }
    CHECK(ds_bplus_tree_len(&tree) == 100);
    for (int i = 0; i < 100; i++) {
        CHECK(ds_bplus_tree_erase(&tree, &i));
    }
    CHECK(ds_bplus_tree_len(&tree) == 0);
    CHECK(ds_bplus_tree_is_empty(&tree));

    struct collect collect = { 0 };
    CHECK(ds_bplus_tree_for_each(&tree, collect_visit, &collect));
    CHECK(collect.count == 0);

    int key = 7;
    int value = 70;
    CHECK(ds_bplus_tree_insert(&tree, &key, &value, nullptr) == DS_OK);
    int out = 0;
    CHECK(ds_bplus_tree_find(&tree, &key, &out));
    CHECK(out == value);
    CHECK(ds_bplus_tree_erase(&tree, &key));
    CHECK(ds_bplus_tree_len(&tree) == 0);
    ds_bplus_tree_free(&tree);
}

static void check_tree_contents(
    test_state *ds_test_ts, const ds_bplus_tree *tree, const bool *present, const int *values, size_t present_count
) {
    CHECK(ds_bplus_tree_len(tree) == present_count);
    CHECK(ds_bplus_tree_is_empty(tree) == (present_count == 0));
    struct collect collect = { 0 };
    CHECK(ds_bplus_tree_for_each(tree, collect_visit, &collect));
    CHECK(collect.count == present_count);
    size_t index = 0;
    for (int key = 0; key < RANDOM_N; key++) {
        if (present[key]) {
            CHECK(collect.keys[index] == key);
            CHECK(collect.values[index] == values[key]);
            index++;
        }
    }
    CHECK(index == present_count);
}

TEST(test_randomized_operations) {
    for (size_t degree = 2; degree <= 4; degree++) {
        ds_bplus_tree tree;
        ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), degree, int_compare, nullptr);
        bool present[RANDOM_N] = { 0 };
        int values[RANDOM_N] = { 0 };
        size_t present_count = 0;
        uint32_t state = 0x12345678u + (uint32_t)degree;

        for (int step = 0; step < RANDOM_STEPS; step++) {
            state = state * 1664525u + 1013904223u;
            int key = (int)(state % (uint32_t)RANDOM_N);
            int op = (int)((state >> 16) % 3u);
            if (op == 0) {
                int value = (int)(state >> 8);
                bool inserted = false;
                CHECK(ds_bplus_tree_insert(&tree, &key, &value, &inserted) == DS_OK);
                CHECK(inserted == !present[key]);
                if (!present[key]) {
                    present[key] = true;
                    present_count++;
                }
                values[key] = value;
            } else if (op == 1) {
                bool erased = ds_bplus_tree_erase(&tree, &key);
                CHECK(erased == present[key]);
                if (present[key]) {
                    present[key] = false;
                    present_count--;
                }
            } else {
                int out = -123456;
                bool found = ds_bplus_tree_find(&tree, &key, &out);
                CHECK(found == present[key]);
                if (present[key]) {
                    CHECK(out == values[key]);
                } else {
                    CHECK(out == -123456);
                }
            }

            if (step % CHECK_EVERY == 0 || step == RANDOM_STEPS - 1) {
                check_tree_contents(ds_test_ts, &tree, present, values, present_count);
            }
        }
        ds_bplus_tree_free(&tree);
    }
}

TEST(test_layout_overflow) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), SIZE_MAX / 2, int_compare, nullptr);
    int key = 1;
    int value = 1;
    bool inserted = false;
    CHECK(ds_bplus_tree_insert(&tree, &key, &value, &inserted) == DS_ERR_OVERFLOW);
    CHECK(!inserted);
    CHECK(ds_bplus_tree_len(&tree) == 0);
    CHECK(!ds_bplus_tree_find(&tree, &key, &value));
    ds_bplus_tree_free(&tree);
}

int main(void) {
    test_state ts = { 0 };
    printf("b+tree tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_replace_find_erase);
    RUN_TEST(&ts, test_ordered_traversal_and_range);
    RUN_TEST(&ts, test_value_size_zero);
    RUN_TEST(&ts, test_erase_to_empty);
    RUN_TEST(&ts, test_randomized_operations);
    RUN_TEST(&ts, test_layout_overflow);
    RUN_TEST(&ts, test_aligned_keys);
    RUN_TEST(&ts, test_aligned_values);
    TEST_SUMMARY(&ts);
}
