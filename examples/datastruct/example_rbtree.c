#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "datastruct/rbtree.h"
#include "datastruct/status.h"

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return (left > right) - (left < right);
}

int main(void) {
    ds_rbtree tree;
    ds_rbtree_init(&tree, sizeof(int), sizeof(int), int_compare, nullptr);

    const int keys[] = {50, 25, 75, 12, 37, 62, 87};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        int value = keys[i] * 10;
        if (ds_rbtree_insert(&tree, &keys[i], &value, nullptr) != DS_OK) {
            ds_rbtree_free(&tree);
            return 1;
        }
    }

    printf("len=%zu", ds_rbtree_len(&tree));
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        int value = 0;
        if (ds_rbtree_find(&tree, &keys[i], &value)) {
            printf(" %d:%d", keys[i], value);
        }
    }
    printf("\n");

    int key = 25;
    printf("erase 25=%d\n", (int)ds_rbtree_erase(&tree, &key));
    printf("len=%zu\n", ds_rbtree_len(&tree));

    ds_rbtree_free(&tree);
    return 0;
}
