#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "adt/queue.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_QUEUE_DEFINE(int_queue, int);
DS_QUEUE_DEFINE(pair_queue, struct pair);
DS_QUEUE_DEFINE(int_ptr_queue, int *);

TEST(test_init_and_empty) {
    int_queue q;
    int_queue_init(&q);
    CHECK(int_queue_len(&q) == 0);

    int out = -1;
    CHECK(!int_queue_pop(&q, &out));
    CHECK(out == -1);
    CHECK(!int_queue_peek(&q, &out));
    CHECK(out == -1);
    CHECK(int_queue_len(&q) == 0);

    int_queue_clear(&q);
    CHECK(int_queue_len(&q) == 0);
    int_queue_free(&q);
    CHECK(int_queue_len(&q) == 0);
    int_queue_free(&q);
}

TEST(test_push_pop_peek) {
    int_queue q;
    int_queue_init(&q);

    for (int i = 0; i < 5; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
        CHECK(int_queue_len(&q) == (size_t)i + 1);
    }

    int out = -1;
    CHECK(int_queue_peek(&q, &out));
    CHECK(out == 0);
    CHECK(int_queue_len(&q) == 5);
    CHECK(int_queue_peek(&q, &out));
    CHECK(out == 0);

    for (int i = 0; i < 5; i++) {
        CHECK(int_queue_pop(&q, &out));
        CHECK(out == i);
        CHECK(int_queue_len(&q) == (size_t)(4 - i));
    }
    CHECK(!int_queue_pop(&q, &out));
    CHECK(out == 4);

    CHECK(int_queue_push(&q, 42) == DS_OK);
    CHECK(int_queue_push(&q, 43) == DS_OK);
    CHECK(int_queue_len(&q) == 2);
    CHECK(int_queue_peek(&q, &out));
    CHECK(out == 42);
    CHECK(int_queue_pop(&q, &out));
    CHECK(out == 42);
    CHECK(int_queue_peek(&q, &out));
    CHECK(out == 43);

    int_queue_clear(&q);
    CHECK(int_queue_len(&q) == 0);
    CHECK(!int_queue_pop(&q, &out));
    int_queue_free(&q);
}

TEST(test_growth_and_wrap) {
    int_queue q;
    int_queue_init(&q);

    for (int i = 0; i < 10; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
    }
    int out = -1;
    for (int i = 0; i < 7; i++) {
        CHECK(int_queue_pop(&q, &out));
        CHECK(out == i);
    }
    CHECK(int_queue_len(&q) == 3);

    for (int i = 10; i < 110; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
    }
    CHECK(int_queue_len(&q) == 103);
    for (int i = 7; i < 110; i++) {
        CHECK(int_queue_pop(&q, &out));
        CHECK(out == i);
    }
    CHECK(int_queue_len(&q) == 0);
    CHECK(!int_queue_pop(&q, &out));

    for (int i = 0; i < 1000; i++) {
        CHECK(int_queue_push(&q, i) == DS_OK);
    }
    CHECK(int_queue_len(&q) == 1000);
    int_queue_clear(&q);
    CHECK(int_queue_len(&q) == 0);
    CHECK(int_queue_push(&q, -1) == DS_OK);
    CHECK(int_queue_peek(&q, &out));
    CHECK(out == -1);
    int_queue_free(&q);
}

TEST(test_typed_elements) {
    pair_queue pq;
    pair_queue_init(&pq);
    struct pair p1 = { .a = 1, .b = 2 };
    struct pair p2 = { .a = 3, .b = 4 };
    CHECK(pair_queue_push(&pq, p1) == DS_OK);
    CHECK(pair_queue_push(&pq, p2) == DS_OK);
    struct pair out;
    CHECK(pair_queue_peek(&pq, &out));
    CHECK(out.a == 1);
    CHECK(out.b == 2);
    CHECK(pair_queue_pop(&pq, &out));
    CHECK(out.a == 1);
    CHECK(out.b == 2);
    CHECK(pair_queue_pop(&pq, &out));
    CHECK(out.a == 3);
    CHECK(out.b == 4);
    CHECK(!pair_queue_pop(&pq, &out));
    pair_queue_free(&pq);

    int_ptr_queue ptrs;
    int_ptr_queue_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(int_ptr_queue_push(&ptrs, pa) == DS_OK);
    CHECK(int_ptr_queue_push(&ptrs, pb) == DS_OK);
    CHECK(int_ptr_queue_push(&ptrs, nullptr) == DS_OK);
    int *outp = nullptr;
    CHECK(int_ptr_queue_peek(&ptrs, &outp));
    CHECK(outp == pa);
    CHECK(int_ptr_queue_pop(&ptrs, &outp));
    CHECK(outp == pa);
    CHECK(int_ptr_queue_pop(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_queue_pop(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(!int_ptr_queue_pop(&ptrs, &outp));
    int_ptr_queue_free(&ptrs);
}

TEST(test_direct_runtime_api) {
    ds_queue q;
    ds_queue_init(&q, sizeof(int));
    int a = 1;
    int b = 2;
    int c = 3;
    CHECK(ds_queue_push(&q, &a) == DS_OK);
    CHECK(ds_queue_push(&q, &b) == DS_OK);
    CHECK(ds_queue_push(&q, &c) == DS_OK);
    CHECK(ds_queue_len(&q) == 3);
    int out = 0;
    CHECK(ds_queue_peek(&q, &out));
    CHECK(out == 1);
    CHECK(ds_queue_pop(&q, &out));
    CHECK(out == 1);
    CHECK(ds_queue_pop(&q, &out));
    CHECK(out == 2);
    CHECK(ds_queue_pop(&q, &out));
    CHECK(out == 3);
    CHECK(!ds_queue_pop(&q, &out));
    ds_queue_clear(&q);
    CHECK(ds_queue_len(&q) == 0);
    ds_queue_free(&q);
    CHECK(ds_queue_len(&q) == 0);
}

int main(void) {
    test_state ts = { 0 };
    printf("queue tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_peek);
    RUN_TEST(&ts, test_growth_and_wrap);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
