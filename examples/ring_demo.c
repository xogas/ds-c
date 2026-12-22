#include <stddef.h>
#include <stdio.h>

#include "ds-c/ring.h"
#include "ds-c/status.h"

DS_RING_DEFINE(int_ring, int);

int main(void) {
    int_ring r;
    if (int_ring_init(&r, 3) != DS_OK) {
        return 1;
    }

    for (int i = 1; i <= 3; i++) {
        if (!int_ring_push(&r, i)) {
            int_ring_free(&r);
            return 1;
        }
    }
    printf(
        "len=%zu cap=%zu full=%d front=%d\n",
        int_ring_len(&r),
        int_ring_cap(&r),
        int_ring_is_full(&r) ? 1 : 0,
        int_ring_peek(&r)
    );

    int first = int_ring_pop(&r);
    if (!int_ring_push(&r, 4)) {
        int_ring_free(&r);
        return 1;
    }
    printf("popped=%d front=%d len=%zu\n", first, int_ring_peek(&r), int_ring_len(&r));
    int_ring_free(&r);
    return 0;
}
