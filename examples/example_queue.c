#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/queue.h"
#include "ds-c/status.h"

int main() {
    struct ds_queue queue;
    ds_queue_init(&queue);

    for (int32_t value = 1; value <= 4; value++) {
        if (ds_queue_push(&queue, value) != DS_OK) {
            ds_queue_free(&queue);
            return 1;
        }
    }
    if (ds_queue_push(&queue, 99) != DS_OK) {
        ds_queue_free(&queue);
        return 1;
    }

    printf("queue (%zu), front %" PRId32 ", back %" PRId32 "\n", queue.len, queue.head->value, queue.tail->value);
    printf("popped:");
    int32_t out = 0;
    while (ds_queue_pop(&queue, &out)) {
        printf(" %" PRId32, out);
    }
    printf("\n");
    ds_queue_free(&queue);
    return 0;
}
