#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/skip_list.h"
#include "ds-c/status.h"

static void print_in_order(const struct ds_skip_list *list) {
    for (const struct ds_skip_list_node *node = list->head.next[0]; node != nullptr; node = node->next[0]) {
        printf(" %" PRId32 "=%" PRId32, node->key, node->value);
    }
}

int main() {
    struct ds_skip_list list;
    ds_skip_list_init(&list);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        if (ds_skip_list_set(&list, keys[i], keys[i] + 1) != DS_OK) {
            ds_skip_list_free(&list);
            return 1;
        }
    }
    ds_skip_list_set(&list, 40, 400);

    printf("skip_list (%zu, level %" PRId32 "):", list.len, list.level);
    print_in_order(&list);
    printf("\n");
    int32_t out = 0;
    if (ds_skip_list_get(&list, 60, &out)) {
        printf("key 60 -> %" PRId32 "\n", out);
    }
    ds_skip_list_remove(&list, 50);
    printf("after removing 50:");
    print_in_order(&list);
    printf("\n");
    ds_skip_list_free(&list);
    return 0;
}
