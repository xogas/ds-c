#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/ring.h"
#include "ds-c/status.h"

int main() {
    struct ds_ring ring;
    if (ds_ring_init(&ring, 4) != DS_OK) {
        return 1;
    }

    for (int32_t value = 1; value <= 4; value++) {
        if (ds_ring_push(&ring, value) != DS_OK) {
            ds_ring_free(&ring);
            return 1;
        }
    }

    int32_t out = 0;
    if (!ds_ring_pop(&ring, &out) || out != 1) {
        ds_ring_free(&ring);
        return 1;
    }
    if (ds_ring_push(&ring, 5) != DS_OK) {
        ds_ring_free(&ring);
        return 1;
    }

    printf("ring (%zu/%zu):", ring.len, ring.cap);
    for (size_t i = 0; i < ring.len; i++) {
        printf(" %" PRId32, ring.data[(ring.head + i) % ring.cap]);
    }
    printf("\npopped:");
    while (ds_ring_pop(&ring, &out)) {
        printf(" %" PRId32, out);
    }
    printf("\n");
    ds_ring_free(&ring);
    return 0;
}
