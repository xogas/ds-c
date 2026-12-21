#include <stddef.h>
#include <stdio.h>

#include "ds-c/list.h"
#include "ds-c/status.h"

DS_LIST_DEFINE(int_list, int);

int main(void) {
    int_list list;
    int_list_init(&list);
    if (int_list_push_back(&list, 2) != DS_OK || int_list_push_back(&list, 3) != DS_OK ||
        int_list_push_front(&list, 1) != DS_OK) {
        int_list_free(&list);
        return 1;
    }

    printf("len=%zu:", int_list_len(&list));
    for (int_list_iter it = int_list_head(&list); it != int_list_end(&list);
         it = int_list_next(&list, it)) {
        printf(" %d", int_list_get(&list, it));
    }
    printf("\n");

    int_list_iter second = int_list_next(&list, int_list_head(&list));
    if (int_list_insert_before(&list, second, 15, nullptr) != DS_OK) {
        int_list_free(&list);
        return 1;
    }
    int_list_iter erased = int_list_erase(&list, second);
    printf(
        "erased=%d len=%zu tail=%d\n",
        int_list_get(&list, erased),
        int_list_len(&list),
        int_list_get(&list, int_list_tail(&list))
    );
    int_list_free(&list);
    return 0;
}
