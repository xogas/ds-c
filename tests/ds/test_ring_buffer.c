#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds/ring_buffer.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_RING_BUFFER_DEFINE(int_ring, int);
DS_RING_BUFFER_DEFINE(pair_ring, struct pair);
DS_RING_BUFFER_DEFINE(int_ptr_ring, int *);

TEST(test_init_and_empty) {
    int_ring ring;
    int_ring_init(&ring);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(int_ring_cap(&ring) == 0);
    CHECK(ring.base.data == nullptr);
    CHECK(ring.base.head == 0);

    int_ring_clear(&ring);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(int_ring_cap(&ring) == 0);
    CHECK(int_ring_reserve(&ring, 0) == DS_OK);
    CHECK(int_ring_cap(&ring) == 0);

    int_ring_free(&ring);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(int_ring_cap(&ring) == 0);
    CHECK(ring.base.data == nullptr);
    int_ring_free(&ring);
}

TEST(test_push_pop_and_peek) {
    int_ring ring;
    int_ring_init(&ring);

    CHECK(int_ring_push(&ring, 1) == DS_OK);
    CHECK(int_ring_push(&ring, 2) == DS_OK);
    CHECK(int_ring_push(&ring, 3) == DS_OK);
    CHECK(int_ring_len(&ring) == 3);
    CHECK(int_ring_peek(&ring) == 1);
    CHECK(int_ring_len(&ring) == 3);
    CHECK(int_ring_pop(&ring) == 1);
    CHECK(int_ring_peek(&ring) == 2);
    CHECK(int_ring_pop(&ring) == 2);
    CHECK(int_ring_pop(&ring) == 3);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(ring.base.head == 0);
    CHECK(int_ring_push(&ring, 4) == DS_OK);
    CHECK(int_ring_pop(&ring) == 4);

    int_ring_free(&ring);
}

TEST(test_double_ended) {
    int_ring ring;
    int_ring_init(&ring);

    CHECK(int_ring_push(&ring, 1) == DS_OK);
    CHECK(int_ring_push_front(&ring, 0) == DS_OK);
    CHECK(int_ring_len(&ring) == 2);
    CHECK(int_ring_peek(&ring) == 0);
    CHECK(int_ring_peek_back(&ring) == 1);
    CHECK(int_ring_pop_back(&ring) == 1);
    CHECK(int_ring_peek(&ring) == 0);
    CHECK(int_ring_push_front(&ring, -1) == DS_OK);
    CHECK(int_ring_push(&ring, 2) == DS_OK);
    CHECK(int_ring_pop(&ring) == -1);
    CHECK(int_ring_pop(&ring) == 0);
    CHECK(int_ring_pop_back(&ring) == 2);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(ring.base.head == 0);

    for (int v = 0; v < 6; v++) {
        CHECK(int_ring_push(&ring, v) == DS_OK);
    }
    for (int v = 0; v < 4; v++) {
        CHECK(int_ring_pop(&ring) == v);
    }
    CHECK(int_ring_push_front(&ring, 3) == DS_OK);
    CHECK(int_ring_push(&ring, 6) == DS_OK);
    CHECK(int_ring_peek(&ring) == 3);
    CHECK(int_ring_peek_back(&ring) == 6);
    CHECK(int_ring_pop_back(&ring) == 6);
    CHECK(int_ring_pop(&ring) == 3);
    CHECK(int_ring_pop(&ring) == 4);
    CHECK(int_ring_pop(&ring) == 5);
    CHECK(int_ring_len(&ring) == 0);

    for (int v = 0; v < 8; v++) {
        CHECK(int_ring_push(&ring, v) == DS_OK);
    }
    CHECK(int_ring_push_front(&ring, -1) == DS_OK);
    CHECK(int_ring_len(&ring) == 9);
    CHECK(int_ring_peek(&ring) == -1);
    CHECK(int_ring_peek_back(&ring) == 7);
    CHECK(int_ring_pop(&ring) == -1);
    for (int v = 0; v < 8; v++) {
        CHECK(int_ring_pop(&ring) == v);
    }
    CHECK(int_ring_len(&ring) == 0);
    int_ring_free(&ring);
}

TEST(test_wrap_and_growth) {
    int_ring ring;
    int_ring_init(&ring);

    for (int value = 0; value < 6; value++) {
        CHECK(int_ring_push(&ring, value) == DS_OK);
    }
    CHECK(int_ring_cap(&ring) == 8);
    for (int value = 0; value < 4; value++) {
        CHECK(int_ring_pop(&ring) == value);
    }
    CHECK(int_ring_len(&ring) == 2);

    for (int value = 6; value < 12; value++) {
        CHECK(int_ring_push(&ring, value) == DS_OK);
    }
    CHECK(int_ring_len(&ring) == 8);
    CHECK(int_ring_cap(&ring) == 8);
    CHECK(int_ring_reserve(&ring, 20) == DS_OK);
    CHECK(int_ring_cap(&ring) >= 20);
    for (int value = 4; value < 12; value++) {
        CHECK(int_ring_pop(&ring) == value);
    }
    CHECK(int_ring_len(&ring) == 0);

    for (int value = 0; value < 100; value++) {
        CHECK(int_ring_push(&ring, value) == DS_OK);
    }
    CHECK(int_ring_cap(&ring) >= 100);
    for (int value = 0; value < 100; value++) {
        CHECK(int_ring_pop(&ring) == value);
    }
    CHECK(int_ring_len(&ring) == 0);

    int_ring_free(&ring);
}

