#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/deque.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_DEQUE_DEFINE(int_deque, int);
DS_DEQUE_DEFINE(pair_deque, struct pair);
DS_DEQUE_DEFINE(long_deque, long);

static bool int_deque_has_sequence(const int_deque *d, int first) {
    for (size_t i = 0; i < int_deque_len(d); i++) {
        if (int_deque_get(d, i) != first + (int)i) {
            return false;
        }
    }
    return true;
}

TEST(test_init_and_empty) {
    int_deque d;
    int_deque_init(&d);
    CHECK(int_deque_len(&d) == 0);
    CHECK(int_deque_cap(&d) == 0);
    CHECK(int_deque_is_empty(&d));

    CHECK(int_deque_reserve(&d, 0) == DS_OK);
    CHECK(int_deque_cap(&d) == 0);
    int_deque_clear(&d);
    CHECK(int_deque_len(&d) == 0);

    int_deque_free(&d);
    CHECK(int_deque_len(&d) == 0);
    CHECK(int_deque_cap(&d) == 0);
    int_deque_free(&d);
}

TEST(test_push_pop_and_wrap) {
    int_deque d;
    int_deque_init(&d);

    CHECK(int_deque_push_back(&d, 42) == DS_OK);
    CHECK(int_deque_len(&d) == 1);
    CHECK(int_deque_get(&d, 0) == 42);
    CHECK(int_deque_pop_back(&d) == 42);
    CHECK(int_deque_is_empty(&d));

    CHECK(int_deque_push_front(&d, 7) == DS_OK);
    CHECK(int_deque_len(&d) == 1);
    CHECK(int_deque_get(&d, 0) == 7);
    CHECK(int_deque_pop_front(&d) == 7);
    CHECK(int_deque_is_empty(&d));

    for (int i = 0; i < 8; i++) {
        CHECK(int_deque_push_back(&d, i + 1) == DS_OK);
    }
    CHECK(int_deque_cap(&d) == 8);
    CHECK(int_deque_len(&d) == 8);
    CHECK(int_deque_has_sequence(&d, 1));

    CHECK(int_deque_pop_front(&d) == 1);
    CHECK(int_deque_pop_front(&d) == 2);
    CHECK(int_deque_len(&d) == 6);
    CHECK(int_deque_has_sequence(&d, 3));
    CHECK(int_deque_push_back(&d, 9) == DS_OK);
    CHECK(int_deque_push_back(&d, 10) == DS_OK);
    CHECK(int_deque_len(&d) == 8);
    CHECK(int_deque_has_sequence(&d, 3));

    CHECK(int_deque_push_back(&d, 11) == DS_OK);
    CHECK(int_deque_cap(&d) == 16);
    CHECK(int_deque_len(&d) == 9);
    CHECK(int_deque_has_sequence(&d, 3));

    CHECK(int_deque_push_front(&d, 2) == DS_OK);
    CHECK(int_deque_push_front(&d, 1) == DS_OK);
    CHECK(int_deque_len(&d) == 11);
    CHECK(int_deque_has_sequence(&d, 1));

    for (int i = 12; i <= 16; i++) {
        CHECK(int_deque_push_back(&d, i) == DS_OK);
    }
    CHECK(int_deque_len(&d) == 16);
    CHECK(int_deque_cap(&d) == 16);
    CHECK(int_deque_has_sequence(&d, 1));

    CHECK(int_deque_push_front(&d, 0) == DS_OK);
    CHECK(int_deque_cap(&d) == 32);
    CHECK(int_deque_len(&d) == 17);
    CHECK(int_deque_has_sequence(&d, 0));
    CHECK(int_deque_pop_back(&d) == 16);
    CHECK(int_deque_pop_front(&d) == 0);
    CHECK(int_deque_len(&d) == 15);
    CHECK(int_deque_has_sequence(&d, 1));
    CHECK(int_deque_get(&d, 0) == 1);
    CHECK(int_deque_get(&d, 14) == 15);
    int_deque_free(&d);
}

TEST(test_index_access) {
    int_deque d;
    int_deque_init(&d);
    for (int i = 1; i <= 3; i++) {
        CHECK(int_deque_push_back(&d, i) == DS_OK);
    }
    CHECK(int_deque_get(&d, 1) == 2);
    CHECK(*int_deque_at(&d, 1) == 2);
    CHECK(*int_deque_cat(&d, 2) == 3);
    int_deque_set(&d, 1, 20);
    CHECK(int_deque_get(&d, 1) == 20);
    *int_deque_at(&d, 2) = 30;
    CHECK(int_deque_get(&d, 2) == 30);

    const int_deque *cd = &d;
    CHECK(int_deque_get(cd, 1) == 20);
    CHECK(*int_deque_cat(cd, 2) == 30);
    int_deque_free(&d);
}

