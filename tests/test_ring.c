#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/ring.h"
#include "ds-c/status.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_ring ring = { .data = nullptr, .cap = 0, .head = 0, .len = 0 };
    size_t size_cap = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
    TEST_ASSERT(ds_ring_init(&ring, SIZE_MAX) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ds_ring_init(&ring, max_cap + 1) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ring.data == nullptr);
    TEST_ASSERT(ring.cap == 0);
    TEST_ASSERT(ring.head == 0);
    TEST_ASSERT(ring.len == 0);

    TEST_ASSERT(ds_ring_init(&ring, 4) == DS_OK);
    TEST_ASSERT(ring.cap == 4);
    TEST_ASSERT(ring.head == 0);
    TEST_ASSERT(ring.len == 0);
    TEST_ASSERT(ring.data != nullptr);

    int32_t out = -1;
    TEST_ASSERT(!ds_ring_pop(&ring, &out));
    TEST_ASSERT(!ds_ring_peek(&ring, &out));
    TEST_ASSERT(out == -1);
    const struct ds_ring *const_ring = &ring;
    TEST_ASSERT(!ds_ring_peek(const_ring, &out));
    TEST_ASSERT(out == -1);

    ds_ring_free(&ring);
    TEST_ASSERT(ring.data == nullptr);
    TEST_ASSERT(ring.cap == 0);
    TEST_ASSERT(ring.head == 0);
    TEST_ASSERT(ring.len == 0);
    ds_ring_free(&ring);
}

TEST(test_fifo_and_wrap) {
    struct ds_ring ring;
    TEST_ASSERT(ds_ring_init(&ring, 3) == DS_OK);

    TEST_ASSERT(ds_ring_push(&ring, 1) == DS_OK);
    TEST_ASSERT(ds_ring_push(&ring, 2) == DS_OK);
    TEST_ASSERT(ds_ring_push(&ring, 3) == DS_OK);
    TEST_ASSERT(ds_ring_push(&ring, 4) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ring.len == 3);

    int32_t out = 0;
    TEST_ASSERT(ds_ring_peek(&ring, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_ring_pop(&ring, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ring.head == 1);

    TEST_ASSERT(ds_ring_push(&ring, 4) == DS_OK);
    TEST_ASSERT(ring.len == 3);
    int32_t expected[] = { 2, 3, 4 };
    for (size_t i = 0; i < 3; i++) {
        TEST_ASSERT(ds_ring_peek(&ring, &out));
        TEST_ASSERT(out == expected[i]);
        TEST_ASSERT(ds_ring_pop(&ring, &out));
        TEST_ASSERT(out == expected[i]);
    }
    TEST_ASSERT(ring.len == 0);
    TEST_ASSERT(ring.head == 0);
    TEST_ASSERT(!ds_ring_pop(&ring, &out));
    ds_ring_free(&ring);
}

TEST(test_clear_and_many_cycles) {
    struct ds_ring ring;
    TEST_ASSERT(ds_ring_init(&ring, 5) == DS_OK);

    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_ring_push(&ring, i) == DS_OK);
        if (i >= 2) {
            int32_t out = 0;
            TEST_ASSERT(ds_ring_pop(&ring, &out));
            TEST_ASSERT(out == i - 2);
        }
    }
    int32_t out = 0;
    TEST_ASSERT(ds_ring_pop(&ring, &out));
    TEST_ASSERT(out == 98);
    TEST_ASSERT(ds_ring_pop(&ring, &out));
    TEST_ASSERT(out == 99);
    TEST_ASSERT(ring.len == 0);
    TEST_ASSERT(ring.head == 0);

    for (int32_t i = 1; i <= 3; i++) {
        TEST_ASSERT(ds_ring_push(&ring, i) == DS_OK);
    }
    TEST_ASSERT(ds_ring_pop(&ring, &out));
    TEST_ASSERT(out == 1);
    ds_ring_clear(&ring);
    TEST_ASSERT(ring.len == 0);
    TEST_ASSERT(ring.head == 0);
    TEST_ASSERT(ds_ring_push(&ring, 7) == DS_OK);
    TEST_ASSERT(ds_ring_peek(&ring, &out));
    TEST_ASSERT(out == 7);
    TEST_ASSERT(ds_ring_pop(&ring, &out));
    TEST_ASSERT(out == 7);
    ds_ring_free(&ring);
}

int main(void) {
    struct test_state state = { 0 };
    printf("ring tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_fifo_and_wrap);
    RUN_TEST(&state, test_clear_and_many_cycles);
    TEST_SUMMARY(&state);
}
