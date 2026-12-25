#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "adt/deque.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_DEQUE_DEFINE(int_deque, int);
DS_DEQUE_DEFINE(pair_deque, struct pair);
DS_DEQUE_DEFINE(int_ptr_deque, int *);

TEST(test_init_and_empty) {
    int_deque d;
    int_deque_init(&d);
    CHECK(int_deque_len(&d) == 0);

    int out = -1;
    CHECK(!int_deque_pop_front(&d, &out));
    CHECK(out == -1);
    CHECK(!int_deque_pop_back(&d, &out));
    CHECK(out == -1);
    CHECK(!int_deque_peek_front(&d, &out));
    CHECK(out == -1);
    CHECK(!int_deque_peek_back(&d, &out));
    CHECK(out == -1);
    CHECK(int_deque_len(&d) == 0);

    int_deque_clear(&d);
    CHECK(int_deque_len(&d) == 0);
    int_deque_free(&d);
    CHECK(int_deque_len(&d) == 0);
    int_deque_free(&d);
}

TEST(test_push_pop_both_ends) {
    int_deque d;
    int_deque_init(&d);

    CHECK(int_deque_push_back(&d, 2) == DS_OK);
    CHECK(int_deque_push_back(&d, 3) == DS_OK);
    CHECK(int_deque_push_front(&d, 1) == DS_OK);
    CHECK(int_deque_len(&d) == 3);

    int out = -1;
    CHECK(int_deque_peek_front(&d, &out));
    CHECK(out == 1);
    CHECK(int_deque_peek_back(&d, &out));
    CHECK(out == 3);
    CHECK(int_deque_len(&d) == 3);

    CHECK(int_deque_push_front(&d, 0) == DS_OK);
    CHECK(int_deque_push_back(&d, 4) == DS_OK);
    CHECK(int_deque_len(&d) == 5);
    CHECK(int_deque_pop_front(&d, &out));
    CHECK(out == 0);
    CHECK(int_deque_pop_back(&d, &out));
    CHECK(out == 4);
    CHECK(int_deque_pop_front(&d, &out));
    CHECK(out == 1);
    CHECK(int_deque_pop_back(&d, &out));
    CHECK(out == 3);
    CHECK(int_deque_len(&d) == 1);
    CHECK(int_deque_peek_front(&d, &out));
    CHECK(out == 2);
    CHECK(int_deque_peek_back(&d, &out));
    CHECK(out == 2);
    CHECK(int_deque_pop_front(&d, &out));
    CHECK(out == 2);
    CHECK(int_deque_len(&d) == 0);
    CHECK(!int_deque_pop_front(&d, &out));
    CHECK(!int_deque_pop_back(&d, &out));
    CHECK(!int_deque_peek_front(&d, &out));
    CHECK(!int_deque_peek_back(&d, &out));

    int_deque_clear(&d);
    CHECK(int_deque_len(&d) == 0);
    CHECK(int_deque_push_front(&d, 7) == DS_OK);
    CHECK(int_deque_peek_front(&d, &out));
    CHECK(out == 7);
    CHECK(int_deque_pop_back(&d, &out));
    CHECK(out == 7);
    CHECK(int_deque_len(&d) == 0);
    int_deque_free(&d);
}

TEST(test_growth_and_wrap) {
    int_deque d;
    int_deque_init(&d);

    for (int v = 0; v < 6; v++) {
        CHECK(int_deque_push_back(&d, v) == DS_OK);
    }
    int out = -1;
    for (int v = 0; v < 5; v++) {
        CHECK(int_deque_pop_front(&d, &out));
        CHECK(out == v);
    }
    for (int v = 6; v <= 8; v++) {
        CHECK(int_deque_push_back(&d, v) == DS_OK);
    }
    for (int v = 4; v >= 1; v--) {
        CHECK(int_deque_push_front(&d, v) == DS_OK);
    }
    CHECK(int_deque_len(&d) == 8);

    CHECK(int_deque_push_front(&d, 0) == DS_OK);
    CHECK(int_deque_push_back(&d, 9) == DS_OK);
    CHECK(int_deque_len(&d) == 10);
    CHECK(int_deque_peek_front(&d, &out));
    CHECK(out == 0);
    CHECK(int_deque_peek_back(&d, &out));
    CHECK(out == 9);

    for (int v = 0; v < 5; v++) {
        CHECK(int_deque_pop_front(&d, &out));
        CHECK(out == v);
    }
    for (int v = 9; v >= 5; v--) {
        CHECK(int_deque_pop_back(&d, &out));
        CHECK(out == v);
    }
    CHECK(int_deque_len(&d) == 0);
    CHECK(!int_deque_pop_front(&d, &out));
    CHECK(!int_deque_pop_back(&d, &out));
    int_deque_free(&d);
}

