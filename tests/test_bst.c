#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/bst.h"
#include "ds-c/status.h"
#include "test.h"

static bool bst_order_valid(
    const struct ds_bst_node *node, bool has_low, int32_t low, bool has_high, int32_t high, size_t *count
) {
    if (node == nullptr) {
        return true;
    }
    if (has_low && node->key <= low) {
        return false;
    }
    if (has_high && node->key >= high) {
        return false;
    }
    if (!bst_order_valid(node->left, has_low, low, true, node->key, count)) {
        return false;
    }
    (*count)++;
    return bst_order_valid(node->right, true, node->key, has_high, high, count);
}

static bool bst_valid(const struct ds_bst *tree) {
    if (tree->len == 0) {
        return tree->root == nullptr;
    }
    if (tree->root == nullptr) {
        return false;
    }
    size_t count = 0;
    if (!bst_order_valid(tree->root, false, 0, false, 0, &count)) {
        return false;
    }
    return count == tree->len;
}

TEST(test_init_and_empty) {
    struct ds_bst tree;
    ds_bst_init(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);

    int32_t out = -1;
    TEST_ASSERT(!ds_bst_get(&tree, 1, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!ds_bst_remove(&tree, 1));

    ds_bst_clear(&tree);
    TEST_ASSERT(tree.len == 0);
    ds_bst_free(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);
    ds_bst_free(&tree);
}

TEST(test_set_get_replace_and_remove) {
    struct ds_bst tree;
    ds_bst_init(&tree);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_bst_set(&tree, keys[i], keys[i] + 1) == DS_OK);
        TEST_ASSERT(bst_valid(&tree));
    }
    TEST_ASSERT(tree.len == 7);

    int32_t out = 0;
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_bst_get(&tree, keys[i], &out));
        TEST_ASSERT(out == keys[i] + 1);
    }
    TEST_ASSERT(!ds_bst_get(&tree, 99, &out));

    TEST_ASSERT(ds_bst_set(&tree, 40, 400) == DS_OK);
    TEST_ASSERT(tree.len == 7);
    TEST_ASSERT(ds_bst_get(&tree, 40, &out));
    TEST_ASSERT(out == 400);

    TEST_ASSERT(ds_bst_set(&tree, INT32_MIN, 1) == DS_OK);
    TEST_ASSERT(ds_bst_set(&tree, INT32_MAX, 2) == DS_OK);
    TEST_ASSERT(bst_valid(&tree));
    TEST_ASSERT(ds_bst_get(&tree, INT32_MIN, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_bst_get(&tree, INT32_MAX, &out));
    TEST_ASSERT(out == 2);

    TEST_ASSERT(ds_bst_remove(&tree, 20));
    TEST_ASSERT(!ds_bst_get(&tree, 20, &out));
    TEST_ASSERT(ds_bst_remove(&tree, 30));
    TEST_ASSERT(!ds_bst_get(&tree, 30, &out));
    TEST_ASSERT(ds_bst_get(&tree, 40, &out));
    TEST_ASSERT(out == 400);
    TEST_ASSERT(bst_valid(&tree));

    TEST_ASSERT(ds_bst_remove(&tree, 50));
    TEST_ASSERT(!ds_bst_get(&tree, 50, &out));
    TEST_ASSERT(ds_bst_get(&tree, 60, &out));
    TEST_ASSERT(ds_bst_get(&tree, 70, &out));
    TEST_ASSERT(ds_bst_get(&tree, 80, &out));
    TEST_ASSERT(bst_valid(&tree));
    TEST_ASSERT(!ds_bst_remove(&tree, 99));
    TEST_ASSERT(tree.len == 6);

    TEST_ASSERT(ds_bst_remove(&tree, INT32_MIN));
    TEST_ASSERT(ds_bst_remove(&tree, INT32_MAX));
    ds_bst_clear(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);
    TEST_ASSERT(bst_valid(&tree));
    TEST_ASSERT(ds_bst_set(&tree, 7, 70) == DS_OK);
    TEST_ASSERT(ds_bst_get(&tree, 7, &out));
    TEST_ASSERT(out == 70);
    ds_bst_free(&tree);
}

TEST(test_many_keys) {
    struct ds_bst tree;
    ds_bst_init(&tree);
    int32_t key_base[100];
    for (int32_t i = 0; i < 100; i++) {
        key_base[i] = (i * 37) % 101;
        TEST_ASSERT(ds_bst_set(&tree, key_base[i], i) == DS_OK);
    }
    TEST_ASSERT(tree.len == 100);
    TEST_ASSERT(bst_valid(&tree));

    int32_t out = 0;
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_bst_get(&tree, key_base[i], &out));
        TEST_ASSERT(out == i);
    }
    for (int32_t i = 0; i < 100; i += 3) {
        TEST_ASSERT(ds_bst_remove(&tree, key_base[i]));
    }
    TEST_ASSERT(bst_valid(&tree));
    for (int32_t i = 0; i < 100; i++) {
        bool found = ds_bst_get(&tree, key_base[i], &out);
        TEST_ASSERT(found == (i % 3 != 0));
    }
    ds_bst_free(&tree);
}

int main(void) {
    struct test_state state = { 0 };
    printf("bst tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_get_replace_and_remove);
    RUN_TEST(&state, test_many_keys);
    TEST_SUMMARY(&state);
}
