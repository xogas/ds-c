#include <stddef.h>
#include <stdio.h>

#include "ds-c/list.h"
#include "ds-c/status.h"

DS_LIST_DEFINE(int_list, int);

int main() {
    struct int_list list;
    int_list_init(&list);

    if (int_list_push_back(&list, 2) != DS_OK || int_list_push_back(&list, 3) != DS_OK ||
        int_list_push_front(&list, 1) != DS_OK || int_list_push_front(&list, 0) != DS_OK ||
        int_list_push_back(&list, 4) != DS_OK) {
        int_list_free(&list);
        return 1;
    }

    int front = 0;
    int back = 0;
    if (!int_list_peek_front(&list, &front) || !int_list_peek_back(&list, &back)) {
        int_list_free(&list);
        return 1;
    }
    printf("list (%zu), front %d, back %d\n", int_list_len(&list), front, back);

    printf("popped:");
    int value = 0;
    while (int_list_pop_front(&list, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    int_list_free(&list);
    return 0;
}