TEST(test_typed_elements) {
    pair_deque pd;
    pair_deque_init(&pd);
    struct pair p0 = { .a = 0, .b = 1 };
    struct pair p1 = { .a = 2, .b = 3 };
    struct pair p2 = { .a = 4, .b = 5 };
    CHECK(pair_deque_push_back(&pd, p1) == DS_OK);
    CHECK(pair_deque_push_front(&pd, p0) == DS_OK);
    CHECK(pair_deque_push_back(&pd, p2) == DS_OK);
    struct pair out;
    CHECK(pair_deque_peek_front(&pd, &out));
    CHECK(out.a == 0);
    CHECK(out.b == 1);
    CHECK(pair_deque_peek_back(&pd, &out));
    CHECK(out.a == 4);
    CHECK(out.b == 5);
    CHECK(pair_deque_pop_front(&pd, &out));
    CHECK(out.a == 0);
    CHECK(out.b == 1);
    CHECK(pair_deque_pop_back(&pd, &out));
    CHECK(out.a == 4);
    CHECK(out.b == 5);
    CHECK(pair_deque_pop_front(&pd, &out));
    CHECK(out.a == 2);
    CHECK(out.b == 3);
    CHECK(!pair_deque_pop_front(&pd, &out));
    CHECK(!pair_deque_pop_back(&pd, &out));
    pair_deque_free(&pd);

    int_ptr_deque ptrs;
    int_ptr_deque_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    int *outp = nullptr;
    CHECK(int_ptr_deque_push_front(&ptrs, pa) == DS_OK);
    CHECK(int_ptr_deque_push_back(&ptrs, pb) == DS_OK);
    CHECK(int_ptr_deque_push_front(&ptrs, nullptr) == DS_OK);
    CHECK(int_ptr_deque_peek_front(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_deque_peek_back(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_deque_pop_front(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_deque_pop_back(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_deque_pop_front(&ptrs, &outp));
    CHECK(outp == pa);
    CHECK(!int_ptr_deque_pop_back(&ptrs, &outp));
    int_ptr_deque_free(&ptrs);
}

TEST(test_direct_runtime_api) {
    ds_deque d;
    ds_deque_init(&d, sizeof(int));
    int a = 1;
    int b = 2;
    int c = 3;
    CHECK(ds_deque_push_back(&d, &a) == DS_OK);
    CHECK(ds_deque_push_back(&d, &b) == DS_OK);
    CHECK(ds_deque_push_front(&d, &c) == DS_OK);
    CHECK(ds_deque_len(&d) == 3);
    int out = 0;
    CHECK(ds_deque_peek_front(&d, &out));
    CHECK(out == 3);
    CHECK(ds_deque_peek_back(&d, &out));
    CHECK(out == 2);
    CHECK(ds_deque_pop_front(&d, &out));
    CHECK(out == 3);
    CHECK(ds_deque_pop_back(&d, &out));
    CHECK(out == 2);
    CHECK(ds_deque_pop_front(&d, &out));
    CHECK(out == 1);
    CHECK(!ds_deque_pop_back(&d, &out));
    ds_deque_clear(&d);
    CHECK(ds_deque_len(&d) == 0);
    ds_deque_free(&d);
    CHECK(ds_deque_len(&d) == 0);
}

int main(void) {
    test_state ts = { 0 };
    printf("deque tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_both_ends);
    RUN_TEST(&ts, test_growth_and_wrap);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
