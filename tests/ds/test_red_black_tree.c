#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds/red_black_tree.h"
#include "status.h"
#include "test_common.h"

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return (left > right) - (left < right);
}

typedef struct aligned_ctx {
    bool key_misaligned;
} aligned_ctx;

static int aligned_compare(const void *lhs, const void *rhs, void *ctx) {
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
    return (left.value > right.value) - (left.value < right.value);
}

TEST(test_aligned_layout) {
    aligned_ctx ctx = { 0 };
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(test_aligned_int), sizeof(test_aligned_int), aligned_compare, &ctx);
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        test_aligned_int value = { .value = i * 10 };
        bool inserted = false;
        CHECK(ds_red_black_tree_insert(&tree, &key, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    for (int i = 0; i < 64; i++) {
        test_aligned_int key = { .value = i };
        test_aligned_int out = { .value = -1 };
        CHECK(ds_red_black_tree_find(&tree, &key, &out));
        CHECK(out.value == i * 10);
    }
    CHECK(!ctx.key_misaligned);
    ds_red_black_tree_free(&tree);
}

TEST(test_init_and_empty) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(int), sizeof(int), int_compare, nullptr);
    CHECK(tree.root == nullptr);
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(ds_red_black_tree_is_empty(&tree));

    int key = 1;
    int out = 77;
    CHECK(!ds_red_black_tree_find(&tree, &key, &out));
    CHECK(out == 77);
    CHECK(!ds_red_black_tree_erase(&tree, &key));

    ds_red_black_tree_clear(&tree);
    CHECK(ds_red_black_tree_len(&tree) == 0);
    ds_red_black_tree_free(&tree);
    CHECK(tree.root == nullptr);
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(tree.value_size == 0);
    ds_red_black_tree_free(&tree);
}

TEST(test_insert_find_replace) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(int), sizeof(int), int_compare, nullptr);
    int keys[] = { 50, 25, 75, 12, 37, 62, 87 };
    int values[] = { 500, 250, 750, 120, 370, 620, 870 };
    bool inserted = false;

    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        CHECK(ds_red_black_tree_insert(&tree, &keys[i], &values[i], &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_red_black_tree_len(&tree) == 7);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        int out = 0;
        CHECK(ds_red_black_tree_find(&tree, &keys[i], &out));
        CHECK(out == values[i]);
    }

    int replacement = 2500;
    inserted = true;
    CHECK(ds_red_black_tree_insert(&tree, &keys[1], &replacement, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_red_black_tree_len(&tree) == 7);
    int out = 0;
    CHECK(ds_red_black_tree_find(&tree, &keys[1], &out));
    CHECK(out == replacement);

    int missing = 100;
    out = 99;
    CHECK(!ds_red_black_tree_find(&tree, &missing, &out));
    CHECK(out == 99);
    CHECK(!ds_red_black_tree_erase(&tree, &missing));

    ds_red_black_tree copy_tree;
    ds_red_black_tree_init(&copy_tree, sizeof(int), sizeof(int), int_compare, nullptr);
    int copy_key = 7;
    int copy_value = 70;
    bool copy_inserted = false;
    CHECK(ds_red_black_tree_insert(&copy_tree, &copy_key, &copy_value, &copy_inserted) == DS_OK);
    CHECK(copy_inserted);
    copy_key = 8;
    copy_value = 80;
    int copy_out = 0;
    int lookup_key = 7;
    CHECK(ds_red_black_tree_find(&copy_tree, &lookup_key, &copy_out));
    CHECK(copy_out == 70);
    CHECK(!ds_red_black_tree_find(&copy_tree, &copy_key, &copy_out));
    ds_red_black_tree_free(&copy_tree);

    ds_red_black_tree_clear(&tree);
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(tree.root == nullptr);
    int new_key = 10;
    int new_value = 1000;
    CHECK(ds_red_black_tree_insert(&tree, &new_key, &new_value, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_red_black_tree_find(&tree, &new_key, &out));
    CHECK(out == 1000);
    ds_red_black_tree_free(&tree);
}

TEST(test_ordered_sequences) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(int), sizeof(int), int_compare, nullptr);
    for (int key = 0; key < 32; key++) {
        int value = key * 3;
        CHECK(ds_red_black_tree_insert(&tree, &key, &value, nullptr) == DS_OK);
    }
    CHECK(ds_red_black_tree_len(&tree) == 32);

    for (int key = 0; key < 32; key += 2) {
        CHECK(ds_red_black_tree_erase(&tree, &key));
    }
    CHECK(ds_red_black_tree_len(&tree) == 16);
    for (int key = 0; key < 32; key++) {
        int out = 0;
        bool found = ds_red_black_tree_find(&tree, &key, &out);
        CHECK(found == ((key % 2) == 1));
        if (found) {
            CHECK(out == key * 3);
        }
    }

    for (int key = 1; key < 32; key += 2) {
        CHECK(ds_red_black_tree_erase(&tree, &key));
    }
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(tree.root == nullptr);
    CHECK(ds_red_black_tree_is_empty(&tree));
    ds_red_black_tree_free(&tree);
}

