#include <stddef.h>
#include <stdio.h>

#include "ds/skip_list.h"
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
    ds_skip_list list;
    ds_skip_list_init(&list, sizeof(int), sizeof(int), int_compare, nullptr);

    int keys[] = { 5, 1, 4, 2, 3 };
    int values[] = { 50, 10, 40, 20, 30 };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (ds_skip_list_insert(&list, &keys[i], &values[i], nullptr) != DS_OK) {
            ds_skip_list_free(&list);
            return 1;
        }
    }

    printf("skip list (%zu):", ds_skip_list_len(&list));
    ds_skip_list_for_each(&list, print_visit, nullptr);
    printf("\n");

    int key = 2;
    int value = 0;
    if (ds_skip_list_find(&list, &key, &value)) {
        printf("find %d = %d\n", key, value);
    }

    int lower = 2;
    int upper = 4;
    printf("range [2,4):");
    ds_skip_list_for_each_range(&list, &lower, &upper, print_visit, nullptr);
    printf("\n");

    int erase_key = 3;
    printf("erase 3 = %d\n", ds_skip_list_erase(&list, &erase_key) ? 1 : 0);
    printf("after erase (%zu):", ds_skip_list_len(&list));
    ds_skip_list_for_each(&list, print_visit, nullptr);
    printf("\n");
    ds_skip_list_free(&list);
    return 0;
}
