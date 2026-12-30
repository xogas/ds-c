#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/red_black_tree.h"
#include "ds-c/status.h"
#include "test.h"

static int32_t rb_check(
    const struct ds_red_black_tree_node *node,
    const struct ds_red_black_tree_node *parent,
    bool has_low,
    int32_t low,
    bool has_high,
    int32_t high,
    size_t *count
) {
    if (node == nullptr) {
        return 1;
    }
    if (node->parent != parent) {
        return -1;
    }
    if (node->color != DS_RED_BLACK_TREE_RED && node->color != DS_RED_BLACK_TREE_BLACK) {
        return -1;
    }
    if (has_low && node->key <= low) {
        return -1;
    }
    if (has_high && node->key >= high) {
        return -1;
    }
    if (node->color == DS_RED_BLACK_TREE_RED) {
        if (node->left != nullptr && node->left->color == DS_RED_BLACK_TREE_RED) {
            return -1;
        }
        if (node->right != nullptr && node->right->color == DS_RED_BLACK_TREE_RED) {
            return -1;
        }
    }
    int32_t left = rb_check(node->left, node, has_low, low, true, node->key, count);
    int32_t right = rb_check(node->right, node, true, node->key, has_high, high, count);
    if (left < 0 || right < 0 || left != right) {
        return -1;
    }
    (*count)++;
    return left + (node->color == DS_RED_BLACK_TREE_BLACK ? 1 : 0);
}

static bool rb_valid(const struct ds_red_black_tree *tree) {
    if (tree->len == 0) {
        return tree->root == nullptr;
    }
    if (tree->root == nullptr || tree->root->parent != nullptr) {
        return false;
    }
    if (tree->root->color != DS_RED_BLACK_TREE_BLACK) {
        return false;
    }
    size_t count = 0;
    int32_t height = rb_check(tree->root, nullptr, false, 0, false, 0, &count);
    return height > 0 && count == tree->len;
}

TEST(test_init_and_empty) {
    struct ds_red_black_tree tree;
    ds_red_black_tree_init(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);

    int32_t out = -1;
    TEST_ASSERT(!ds_red_black_tree_get(&tree, 1, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!ds_red_black_tree_remove(&tree, 1));

    ds_red_black_tree_clear(&tree);
    TEST_ASSERT(tree.len == 0);
    ds_red_black_tree_free(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);
    ds_red_black_tree_free(&tree);
}

TEST(test_set_get_replace_and_remove) {
    struct ds_red_black_tree tree;
    ds_red_black_tree_init(&tree);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_red_black_tree_set(&tree, keys[i], keys[i] + 1) == DS_OK);
        TEST_ASSERT(rb_valid(&tree));
    }
    TEST_ASSERT(tree.len == 7);

    int32_t out = 0;
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_red_black_tree_get(&tree, keys[i], &out));
        TEST_ASSERT(out == keys[i] + 1);
    }
    TEST_ASSERT(!ds_red_black_tree_get(&tree, 99, &out));

    TEST_ASSERT(ds_red_black_tree_set(&tree, 40, 400) == DS_OK);
    TEST_ASSERT(tree.len == 7);
    TEST_ASSERT(ds_red_black_tree_get(&tree, 40, &out));
    TEST_ASSERT(out == 400);

    TEST_ASSERT(ds_red_black_tree_set(&tree, INT32_MIN, 1) == DS_OK);
    TEST_ASSERT(ds_red_black_tree_set(&tree, INT32_MAX, 2) == DS_OK);
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(ds_red_black_tree_get(&tree, INT32_MIN, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_red_black_tree_get(&tree, INT32_MAX, &out));
    TEST_ASSERT(out == 2);

    TEST_ASSERT(ds_red_black_tree_remove(&tree, 20));
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(!ds_red_black_tree_get(&tree, 20, &out));
    TEST_ASSERT(ds_red_black_tree_remove(&tree, 30));
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(!ds_red_black_tree_get(&tree, 30, &out));
    TEST_ASSERT(ds_red_black_tree_get(&tree, 40, &out));
    TEST_ASSERT(out == 400);

    TEST_ASSERT(ds_red_black_tree_remove(&tree, 50));
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(!ds_red_black_tree_get(&tree, 50, &out));
    TEST_ASSERT(ds_red_black_tree_get(&tree, 60, &out));
    TEST_ASSERT(ds_red_black_tree_get(&tree, 70, &out));
    TEST_ASSERT(ds_red_black_tree_get(&tree, 80, &out));
    TEST_ASSERT(!ds_red_black_tree_remove(&tree, 99));
    TEST_ASSERT(tree.len == 6);

    TEST_ASSERT(ds_red_black_tree_remove(&tree, INT32_MIN));
    TEST_ASSERT(ds_red_black_tree_remove(&tree, INT32_MAX));
    ds_red_black_tree_clear(&tree);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(tree.len == 0);
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(ds_red_black_tree_set(&tree, 7, 70) == DS_OK);
    TEST_ASSERT(rb_valid(&tree));
    TEST_ASSERT(ds_red_black_tree_get(&tree, 7, &out));
    TEST_ASSERT(out == 70);
    ds_red_black_tree_free(&tree);
}

TEST(test_many_keys) {
    struct ds_red_black_tree tree;
    ds_red_black_tree_init(&tree);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_red_black_tree_set(&tree, i, i * 2) == DS_OK);
        TEST_ASSERT(rb_valid(&tree));
    }
    TEST_ASSERT(tree.len == 100);

    int32_t out = 0;
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_red_black_tree_get(&tree, i, &out));
        TEST_ASSERT(out == i * 2);
    }
    for (int32_t i = 0; i < 100; i += 3) {
        TEST_ASSERT(ds_red_black_tree_remove(&tree, i));
        TEST_ASSERT(rb_valid(&tree));
    }
    for (int32_t i = 0; i < 100; i++) {
        bool found = ds_red_black_tree_get(&tree, i, &out);
        TEST_ASSERT(found == (i % 3 != 0));
    }
    for (int32_t i = 0; i < 100; i++) {
        if (i % 3 != 0) {
            TEST_ASSERT(ds_red_black_tree_remove(&tree, i));
            TEST_ASSERT(rb_valid(&tree));
        }
    }
    TEST_ASSERT(tree.len == 0);
    TEST_ASSERT(tree.root == nullptr);
    TEST_ASSERT(rb_valid(&tree));
    ds_red_black_tree_free(&tree);
}

int main(void) {
    struct test_state state = { 0 };
    printf("red_black_tree tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_get_replace_and_remove);
    RUN_TEST(&state, test_many_keys);
    TEST_SUMMARY(&state);
}