TEST(test_many_operations) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(int), sizeof(int), int_compare, nullptr);

    for (int i = 0; i < 256; i++) {
        int key = (i * 73 + 19) & 255;
        int value = key * 10;
        bool inserted = false;
        CHECK(ds_red_black_tree_insert(&tree, &key, &value, &inserted) == DS_OK);
        CHECK(inserted);
    }
    CHECK(ds_red_black_tree_len(&tree) == 256);
    for (int key = 0; key < 256; key++) {
        int out = 0;
        CHECK(ds_red_black_tree_find(&tree, &key, &out));
        CHECK(out == key * 10);
    }

    bool removed[256] = { false };
    for (int i = 0; i < 256; i++) {
        int key = (i * 151 + 7) & 255;
        CHECK(ds_red_black_tree_erase(&tree, &key));
        removed[key] = true;
        for (int other = 0; other < 256; other++) {
            int out = 0;
            bool found = ds_red_black_tree_find(&tree, &other, &out);
            CHECK(found == !removed[other]);
            if (found) {
                CHECK(out == other * 10);
            }
        }
    }
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(tree.root == nullptr);
    ds_red_black_tree_free(&tree);
}

TEST(test_zero_size_values) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, sizeof(int), 0, int_compare, nullptr);
    for (int key = 1; key <= 4; key++) {
        CHECK(ds_red_black_tree_insert(&tree, &key, nullptr, nullptr) == DS_OK);
    }
    CHECK(ds_red_black_tree_len(&tree) == 4);
    int key = 3;
    CHECK(ds_red_black_tree_find(&tree, &key, nullptr));
    key = 9;
    CHECK(!ds_red_black_tree_find(&tree, &key, nullptr));
    CHECK(ds_red_black_tree_erase(&tree, &key) == false);
    key = 2;
    CHECK(ds_red_black_tree_erase(&tree, &key));
    CHECK(ds_red_black_tree_len(&tree) == 3);
    ds_red_black_tree_free(&tree);
}

TEST(test_overflow) {
    ds_red_black_tree tree;
    ds_red_black_tree_init(&tree, SIZE_MAX, 0, int_compare, nullptr);
    int key = 1;
    bool inserted = true;
    CHECK(ds_red_black_tree_insert(&tree, &key, nullptr, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_red_black_tree_len(&tree) == 0);
    CHECK(tree.root == nullptr);
    ds_red_black_tree_free(&tree);

    ds_red_black_tree value_tree;
    ds_red_black_tree_init(&value_tree, sizeof(int), SIZE_MAX, int_compare, nullptr);
    inserted = true;
    int value = 0;
    CHECK(ds_red_black_tree_insert(&value_tree, &key, &value, &inserted) == DS_ERR_OVERFLOW);
    CHECK(inserted);
    CHECK(ds_red_black_tree_len(&value_tree) == 0);
    CHECK(value_tree.root == nullptr);
    ds_red_black_tree_free(&value_tree);
}

int main(void) {
    test_state ts = { 0 };
    printf("red_black_tree tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_find_replace);
    RUN_TEST(&ts, test_ordered_sequences);
    RUN_TEST(&ts, test_many_operations);
    RUN_TEST(&ts, test_zero_size_values);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_aligned_layout);
    TEST_SUMMARY(&ts);
}
