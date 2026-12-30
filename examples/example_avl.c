#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/avl.h"
#include "ds-c/status.h"

static void print_in_order(const struct ds_avl_node *node) {
    if (node == nullptr) {
        return;
    }
    print_in_order(node->left);
    printf(" %" PRId32 "=%" PRId32, node->key, node->value);
    print_in_order(node->right);
}

int main() {
    struct ds_avl tree;
    ds_avl_init(&tree);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        if (ds_avl_set(&tree, keys[i], keys[i] + 1) != DS_OK) {
            ds_avl_free(&tree);
            return 1;
        }
    }
    ds_avl_set(&tree, 40, 400);

    printf("avl (%zu, height %" PRId32 "):", tree.len, tree.root->height);
    print_in_order(tree.root);
    printf("\n");
    int32_t out = 0;
    if (ds_avl_get(&tree, 60, &out)) {
        printf("key 60 -> %" PRId32 "\n", out);
    }
    ds_avl_remove(&tree, 50);
    printf("after removing 50:");
    print_in_order(tree.root);
    printf("\n");
    ds_avl_free(&tree);
    return 0;
}
