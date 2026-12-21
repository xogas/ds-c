#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/heap.h"
#include "ds-c/status.h"

static int compare_int(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    return (left > right) - (left < right);
}

int main(void) {
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), compare_int, nullptr, nullptr);
    const int values[] = {5, 1, 4, 2, 3};
    for (size_t i = 0; i < 5; i++) {
        if (ds_heap_push(&heap, &values[i]) != DS_OK) {
            ds_heap_free(&heap);
            return 1;
        }
    }

    int top = 0;
    ds_heap_peek(&heap, &top);
    printf("len=%zu cap=%zu peek=%d\n", ds_heap_len(&heap), ds_heap_cap(&heap), top);
    printf("pop:");
    while (!ds_heap_is_empty(&heap)) {
        int value = 0;
        ds_heap_pop(&heap, &value);
        printf(" %d", value);
    }
    printf("\n");
    ds_heap_free(&heap);
    return 0;
}
