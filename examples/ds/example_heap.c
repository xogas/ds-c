#include <stddef.h>
#include <stdio.h>

#include "ds/heap.h"
#include "status.h"

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int a = *(const int *)lhs;
    int b = *(const int *)rhs;
    return (a > b) - (a < b);
}

int main(void) {
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, nullptr);

    int values[] = { 5, 1, 4, 2, 3 };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        if (ds_heap_push(&heap, &values[i]) != DS_OK) {
            ds_heap_free(&heap);
            return 1;
        }
    }

    int top = 0;
    if (!ds_heap_peek(&heap, &top)) {
        ds_heap_free(&heap);
        return 1;
    }
    printf("heap (%zu), top %d\n", ds_heap_len(&heap), top);

    printf("popped:");
    int value = 0;
    while (ds_heap_pop(&heap, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    ds_heap_free(&heap);
    return 0;
}
