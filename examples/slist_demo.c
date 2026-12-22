#include <stddef.h>
#include <stdio.h>

#include "ds-c/slist.h"
#include "ds-c/status.h"

DS_SLIST_DEFINE(int_slist, int);

int main(void) {
    int_slist list;
    int_slist_init(&list);
    if (int_slist_push_back(&list, 2) != DS_OK || int_slist_push_back(&list, 3) != DS_OK ||
        int_slist_push_front(&list, 1) != DS_OK) {
        int_slist_free(&list);
        return 1;
    }

    printf("len=%zu:", int_slist_len(&list));
    for (int_slist_iter it = int_slist_head(&list); it != int_slist_end(&list);
         it = int_slist_next(&list, it)) {
        printf(" %d", int_slist_get(&list, it));
    }
    printf("\n");

    if (int_slist_insert_after(&list, int_slist_head(&list), 15, nullptr) != DS_OK) {
        int_slist_free(&list);
        return 1;
    }
    int_slist_iter next = int_slist_erase_after(&list, int_slist_head(&list));
    printf(
        "erased=15 len=%zu next=%d tail=%d\n",
        int_slist_len(&list),
        int_slist_get(&list, next),
        int_slist_get(&list, int_slist_tail(&list))
    );
    int_slist_free(&list);
    return 0;
}
