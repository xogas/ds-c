#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/deque.h"
#include "ds-c/status.h"

int main() {
    struct ds_deque deque;
    ds_deque_init(&deque);

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_deque_push_back(&deque, 2));
    TRY(ds_deque_push_back(&deque, 3));
    TRY(ds_deque_push_front(&deque, 1));
    TRY(ds_deque_push_front(&deque, 0));
    TRY(ds_deque_push_back(&deque, 4));

#undef TRY

    printf(
        "deque (%zu/%zu), front %" PRId32 ", back %" PRId32 "\n",
        deque.len,
        deque.cap,
        deque.data[deque.head],
        deque.data[(deque.head + deque.len - 1) % deque.cap]
    );
    int32_t out = 0;
    printf("popped front:");
    while (ds_deque_pop_front(&deque, &out)) {
        printf(" %" PRId32, out);
    }
    printf("\n");
    ds_deque_free(&deque);
    return 0;

fail:
    ds_deque_free(&deque);
    return 1;
}
