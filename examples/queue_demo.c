#include <stddef.h>
#include <stdio.h>

#include "ds-c/queue.h"
#include "ds-c/status.h"

DS_QUEUE_DEFINE(int_queue, int);

int main(void) {
    int_queue q;
    int_queue_init(&q);
    for (int i = 1; i <= 3; i++) {
        if (int_queue_push(&q, i) != DS_OK) {
            int_queue_free(&q);
            return 1;
        }
    }
    printf("len=%zu front=%d\n", int_queue_len(&q), int_queue_peek(&q));

    int first = int_queue_pop(&q);
    int second = int_queue_pop(&q);
    printf("pops=%d %d len=%zu\n", first, second, int_queue_len(&q));
    int_queue_free(&q);
    return 0;
}
