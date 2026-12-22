#include <stddef.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/queue.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_QUEUE_DEFINE(int_queue, int);
DS_QUEUE_DEFINE(pair_queue, struct pair);

TEST(test_init_and_empty) {
    int_queue q;
    int_queue_init(&q);
    CHECK(int_queue_len(&q) == 0);
    CHECK(int_queue_is_empty(&q));

    int_queue_clear(&q);
    CHECK(int_queue_len(&q) == 0);

    int_queue_free(&q);
    CHECK(int_queue_len(&q) == 0);
    CHECK(int_queue_is_empty(&q));
    int_queue_free(&q);
}

TEST(test_fifo_and_wrap) {
    int_queue q;
    int_queue_init(&q);
    for (int i = 1; i <= 8; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
    }
    CHECK(int_queue_len(&q) == 8);
    CHECK(int_queue_peek(&q) == 1);
    CHECK(int_queue_pop(&q) == 1);
    CHECK(int_queue_pop(&q) == 2);
    CHECK(int_queue_push(&q, 9) == DS_OK);
    CHECK(int_queue_push(&q, 10) == DS_OK);
    CHECK(int_queue_peek(&q) == 3);
    CHECK(int_queue_push(&q, 11) == DS_OK);
    CHECK(int_queue_len(&q) == 9);
    for (int i = 3; i <= 11; i++) {
        CHECK(int_queue_pop(&q) == i);
    }
    CHECK(int_queue_is_empty(&q));

    int_queue_clear(&q);
    CHECK(int_queue_len(&q) == 0);
    CHECK(int_queue_push(&q, 7) == DS_OK);
    CHECK(int_queue_peek(&q) == 7);
    CHECK(int_queue_pop(&q) == 7);
    int_queue_free(&q);
}

TEST(test_typed_elements) {
    pair_queue pairs;
    pair_queue_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_queue_push(&pairs, p1) == DS_OK);
    CHECK(pair_queue_push(&pairs, p2) == DS_OK);
    const pair_queue *cpairs = &pairs;
    struct pair front = pair_queue_peek(cpairs);
    CHECK(front.a == 1);
    CHECK(front.b == 2);
    struct pair popped = pair_queue_pop(&pairs);
    CHECK(popped.a == 1);
    CHECK(popped.b == 2);
    popped = pair_queue_pop(&pairs);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    pair_queue_free(&pairs);
}

TEST(test_direct_runtime_api) {
    ds_queue q;
    ds_queue_init(&q, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    int out = 0;
    CHECK(ds_queue_push(&q, &a) == DS_OK);
    CHECK(ds_queue_push(&q, &b) == DS_OK);
    CHECK(ds_queue_len(&q) == 2);
    CHECK(ds_queue_peek(&q, &out) == &out);
    CHECK(out == 1);
    CHECK(ds_queue_pop(&q, &out) == &out);
    CHECK(out == 1);
    CHECK(ds_queue_pop(&q, &out) == &out);
    CHECK(out == 2);
    CHECK(ds_queue_is_empty(&q));
    ds_queue_free(&q);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_queue q;
    int_queue_init_with(&q, &alloc);
    for (int i = 1; i <= 8; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
    }
    CHECK(int_queue_len(&q) == 8);
    CHECK(int_queue_peek(&q) == 1);
    size_t live_before = st.live_bytes;

    st.fail_alloc = true;
    CHECK(int_queue_push(&q, 9) == DS_ERR_NOMEM);
    CHECK(int_queue_len(&q) == 8);
    CHECK(int_queue_peek(&q) == 1);
    CHECK(st.live_bytes == live_before);

    st.fail_alloc = false;
    CHECK(int_queue_push(&q, 9) == DS_OK);
    CHECK(int_queue_len(&q) == 9);
    for (int i = 1; i <= 9; i++) {
        CHECK(int_queue_pop(&q) == i);
    }
    CHECK(int_queue_is_empty(&q));
    int_queue_free(&q);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("queue tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_fifo_and_wrap);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
