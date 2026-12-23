#include <stddef.h>
#include <stdio.h>

#include "datastruct/ring_buffer.h"
#include "datastruct/status.h"

DS_RING_BUFFER_DEFINE(int_ring, int);

int main(void) {
    int_ring ring;
    int_ring_init(&ring);

    for (int value = 1; value <= 6; value++) {
        if (int_ring_push(&ring, value) != DS_OK) {
            int_ring_free(&ring);
            return 1;
        }
    }

    printf(
        "ring len=%zu cap=%zu front=%d\n",
        int_ring_len(&ring),
        int_ring_cap(&ring),
        int_ring_peek(&ring)
    );
    for (int count = 0; count < 2; count++) {
        printf("pop %d\n", int_ring_pop(&ring));
    }
    for (int value = 7; value <= 12; value++) {
        if (int_ring_push(&ring, value) != DS_OK) {
            int_ring_free(&ring);
            return 1;
        }
    }

    printf("queued:");
    while (int_ring_len(&ring) > 0) {
        printf(" %d", int_ring_pop(&ring));
    }
    printf("\n");

    int_ring_free(&ring);
    return 0;
}
