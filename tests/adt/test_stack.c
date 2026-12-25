#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "adt/stack.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_STACK_DEFINE(int_stack, int);
DS_STACK_DEFINE(pair_stack, struct pair);
DS_STACK_DEFINE(int_ptr_stack, int *);

TEST(test_init_and_empty) {
    int_stack s;
    int_stack_init(&s);
    CHECK(int_stack_len(&s) == 0);

    int out = -1;
    CHECK(!int_stack_pop(&s, &out));
    CHECK(out == -1);
    CHECK(!int_stack_peek(&s, &out));
    CHECK(out == -1);
    CHECK(int_stack_len(&s) == 0);

    int_stack_clear(&s);
    CHECK(int_stack_len(&s) == 0);
    int_stack_free(&s);
    CHECK(int_stack_len(&s) == 0);
    int_stack_free(&s);
}

TEST(test_push_pop_peek) {
    int_stack s;
    int_stack_init(&s);

    for (int i = 0; i < 5; i++) {
        CHECK(int_stack_push(&s, i) == DS_OK);
        CHECK(int_stack_len(&s) == (size_t)i + 1);
    }

    int out = -1;
    CHECK(int_stack_peek(&s, &out));
    CHECK(out == 4);
    CHECK(int_stack_len(&s) == 5);
    CHECK(int_stack_peek(&s, &out));
    CHECK(out == 4);

    for (int i = 4; i >= 0; i--) {
        CHECK(int_stack_pop(&s, &out));
        CHECK(out == i);
        CHECK(int_stack_len(&s) == (size_t)i);
    }
    CHECK(!int_stack_pop(&s, &out));
    CHECK(out == 0);

    CHECK(int_stack_push(&s, 42) == DS_OK);
    CHECK(int_stack_len(&s) == 1);
    CHECK(int_stack_peek(&s, &out));
    CHECK(out == 42);
    CHECK(int_stack_push(&s, 43) == DS_OK);
    CHECK(int_stack_peek(&s, &out));
    CHECK(out == 43);

    int_stack_clear(&s);
    CHECK(int_stack_len(&s) == 0);
    CHECK(!int_stack_pop(&s, &out));
    int_stack_free(&s);
}

TEST(test_growth) {
    int_stack s;
    int_stack_init(&s);

    for (int i = 0; i < 1000; i++) {
        CHECK(int_stack_push(&s, i) == DS_OK);
    }
    CHECK(int_stack_len(&s) == 1000);
    int out = -1;
    for (int i = 999; i >= 0; i--) {
        CHECK(int_stack_pop(&s, &out));
        CHECK(out == i);
    }
    CHECK(int_stack_len(&s) == 0);

    for (int i = 0; i < 1000; i++) {
        CHECK(int_stack_push(&s, i) == DS_OK);
    }
    CHECK(int_stack_len(&s) == 1000);
    int_stack_clear(&s);
    CHECK(int_stack_len(&s) == 0);
    CHECK(int_stack_push(&s, -1) == DS_OK);
    CHECK(int_stack_peek(&s, &out));
    CHECK(out == -1);
    int_stack_free(&s);
}

TEST(test_typed_elements) {
    pair_stack ps;
    pair_stack_init(&ps);
    struct pair p1 = { .a = 1, .b = 2 };
    struct pair p2 = { .a = 3, .b = 4 };
    CHECK(pair_stack_push(&ps, p1) == DS_OK);
    CHECK(pair_stack_push(&ps, p2) == DS_OK);
    struct pair out;
    CHECK(pair_stack_peek(&ps, &out));
    CHECK(out.a == 3);
    CHECK(out.b == 4);
    CHECK(pair_stack_pop(&ps, &out));
    CHECK(out.a == 3);
    CHECK(out.b == 4);
    CHECK(pair_stack_pop(&ps, &out));
    CHECK(out.a == 1);
    CHECK(out.b == 2);
    CHECK(!pair_stack_pop(&ps, &out));
    pair_stack_free(&ps);

    int_ptr_stack ptrs;
    int_ptr_stack_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(int_ptr_stack_push(&ptrs, pa) == DS_OK);
    CHECK(int_ptr_stack_push(&ptrs, pb) == DS_OK);
    CHECK(int_ptr_stack_push(&ptrs, nullptr) == DS_OK);
    int *outp = nullptr;
    CHECK(int_ptr_stack_peek(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_stack_pop(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_stack_pop(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_stack_pop(&ptrs, &outp));
    CHECK(outp == pa);
    CHECK(!int_ptr_stack_pop(&ptrs, &outp));
    int_ptr_stack_free(&ptrs);
}

TEST(test_direct_runtime_api) {
    ds_stack s;
    ds_stack_init(&s, sizeof(int));
    int a = 1;
    int b = 2;
    CHECK(ds_stack_push(&s, &a) == DS_OK);
    CHECK(ds_stack_push(&s, &b) == DS_OK);
    CHECK(ds_stack_len(&s) == 2);
    int out = 0;
    CHECK(ds_stack_peek(&s, &out));
    CHECK(out == 2);
    CHECK(ds_stack_pop(&s, &out));
    CHECK(out == 2);
    CHECK(ds_stack_pop(&s, &out));
    CHECK(out == 1);
    CHECK(!ds_stack_pop(&s, &out));
    ds_stack_clear(&s);
    CHECK(ds_stack_len(&s) == 0);
    ds_stack_free(&s);
    CHECK(ds_stack_len(&s) == 0);
}

int main(void) {
    test_state ts = { 0 };
    printf("stack tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_peek);
    RUN_TEST(&ts, test_growth);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
