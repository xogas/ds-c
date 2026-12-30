#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/heap.h"
#include "ds-c/status.h"

static int fill_heap(struct ds_heap *heap) {
    int32_t values[] = { 5, 1, 4, 2, 3 };
    for (size_t i = 0; i < 5; i++) {
        if (ds_heap_push(heap, values[i]) != DS_OK) {
            return 1;
        }
    }
    return 0;
}

static void print_and_pop(struct ds_heap *heap, const char *name) {
    printf("%s (%zu):", name, heap->len);
    for (size_t i = 0; i < heap->len; i++) {
        printf(" %" PRId32, heap->data[i]);
    }
    printf("\n");
    printf("popped:");
    int32_t out = 0;
    while (ds_heap_pop(heap, &out)) {
        printf(" %" PRId32, out);
    }
    printf("\n");
}

int main() {
    struct ds_heap min_heap;
    ds_heap_init(&min_heap, DS_HEAP_MIN);
    if (fill_heap(&min_heap) != 0) {
        ds_heap_free(&min_heap);
        return 1;
    }
    print_and_pop(&min_heap, "min heap");
    ds_heap_free(&min_heap);

    struct ds_heap max_heap;
    ds_heap_init(&max_heap, DS_HEAP_MAX);
    if (fill_heap(&max_heap) != 0) {
        ds_heap_free(&max_heap);
        return 1;
    }
    print_and_pop(&max_heap, "max heap");
    ds_heap_free(&max_heap);
    return 0;
}
