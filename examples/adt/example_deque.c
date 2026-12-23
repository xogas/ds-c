#include <stddef.h>
#include <stdio.h>

#include "adt/deque.h"
#include "status.h"

DS_DEQUE_DEFINE(int_deque, int);

int main(void) {
    int_deque d;
    int_deque_init(&d);

    for (int value = 1; value <= 3; value++) {
        if (int_deque_push_back(&d, value) != DS_OK) {
            int_deque_free(&d);
            return 1;
        }
    }
    if (int_deque_push_front(&d, 0) != DS_OK) {
        int_deque_free(&d);
        return 1;
    }

    int front = 0;
    int back = 0;
    if (!int_deque_peek_front(&d, &front) || !int_deque_peek_back(&d, &back)) {
        int_deque_free(&d);
        return 1;
    }
    printf("deque (%zu), front %d, back %d\n", int_deque_len(&d), front, back);

    printf("popped:");
    int value = 0;
    while (int_deque_pop_front(&d, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    int_deque_free(&d);
    return 0;
}
