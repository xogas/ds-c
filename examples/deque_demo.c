#include <stddef.h>
#include <stdio.h>

#include "ds-c/deque.h"
#include "ds-c/status.h"

DS_DEQUE_DEFINE(int_deque, int);

int main(void) {
    int_deque d;
    int_deque_init(&d);

    if (int_deque_push_back(&d, 2) != DS_OK || int_deque_push_back(&d, 3) != DS_OK ||
        int_deque_push_front(&d, 1) != DS_OK) {
        int_deque_free(&d);
        return 1;
    }

    printf(
        "len=%zu cap=%zu front=%d back=%d\n",
        int_deque_len(&d),
        int_deque_cap(&d),
        int_deque_get(&d, 0),
        int_deque_get(&d, int_deque_len(&d) - 1)
    );

    int_deque_pop_front(&d);
    int_deque_pop_back(&d);
    printf("after pops: len=%zu\n", int_deque_len(&d));
    int_deque_free(&d);
    return 0;
}
