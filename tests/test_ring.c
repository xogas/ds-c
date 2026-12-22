#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/ring.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_RING_DEFINE(int_ring, int);
DS_RING_DEFINE(pair_ring, struct pair);

TEST(test_init_and_empty) {
    int_ring r;
    CHECK(int_ring_init(&r, 4) == DS_OK);
    CHECK(int_ring_len(&r) == 0);
    CHECK(int_ring_cap(&r) == 4);
    CHECK(int_ring_is_empty(&r));
    CHECK(!int_ring_is_full(&r));

    int_ring_clear(&r);
    CHECK(int_ring_len(&r) == 0);
    CHECK(int_ring_cap(&r) == 4);

    int_ring_free(&r);
    CHECK(int_ring_len(&r) == 0);
    CHECK(int_ring_cap(&r) == 0);
    int_ring_free(&r);
}

TEST(test_push_pop_and_wrap) {
    int_ring r;
    CHECK(int_ring_init(&r, 3) == DS_OK);
    CHECK(int_ring_push(&r, 1));
    CHECK(int_ring_push(&r, 2));
    CHECK(int_ring_push(&r, 3));
    CHECK(int_ring_is_full(&r));
    CHECK(!int_ring_push(&r, 4));
    CHECK(int_ring_len(&r) == 3);
    CHECK(int_ring_peek(&r) == 1);
    CHECK(int_ring_len(&r) == 3);

    CHECK(int_ring_pop(&r) == 1);
    CHECK(int_ring_pop(&r) == 2);
    CHECK(!int_ring_is_full(&r));
    CHECK(int_ring_push(&r, 4));
    CHECK(int_ring_push(&r, 5));
    CHECK(int_ring_is_full(&r));
    CHECK(int_ring_peek(&r) == 3);
    CHECK(int_ring_pop(&r) == 3);
    CHECK(int_ring_pop(&r) == 4);
    CHECK(int_ring_pop(&r) == 5);
    CHECK(int_ring_is_empty(&r));

    CHECK(int_ring_push(&r, 10));
    int_ring_clear(&r);
    CHECK(int_ring_len(&r) == 0);
    CHECK(int_ring_cap(&r) == 3);
    CHECK(int_ring_push(&r, 20));
    CHECK(int_ring_peek(&r) == 20);
    CHECK(int_ring_pop(&r) == 20);
    int_ring_free(&r);
}

TEST(test_typed_elements) {
    pair_ring pairs;
    CHECK(pair_ring_init(&pairs, 2) == DS_OK);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_ring_push(&pairs, p1));
    CHECK(pair_ring_push(&pairs, p2));
    CHECK(pair_ring_is_full(&pairs));
    CHECK(!pair_ring_push(&pairs, p1));
    const pair_ring *cpairs = &pairs;
    struct pair front = pair_ring_peek(cpairs);
    CHECK(front.a == 1);
    CHECK(front.b == 2);
    struct pair popped = pair_ring_pop(&pairs);
    CHECK(popped.a == 1);
    CHECK(popped.b == 2);
    popped = pair_ring_pop(&pairs);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    pair_ring_free(&pairs);

    int_ring single;
    CHECK(int_ring_init(&single, 1) == DS_OK);
    CHECK(int_ring_is_empty(&single));
    CHECK(!int_ring_is_full(&single));
    CHECK(int_ring_push(&single, 7));
    CHECK(int_ring_is_full(&single));
    CHECK(!int_ring_push(&single, 8));
    CHECK(int_ring_peek(&single) == 7);
    CHECK(int_ring_pop(&single) == 7);
    CHECK(int_ring_is_empty(&single));
    CHECK(int_ring_push(&single, 8));
    CHECK(int_ring_pop(&single) == 8);
    int_ring_free(&single);
}

TEST(test_direct_runtime_api) {
    ds_ring r;
    CHECK(ds_ring_init(&r, sizeof(int), 2, nullptr) == DS_OK);
    int a = 11;
    int b = 22;
    int c = 33;
    int out = 0;
    CHECK(ds_ring_push(&r, &a));
    CHECK(ds_ring_push(&r, &b));
    CHECK(!ds_ring_push(&r, &c));
    CHECK(ds_ring_peek(&r, &out) == &out);
    CHECK(out == 11);
    CHECK(ds_ring_pop(&r, &out) == &out);
    CHECK(out == 11);
    CHECK(ds_ring_push(&r, &c));
    CHECK(ds_ring_pop(&r, &out) == &out);
    CHECK(out == 22);
    CHECK(ds_ring_pop(&r, &out) == &out);
    CHECK(out == 33);
    CHECK(ds_ring_is_empty(&r));
    ds_ring_free(&r);
}

TEST(test_overflow) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;

    ds_ring r;
    CHECK(ds_ring_init(&r, sizeof(int), SIZE_MAX, &alloc) == DS_ERR_OVERFLOW);
    ds_ring_free(&r);
    CHECK(ds_ring_init(&r, sizeof(int), max_cap + 1, &alloc) == DS_ERR_OVERFLOW);
    ds_ring_free(&r);
    CHECK(ds_ring_init(&r, SIZE_MAX, 1, &alloc) == DS_ERR_OVERFLOW);
    ds_ring_free(&r);
    CHECK(st.allocs == 0);
    CHECK(st.live_bytes == 0);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_ring r;
    CHECK(int_ring_init_with(&r, 2, &alloc) == DS_OK);
    CHECK(int_ring_cap(&r) == 2);
    CHECK(st.allocs == 1);
    CHECK(st.live_bytes == 2 * sizeof(int));
    CHECK(int_ring_push(&r, 5));
    CHECK(int_ring_peek(&r) == 5);
    int_ring_free(&r);
    CHECK(st.frees == 1);
    CHECK(st.live_bytes == 0);

    st.fail_alloc = true;
    CHECK(int_ring_init_with(&r, 2, &alloc) == DS_ERR_NOMEM);
    int_ring_free(&r);
    CHECK(st.live_bytes == 0);
    st.fail_alloc = false;

    CHECK(int_ring_init_with(&r, 3, &alloc) == DS_OK);
    CHECK(int_ring_cap(&r) == 3);
    int_ring_free(&r);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("ring tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_wrap);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