TEST(test_capacity_and_clear) {
    int_ring ring;
    int_ring_init(&ring);

    CHECK(int_ring_reserve(&ring, 10) == DS_OK);
    CHECK(int_ring_cap(&ring) == 16);
    size_t cap_before = int_ring_cap(&ring);
    CHECK(int_ring_reserve(&ring, 5) == DS_OK);
    CHECK(int_ring_cap(&ring) == cap_before);

    for (int value = 0; value < 5; value++) {
        CHECK(int_ring_push(&ring, value) == DS_OK);
    }
    CHECK(int_ring_pop(&ring) == 0);
    CHECK(int_ring_len(&ring) == 4);
    int_ring_clear(&ring);
    CHECK(int_ring_len(&ring) == 0);
    CHECK(int_ring_cap(&ring) == cap_before);
    CHECK(ring.base.head == 0);
    CHECK(int_ring_push(&ring, 42) == DS_OK);
    CHECK(int_ring_peek(&ring) == 42);
    CHECK(int_ring_pop(&ring) == 42);
    CHECK(int_ring_len(&ring) == 0);

    int_ring_free(&ring);
}

TEST(test_overflow) {
    int_ring ring;
    int_ring_init(&ring);
    CHECK(int_ring_push(&ring, 1) == DS_OK);
    CHECK(int_ring_len(&ring) == 1);

    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
    CHECK(int_ring_reserve(&ring, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(int_ring_reserve(&ring, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    CHECK(int_ring_reserve(&ring, max_cap + 1) == DS_ERR_OVERFLOW);
    CHECK(int_ring_cap(&ring) == 8);
    CHECK(int_ring_len(&ring) == 1);
    CHECK(int_ring_peek(&ring) == 1);
    int_ring_free(&ring);

    int_ring huge;
    int_ring_init(&huge);
    CHECK(int_ring_reserve(&huge, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(int_ring_cap(&huge) == 0);
    int_ring_free(&huge);
}

TEST(test_typed_elements) {
    pair_ring pairs;
    pair_ring_init(&pairs);
    struct pair first = { .a = 1, .b = 2 };
    struct pair second = { .a = 3, .b = 4 };
    CHECK(pair_ring_push(&pairs, first) == DS_OK);
    CHECK(pair_ring_push(&pairs, second) == DS_OK);
    struct pair peeked = pair_ring_peek(&pairs);
    CHECK(peeked.a == 1);
    CHECK(peeked.b == 2);
    struct pair popped = pair_ring_pop(&pairs);
    CHECK(popped.a == 1);
    CHECK(popped.b == 2);
    popped = pair_ring_pop(&pairs);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    pair_ring_free(&pairs);

    int_ptr_ring pointers;
    int_ptr_ring_init(&pointers);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(int_ptr_ring_push(&pointers, pa) == DS_OK);
    CHECK(int_ptr_ring_push(&pointers, pb) == DS_OK);
    CHECK(int_ptr_ring_push(&pointers, nullptr) == DS_OK);
    CHECK(int_ptr_ring_peek(&pointers) == pa);
    CHECK(int_ptr_ring_pop(&pointers) == pa);
    CHECK(int_ptr_ring_pop(&pointers) == pb);
    CHECK(int_ptr_ring_pop(&pointers) == nullptr);
    int_ptr_ring_free(&pointers);
}

TEST(test_direct_runtime_api) {
    ds_ring_buffer rb;
    ds_ring_buffer_init(&rb, sizeof(int));
    int first = 1;
    int second = 2;
    int third = 3;
    int out = 0;

    CHECK(ds_ring_buffer_push(&rb, &first) == DS_OK);
    CHECK(ds_ring_buffer_push(&rb, &second) == DS_OK);
    CHECK(ds_ring_buffer_len(&rb) == 2);
    CHECK(ds_ring_buffer_peek(&rb, &out) == (void *)&out);
    CHECK(out == 1);
    CHECK(ds_ring_buffer_pop(&rb, &out) == (void *)&out);
    CHECK(out == 1);
    CHECK(ds_ring_buffer_pop(&rb, &out) == (void *)&out);
    CHECK(out == 2);
    CHECK(ds_ring_buffer_len(&rb) == 0);
    ds_ring_buffer_clear(&rb);
    CHECK(ds_ring_buffer_len(&rb) == 0);
    CHECK(ds_ring_buffer_reserve(&rb, 4) == DS_OK);
    CHECK(ds_ring_buffer_cap(&rb) == 8);

    CHECK(ds_ring_buffer_push(&rb, &first) == DS_OK);
    CHECK(ds_ring_buffer_push_front(&rb, &third) == DS_OK);
    CHECK(ds_ring_buffer_peek(&rb, &out) == (void *)&out);
    CHECK(out == 3);
    CHECK(ds_ring_buffer_peek_back(&rb, &out) == (void *)&out);
    CHECK(out == 1);
    CHECK(ds_ring_buffer_pop_back(&rb, &out) == (void *)&out);
    CHECK(out == 1);
    CHECK(ds_ring_buffer_pop(&rb, &out) == (void *)&out);
    CHECK(out == 3);
    ds_ring_buffer_free(&rb);
}

int main(void) {
    test_state ts = { 0 };
    printf("ring_buffer tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_peek);
    RUN_TEST(&ts, test_double_ended);
    RUN_TEST(&ts, test_wrap_and_growth);
    RUN_TEST(&ts, test_capacity_and_clear);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
