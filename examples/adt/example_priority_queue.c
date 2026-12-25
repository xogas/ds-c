#include <stddef.h>
#include <stdio.h>

#include "adt/priority_queue.h"
#include "status.h"

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int a = *(const int *)lhs;
    int b = *(const int *)rhs;
    return (a > b) - (a < b);
}

int main(void) {
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(int), int_compare, nullptr);

    int values[] = { 5, 1, 4, 2, 3 };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        if (ds_priority_queue_push(&pq, &values[i]) != DS_OK) {
            ds_priority_queue_free(&pq);
            return 1;
        }
    }

    int top = 0;
    if (!ds_priority_queue_peek(&pq, &top)) {
        ds_priority_queue_free(&pq);
        return 1;
    }
    printf("priority queue (%zu), top %d\n", ds_priority_queue_len(&pq), top);

    printf("popped:");
    int value = 0;
    while (ds_priority_queue_pop(&pq, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    ds_priority_queue_free(&pq);
    return 0;
}