TEST(test_capacity_and_overflow) {
    int_deque d;
    int_deque_init(&d);
    CHECK(int_deque_reserve(&d, 4) == DS_OK);
    CHECK(int_deque_cap(&d) == 8);
    for (int i = 1; i <= 3; i++) {
        CHECK(int_deque_push_back(&d, i) == DS_OK);
    }
    CHECK(int_deque_reserve(&d, 9) == DS_OK);
    CHECK(int_deque_cap(&d) == 16);
    CHECK(int_deque_has_sequence(&d, 1));

    int_deque_clear(&d);
    CHECK(int_deque_len(&d) == 0);
    CHECK(int_deque_cap(&d) == 16);
    CHECK(int_deque_push_front(&d, 7) == DS_OK);
    CHECK(int_deque_len(&d) == 1);
    CHECK(int_deque_get(&d, 0) == 7);
    CHECK(int_deque_pop_front(&d) == 7);
    int_deque_free(&d);

    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_deque o;
    int_deque_init_with(&o, &alloc);
    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
    CHECK(int_deque_reserve(&o, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(int_deque_reserve(&o, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    CHECK(int_deque_reserve(&o, max_cap + 1) == DS_ERR_OVERFLOW);
    CHECK(int_deque_cap(&o) == 0);
    CHECK(st.allocs == 0);
    int_deque_free(&o);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_deque d;
    int_deque_init_with(&d, &alloc);
    st.fail_alloc = true;
    CHECK(int_deque_push_back(&d, 1) == DS_ERR_NOMEM);
    CHECK(int_deque_push_front(&d, 2) == DS_ERR_NOMEM);
    CHECK(int_deque_reserve(&d, 4) == DS_ERR_NOMEM);
    CHECK(int_deque_len(&d) == 0);
    CHECK(int_deque_cap(&d) == 0);
    CHECK(st.live_bytes == 0);
    st.fail_alloc = false;
    int_deque_free(&d);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, true);
    int_deque v;
    int_deque_init_with(&v, &alloc2);
    for (int i = 1; i <= 8; i++) {
        CHECK(int_deque_push_back(&v, i) == DS_OK);
    }
    CHECK(int_deque_len(&v) == 8);
    CHECK(int_deque_cap(&v) == 8);
    CHECK(int_deque_has_sequence(&v, 1));

    size_t live_before = st2.live_bytes;
    st2.fail_alloc = true;
    CHECK(int_deque_push_back(&v, 9) == DS_ERR_NOMEM);
    CHECK(int_deque_len(&v) == 8);
    CHECK(int_deque_cap(&v) == 8);
    CHECK(int_deque_has_sequence(&v, 1));
    CHECK(st2.live_bytes == live_before);
    CHECK(int_deque_push_front(&v, 0) == DS_ERR_NOMEM);
    CHECK(int_deque_len(&v) == 8);
    CHECK(int_deque_cap(&v) == 8);
    CHECK(int_deque_has_sequence(&v, 1));
    CHECK(st2.live_bytes == live_before);
    CHECK(int_deque_reserve(&v, 9) == DS_ERR_NOMEM);
    CHECK(int_deque_len(&v) == 8);
    CHECK(int_deque_cap(&v) == 8);
    CHECK(int_deque_has_sequence(&v, 1));
    CHECK(st2.live_bytes == live_before);

    st2.fail_alloc = false;
    CHECK(int_deque_push_back(&v, 9) == DS_OK);
    CHECK(int_deque_len(&v) == 9);
    CHECK(int_deque_cap(&v) == 16);
    CHECK(int_deque_has_sequence(&v, 1));
    CHECK(int_deque_get(&v, 8) == 9);
    int_deque_free(&v);
    CHECK(st2.allocs == st2.frees);
    CHECK(st2.live_bytes == 0);
}

TEST(test_typed_elements) {
    pair_deque pairs;
    pair_deque_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_deque_push_back(&pairs, p1) == DS_OK);
    CHECK(pair_deque_push_front(&pairs, p2) == DS_OK);
    CHECK(pair_deque_len(&pairs) == 2);
    CHECK(pair_deque_get(&pairs, 0).a == 3);
    CHECK(pair_deque_get(&pairs, 0).b == 4);
    CHECK(pair_deque_get(&pairs, 1).a == 1);
    CHECK(pair_deque_at(&pairs, 1)->b == 2);
    pair_deque_set(&pairs, 1, ((struct pair){.a = 5, .b = 6}));
    CHECK(pair_deque_get(&pairs, 1).a == 5);
    struct pair popped_back = pair_deque_pop_back(&pairs);
    CHECK(popped_back.a == 5);
    struct pair popped_front = pair_deque_pop_front(&pairs);
    CHECK(popped_front.b == 4);
    pair_deque_free(&pairs);

    long_deque longs;
    long_deque_init(&longs);
    CHECK(long_deque_push_back(&longs, 1) == DS_OK);
    CHECK(long_deque_get(&longs, 0) == 1L);
    CHECK(long_deque_pop_front(&longs) == 1L);
    long_deque_free(&longs);
}

TEST(test_direct_runtime_api) {
    ds_deque d;
    ds_deque_init(&d, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    int c = 3;
    CHECK(ds_deque_push_back(&d, &a) == DS_OK);
    CHECK(ds_deque_push_front(&d, &b) == DS_OK);
    CHECK(ds_deque_len(&d) == 2);
    int out = 0;
    CHECK(ds_deque_get(&d, 0, &out) == &out);
    CHECK(out == 2);
    CHECK(ds_deque_get(&d, 1, &out) == &out);
    CHECK(out == 1);
    ds_deque_set(&d, 0, &c);
    CHECK(*(const int *)ds_deque_cat(&d, 0) == 3);
    CHECK(*(int *)ds_deque_at(&d, 1) == 1);
    CHECK(ds_deque_pop_back(&d, &out) == &out);
    CHECK(out == 1);
    CHECK(ds_deque_pop_front(&d, &out) == &out);
    CHECK(out == 3);
    CHECK(ds_deque_is_empty(&d));
    ds_deque_free(&d);
}

int main(void) {
    test_state ts = {0};
    printf("deque tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_wrap);
    RUN_TEST(&ts, test_index_access);
    RUN_TEST(&ts, test_capacity_and_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
