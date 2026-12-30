#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/bst.h"
#include "ds-c/status.h"

static void print_in_order(const struct ds_bst_node *node) {
    if (node == nullptr) {
        return;
    }
    print_in_order(node->left);
    printf(" %" PRId32 "=%" PRId32, node->key, node->value);
    print_in_order(node->right);
}

int main() {
    struct ds_bst tree;
    ds_bst_init(&tree);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        if (ds_bst_set(&tree, keys[i], keys[i] + 1) != DS_OK) {
            ds_bst_free(&tree);
            return 1;
        }
    }
    ds_bst_set(&tree, 40, 400);

    printf("bst (%zu):", tree.len);
    print_in_order(tree.root);
    printf("\n");
    int32_t out = 0;
    if (ds_bst_get(&tree, 60, &out)) {
        printf("key 60 -> %" PRId32 "\n", out);
    }
    ds_bst_remove(&tree, 50);
    printf("after removing 50:");
    print_in_order(tree.root);
    printf("\n");
    ds_bst_free(&tree);
    return 0;
}
