#include <stddef.h>
#include <stdio.h>

#include "ds/bplus_tree.h"
#include "status.h"

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int a = *(const int *)lhs;
    int b = *(const int *)rhs;
    return (a > b) - (a < b);
}

static bool print_visit(const void *key, const void *value, void *ctx) {
    (void)ctx;
    printf(" %d:%d", *(const int *)key, *(const int *)value);
    return true;
}

int main(void) {
    ds_bplus_tree tree;
    ds_bplus_tree_init(&tree, sizeof(int), sizeof(int), 2, int_compare, nullptr);

    int keys[] = { 5, 1, 4, 2, 3 };
    int values[] = { 50, 10, 40, 20, 30 };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (ds_bplus_tree_insert(&tree, &keys[i], &values[i], nullptr) != DS_OK) {
            ds_bplus_tree_free(&tree);
            return 1;
        }
    }

    printf("b+tree (%zu):", ds_bplus_tree_len(&tree));
    ds_bplus_tree_for_each(&tree, print_visit, nullptr);
    printf("\n");

    int key = 2;
    int value = 0;
    if (ds_bplus_tree_find(&tree, &key, &value)) {
        printf("find %d = %d\n", key, value);
    }

    int lower = 2;
    int upper = 4;
    printf("range [2,4):");
    ds_bplus_tree_for_each_range(&tree, &lower, &upper, print_visit, nullptr);
    printf("\n");

    int erase_key = 3;
    printf("erase 3 = %d\n", ds_bplus_tree_erase(&tree, &erase_key) ? 1 : 0);
    printf("after erase (%zu):", ds_bplus_tree_len(&tree));
    ds_bplus_tree_for_each(&tree, print_visit, nullptr);
    printf("\n");
    ds_bplus_tree_free(&tree);
    return 0;
}
