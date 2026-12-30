#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/deque.h"
#include "ds-c/status.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_deque deque;
    ds_deque_init(&deque);
    TEST_ASSERT(deque.data == nullptr);
    TEST_ASSERT(deque.cap == 0);
    TEST_ASSERT(deque.head == 0);
    TEST_ASSERT(deque.len == 0);

    int32_t out = -1;
    TEST_ASSERT(!ds_deque_pop_front(&deque, &out));
    TEST_ASSERT(!ds_deque_pop_back(&deque, &out));
    TEST_ASSERT(!ds_deque_peek_front(&deque, &out));
    TEST_ASSERT(!ds_deque_peek_back(&deque, &out));
    TEST_ASSERT(out == -1);

    ds_deque_clear(&deque);
    TEST_ASSERT(deque.len == 0);
    ds_deque_free(&deque);
    TEST_ASSERT(deque.data == nullptr);
    TEST_ASSERT(deque.cap == 0);
    ds_deque_free(&deque);
}

TEST(test_ends_and_growth) {
    struct ds_deque deque;
    ds_deque_init(&deque);
    for (int32_t i = 0; i < 8; i++) {
        TEST_ASSERT(ds_deque_push_back(&deque, i) == DS_OK);
    }
    TEST_ASSERT(deque.cap == 8);
    TEST_ASSERT(deque.len == 8);

    int32_t out = 0;
    TEST_ASSERT(ds_deque_pop_front(&deque, &out));
    TEST_ASSERT(out == 0);
    TEST_ASSERT(ds_deque_pop_back(&deque, &out));
    TEST_ASSERT(out == 7);
    TEST_ASSERT(ds_deque_push_front(&deque, -1) == DS_OK);
    TEST_ASSERT(ds_deque_push_back(&deque, 8) == DS_OK);
    TEST_ASSERT(ds_deque_peek_front(&deque, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(ds_deque_peek_back(&deque, &out));
    TEST_ASSERT(out == 8);

    TEST_ASSERT(ds_deque_push_back(&deque, 9) == DS_OK);
    TEST_ASSERT(deque.cap == 16);
    TEST_ASSERT(deque.head == 0);
    TEST_ASSERT(deque.len == 9);
    const struct ds_deque *const_deque = &deque;
    TEST_ASSERT(ds_deque_peek_front(const_deque, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(ds_deque_peek_back(const_deque, &out));
    TEST_ASSERT(out == 9);

    int32_t expected[] = { -1, 1, 2, 3, 4, 5, 6, 8, 9 };
    for (size_t i = 0; i < 9; i++) {
        TEST_ASSERT(ds_deque_pop_front(&deque, &out));
        TEST_ASSERT(out == expected[i]);
    }
    TEST_ASSERT(deque.len == 0);
    TEST_ASSERT(deque.head == 0);
    TEST_ASSERT(!ds_deque_pop_front(&deque, &out));
    TEST_ASSERT(!ds_deque_pop_back(&deque, &out));
    ds_deque_free(&deque);
}

TEST(test_push_front_and_back) {
    struct ds_deque deque;
    ds_deque_init(&deque);
    TEST_ASSERT(ds_deque_push_front(&deque, 1) == DS_OK);
    TEST_ASSERT(ds_deque_push_front(&deque, 2) == DS_OK);
    TEST_ASSERT(ds_deque_push_front(&deque, 3) == DS_OK);
    int32_t out = 0;
    TEST_ASSERT(ds_deque_peek_front(&deque, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_deque_peek_back(&deque, &out));
    TEST_ASSERT(out == 1);

    TEST_ASSERT(ds_deque_pop_back(&deque, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_deque_pop_front(&deque, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_deque_pop_front(&deque, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(deque.len == 0);
    TEST_ASSERT(deque.head == 0);
    ds_deque_free(&deque);
}

int main(void) {
    struct test_state state = { 0 };
    printf("deque tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_ends_and_growth);
    RUN_TEST(&state, test_push_front_and_back);
    TEST_SUMMARY(&state);
}
