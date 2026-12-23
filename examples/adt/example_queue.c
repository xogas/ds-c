#include <stddef.h>
#include <stdio.h>

#include "adt/queue.h"
#include "status.h"

DS_QUEUE_DEFINE(int_queue, int);

int main(void) {
    int_queue q;
    int_queue_init(&q);

    for (int value = 1; value <= 5; value++) {
        if (int_queue_push(&q, value) != DS_OK) {
            int_queue_free(&q);
            return 1;
        }
    }

    int front = 0;
    if (!int_queue_peek(&q, &front)) {
        int_queue_free(&q);
        return 1;
    }
    printf("queue (%zu), front %d\n", int_queue_len(&q), front);

    printf("popped:");
    int value = 0;
    while (int_queue_pop(&q, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    int_queue_free(&q);
    return 0;
}
