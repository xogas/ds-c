#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/heap.h"
#include "ds-c/status.h"
#include "test.h"

static bool heap_order_valid(const struct ds_heap *heap) {
    for (size_t i = 1; i < heap->len; i++) {
        int32_t parent = heap->data[(i - 1) / 2];
        int32_t child = heap->data[i];
        if (heap->order == DS_HEAP_MIN) {
            if (parent > child) {
                return false;
            }
        } else {
            if (parent < child) {
                return false;
            }
        }
    }
    return true;
}

TEST(test_init_and_empty) {
    struct ds_heap heap;
    ds_heap_init(&heap, DS_HEAP_MIN);
    TEST_ASSERT(heap.len == 0);
    TEST_ASSERT(heap.cap == 0);
    TEST_ASSERT(heap.data == nullptr);
    TEST_ASSERT(heap.order == DS_HEAP_MIN);

    int32_t out = -1;
    TEST_ASSERT(!ds_heap_pop(&heap, &out));
    TEST_ASSERT(!ds_heap_peek(&heap, &out));
    TEST_ASSERT(out == -1);

    ds_heap_clear(&heap);
    TEST_ASSERT(heap.len == 0);
    ds_heap_free(&heap);
    TEST_ASSERT(heap.data == nullptr);
    TEST_ASSERT(heap.len == 0);
    TEST_ASSERT(heap.cap == 0);
    ds_heap_free(&heap);

    ds_heap_init(&heap, DS_HEAP_MAX);
    TEST_ASSERT(heap.order == DS_HEAP_MAX);
    ds_heap_free(&heap);
}

TEST(test_min_heap) {
    struct ds_heap heap;
    ds_heap_init(&heap, DS_HEAP_MIN);

    int32_t values[] = { 5, 3, 8, 1, 9, 2, 7 };
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_heap_push(&heap, values[i]) == DS_OK);
        TEST_ASSERT(heap_order_valid(&heap));
    }
    TEST_ASSERT(heap.len == 7);

    int32_t out = 0;
    TEST_ASSERT(ds_heap_peek(&heap, &out));
    TEST_ASSERT(out == 1);
    const struct ds_heap *cheap = &heap;
    TEST_ASSERT(ds_heap_peek(cheap, &out));
    TEST_ASSERT(out == 1);

    TEST_ASSERT(ds_heap_push(&heap, 4) == DS_OK);
    TEST_ASSERT(ds_heap_push(&heap, 4) == DS_OK);
    int32_t expected[] = { 1, 2, 3, 4, 4, 5, 7, 8, 9 };
    for (size_t i = 0; i < 9; i++) {
        TEST_ASSERT(ds_heap_pop(&heap, &out));
        TEST_ASSERT(out == expected[i]);
        TEST_ASSERT(heap_order_valid(&heap));
    }
    TEST_ASSERT(heap.len == 0);
    TEST_ASSERT(!ds_heap_pop(&heap, &out));
    TEST_ASSERT(!ds_heap_peek(&heap, &out));
    ds_heap_free(&heap);
}

TEST(test_max_heap) {
    struct ds_heap heap;
    ds_heap_init(&heap, DS_HEAP_MAX);

    int32_t values[] = { 5, 3, 8, 1, 9, 2, 7, 8 };
    for (size_t i = 0; i < 8; i++) {
        TEST_ASSERT(ds_heap_push(&heap, values[i]) == DS_OK);
        TEST_ASSERT(heap_order_valid(&heap));
    }

    int32_t out = 0;
    TEST_ASSERT(ds_heap_peek(&heap, &out));
    TEST_ASSERT(out == 9);
    int32_t expected[] = { 9, 8, 8, 7, 5, 3, 2, 1 };
    for (size_t i = 0; i < 8; i++) {
        TEST_ASSERT(ds_heap_pop(&heap, &out));
        TEST_ASSERT(out == expected[i]);
        TEST_ASSERT(heap_order_valid(&heap));
    }
    TEST_ASSERT(heap.len == 0);
    TEST_ASSERT(!ds_heap_pop(&heap, &out));
    ds_heap_free(&heap);
}

TEST(test_growth_and_clear) {
    struct ds_heap heap;
    ds_heap_init(&heap, DS_HEAP_MIN);
    for (int32_t i = 0; i < 8; i++) {
        TEST_ASSERT(ds_heap_push(&heap, 100 - i) == DS_OK);
    }
    TEST_ASSERT(heap.cap == 8);
    TEST_ASSERT(ds_heap_push(&heap, 92) == DS_OK);
    TEST_ASSERT(heap.cap == 16);

    for (int32_t i = 9; i < 100; i++) {
        TEST_ASSERT(ds_heap_push(&heap, 100 - i) == DS_OK);
    }
    TEST_ASSERT(heap.len == 100);
    TEST_ASSERT(heap.cap >= 100);
    TEST_ASSERT(heap_order_valid(&heap));

    int32_t out = 0;
    for (int32_t i = 1; i <= 100; i++) {
        TEST_ASSERT(ds_heap_pop(&heap, &out));
        TEST_ASSERT(out == i);
    }
    TEST_ASSERT(heap.len == 0);
    size_t cap_before = heap.cap;

    TEST_ASSERT(ds_heap_push(&heap, 3) == DS_OK);
    TEST_ASSERT(ds_heap_push(&heap, 1) == DS_OK);
    TEST_ASSERT(ds_heap_push(&heap, 2) == DS_OK);
    ds_heap_clear(&heap);
    TEST_ASSERT(heap.len == 0);
    TEST_ASSERT(heap.cap == cap_before);
    TEST_ASSERT(heap.data != nullptr);
    TEST_ASSERT(!ds_heap_peek(&heap, &out));

    TEST_ASSERT(ds_heap_push(&heap, 7) == DS_OK);
    TEST_ASSERT(ds_heap_pop(&heap, &out));
    TEST_ASSERT(out == 7);
    ds_heap_free(&heap);
}

int main(void) {
    struct test_state state = { 0 };
    printf("heap tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_min_heap);
    RUN_TEST(&state, test_max_heap);
    RUN_TEST(&state, test_growth_and_clear);
    TEST_SUMMARY(&state);
}
