#include <stddef.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/stack.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_STACK_DEFINE(int_stack, int);
DS_STACK_DEFINE(pair_stack, struct pair);

TEST(test_init_and_empty) {
    int_stack s;
    int_stack_init(&s);
    CHECK(int_stack_len(&s) == 0);
    CHECK(int_stack_is_empty(&s));

    int_stack_clear(&s);
    CHECK(int_stack_len(&s) == 0);

    int_stack_free(&s);
    CHECK(int_stack_len(&s) == 0);
    CHECK(int_stack_is_empty(&s));
    int_stack_free(&s);
}

TEST(test_lifo_and_growth) {
    int_stack s;
    int_stack_init(&s);
    for (int i = 1; i <= 9; i++) {
        CHECK(int_stack_push(&s, i) == DS_OK);
    }
    CHECK(int_stack_len(&s) == 9);
    CHECK(int_stack_peek(&s) == 9);
    for (int i = 9; i >= 1; i--) {
        CHECK(int_stack_pop(&s) == i);
    }
    CHECK(int_stack_is_empty(&s));

    CHECK(int_stack_push(&s, 42) == DS_OK);
    CHECK(int_stack_peek(&s) == 42);
    int_stack_clear(&s);
    CHECK(int_stack_len(&s) == 0);
    CHECK(int_stack_is_empty(&s));
    CHECK(int_stack_push(&s, 7) == DS_OK);
    CHECK(int_stack_peek(&s) == 7);
    CHECK(int_stack_pop(&s) == 7);
    int_stack_free(&s);
}

TEST(test_typed_elements) {
    pair_stack pairs;
    pair_stack_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_stack_push(&pairs, p1) == DS_OK);
    CHECK(pair_stack_push(&pairs, p2) == DS_OK);
    const pair_stack *cpairs = &pairs;
    struct pair top = pair_stack_peek(cpairs);
    CHECK(top.a == 3);
    CHECK(top.b == 4);
    struct pair popped = pair_stack_pop(&pairs);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    popped = pair_stack_pop(&pairs);
    CHECK(popped.a == 1);
    CHECK(popped.b == 2);
    pair_stack_free(&pairs);
}

TEST(test_direct_runtime_api) {
    ds_stack s;
    ds_stack_init(&s, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    int out = 0;
    CHECK(ds_stack_push(&s, &a) == DS_OK);
    CHECK(ds_stack_push(&s, &b) == DS_OK);
    CHECK(ds_stack_len(&s) == 2);
    CHECK(ds_stack_peek(&s, &out) == &out);
    CHECK(out == 2);
    CHECK(ds_stack_pop(&s, &out) == &out);
    CHECK(out == 2);
    CHECK(ds_stack_pop(&s, &out) == &out);
    CHECK(out == 1);
    CHECK(ds_stack_is_empty(&s));
    ds_stack_free(&s);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_stack s;
    int_stack_init_with(&s, &alloc);
    for (int i = 1; i <= 8; i++) {
        CHECK(int_stack_push(&s, i) == DS_OK);
    }
    CHECK(int_stack_len(&s) == 8);
    CHECK(int_stack_peek(&s) == 8);
    size_t live_before = st.live_bytes;

    st.fail_alloc = true;
    st.fail_realloc = true;
    CHECK(int_stack_push(&s, 9) == DS_ERR_NOMEM);
    CHECK(int_stack_len(&s) == 8);
    CHECK(int_stack_peek(&s) == 8);
    CHECK(st.live_bytes == live_before);

    st.fail_alloc = false;
    st.fail_realloc = false;
    CHECK(int_stack_push(&s, 9) == DS_OK);
    CHECK(int_stack_len(&s) == 9);
    for (int i = 9; i >= 1; i--) {
        CHECK(int_stack_pop(&s) == i);
    }
    CHECK(int_stack_is_empty(&s));
    int_stack_free(&s);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("stack tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_lifo_and_growth);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
