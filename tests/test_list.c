#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/list.h"
#include "ds-c/status.h"
#include "test.h"

struct pair {
    int a;
    int b;
};

DS_LIST_DEFINE(int_list, int);
DS_LIST_DEFINE(pair_list, struct pair);
DS_LIST_DEFINE(int_ptr_list, int *);

TEST(test_init_and_empty) {
    struct int_list list;
    int_list_init(&list);
    TEST_ASSERT(int_list_len(&list) == 0);

    int out = -1;
    TEST_ASSERT(!int_list_pop_front(&list, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!int_list_pop_back(&list, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!int_list_peek_front(&list, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!int_list_peek_back(&list, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(int_list_len(&list) == 0);

    int_list_clear(&list);
    TEST_ASSERT(int_list_len(&list) == 0);
    int_list_free(&list);
    TEST_ASSERT(int_list_len(&list) == 0);
    int_list_free(&list);
}

TEST(test_push_pop_both_ends) {
    struct int_list list;
    int_list_init(&list);

    TEST_ASSERT(int_list_push_back(&list, 2) == DS_OK);
    TEST_ASSERT(int_list_push_back(&list, 3) == DS_OK);
    TEST_ASSERT(int_list_push_front(&list, 1) == DS_OK);
    TEST_ASSERT(int_list_len(&list) == 3);

    int out = -1;
    TEST_ASSERT(int_list_peek_front(&list, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(int_list_peek_back(&list, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(int_list_len(&list) == 3);

    TEST_ASSERT(int_list_push_front(&list, 0) == DS_OK);
    TEST_ASSERT(int_list_push_back(&list, 4) == DS_OK);
    TEST_ASSERT(int_list_len(&list) == 5);
    TEST_ASSERT(int_list_pop_front(&list, &out));
    TEST_ASSERT(out == 0);
    TEST_ASSERT(int_list_pop_back(&list, &out));
    TEST_ASSERT(out == 4);
    TEST_ASSERT(int_list_pop_front(&list, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(int_list_pop_back(&list, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(int_list_len(&list) == 1);
    TEST_ASSERT(int_list_peek_front(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(int_list_peek_back(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(int_list_pop_front(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(int_list_len(&list) == 0);
    TEST_ASSERT(!int_list_pop_front(&list, &out));
    TEST_ASSERT(!int_list_pop_back(&list, &out));
    TEST_ASSERT(!int_list_peek_front(&list, &out));
    TEST_ASSERT(!int_list_peek_back(&list, &out));
    int_list_free(&list);
}

TEST(test_clear_and_reuse) {
    struct int_list list;
    int_list_init(&list);
    for (int i = 0; i < 100; i++) {
        TEST_ASSERT(int_list_push_back(&list, i) == DS_OK);
    }
    TEST_ASSERT(int_list_len(&list) == 100);
    int out = 0;
    TEST_ASSERT(int_list_peek_front(&list, &out));
    TEST_ASSERT(out == 0);
    TEST_ASSERT(int_list_peek_back(&list, &out));
    TEST_ASSERT(out == 99);

    int_list_clear(&list);
    TEST_ASSERT(int_list_len(&list) == 0);
    TEST_ASSERT(!int_list_pop_front(&list, &out));
    TEST_ASSERT(!int_list_pop_back(&list, &out));

    TEST_ASSERT(int_list_push_front(&list, 7) == DS_OK);
    TEST_ASSERT(int_list_push_back(&list, 8) == DS_OK);
    TEST_ASSERT(int_list_len(&list) == 2);
    TEST_ASSERT(int_list_pop_front(&list, &out));
    TEST_ASSERT(out == 7);
    TEST_ASSERT(int_list_pop_back(&list, &out));
    TEST_ASSERT(out == 8);
    TEST_ASSERT(int_list_len(&list) == 0);
    int_list_free(&list);
}

TEST(test_typed_elements) {
    struct pair_list pairs;
    pair_list_init(&pairs);
    struct pair p0 = { .a = 0, .b = 1 };
    struct pair p1 = { .a = 2, .b = 3 };
    struct pair p2 = { .a = 4, .b = 5 };
    TEST_ASSERT(pair_list_push_back(&pairs, p1) == DS_OK);
    TEST_ASSERT(pair_list_push_front(&pairs, p0) == DS_OK);
    TEST_ASSERT(pair_list_push_back(&pairs, p2) == DS_OK);
    struct pair out;
    TEST_ASSERT(pair_list_peek_front(&pairs, &out));
    TEST_ASSERT(out.a == 0);
    TEST_ASSERT(out.b == 1);
    TEST_ASSERT(pair_list_peek_back(&pairs, &out));
    TEST_ASSERT(out.a == 4);
    TEST_ASSERT(out.b == 5);
    TEST_ASSERT(pair_list_pop_front(&pairs, &out));
    TEST_ASSERT(out.a == 0);
    TEST_ASSERT(out.b == 1);
    TEST_ASSERT(pair_list_pop_back(&pairs, &out));
    TEST_ASSERT(out.a == 4);
    TEST_ASSERT(out.b == 5);
    TEST_ASSERT(pair_list_pop_front(&pairs, &out));
    TEST_ASSERT(out.a == 2);
    TEST_ASSERT(out.b == 3);
    TEST_ASSERT(!pair_list_pop_front(&pairs, &out));
    TEST_ASSERT(!pair_list_pop_back(&pairs, &out));
    pair_list_free(&pairs);

    struct int_ptr_list ptrs;
    int_ptr_list_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    int *outp = nullptr;
    TEST_ASSERT(int_ptr_list_push_front(&ptrs, pa) == DS_OK);
    TEST_ASSERT(int_ptr_list_push_back(&ptrs, pb) == DS_OK);
    TEST_ASSERT(int_ptr_list_push_front(&ptrs, nullptr) == DS_OK);
    TEST_ASSERT(int_ptr_list_peek_front(&ptrs, &outp));
    TEST_ASSERT(outp == nullptr);
    TEST_ASSERT(int_ptr_list_peek_back(&ptrs, &outp));
    TEST_ASSERT(outp == pb);
    TEST_ASSERT(int_ptr_list_pop_front(&ptrs, &outp));
    TEST_ASSERT(outp == nullptr);
    TEST_ASSERT(int_ptr_list_pop_back(&ptrs, &outp));
    TEST_ASSERT(outp == pb);
    TEST_ASSERT(int_ptr_list_pop_front(&ptrs, &outp));
    TEST_ASSERT(outp == pa);
    TEST_ASSERT(!int_ptr_list_pop_back(&ptrs, &outp));
    int_ptr_list_free(&ptrs);
}

TEST(test_direct_runtime_api) {
    struct ds_list list;
    ds_list_init(&list, sizeof(int));
    TEST_ASSERT(ds_list_len(&list) == 0);

    int a = 1;
    int b = 2;
    int c = 3;
    int out = 0;
    TEST_ASSERT(ds_list_push_back(&list, &a) == DS_OK);
    TEST_ASSERT(ds_list_push_back(&list, &b) == DS_OK);
    TEST_ASSERT(ds_list_push_front(&list, &c) == DS_OK);
    TEST_ASSERT(ds_list_len(&list) == 3);
    TEST_ASSERT(ds_list_peek_front(&list, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_list_peek_back(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_list_pop_front(&list, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_list_pop_back(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_list_pop_front(&list, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(!ds_list_pop_back(&list, &out));
    ds_list_clear(&list);
    TEST_ASSERT(ds_list_len(&list) == 0);
    ds_list_free(&list);
    TEST_ASSERT(ds_list_len(&list) == 0);
}

TEST(test_layout_overflow) {
    struct ds_list list;
    ds_list_init(&list, SIZE_MAX);
    int value = 1;
    TEST_ASSERT(ds_list_push_front(&list, &value) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ds_list_push_back(&list, &value) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ds_list_len(&list) == 0);
    ds_list_free(&list);
}

int main(void) {
    struct test_state state = { 0 };
    printf("list tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_push_pop_both_ends);
    RUN_TEST(&state, test_clear_and_reuse);
    RUN_TEST(&state, test_typed_elements);
    RUN_TEST(&state, test_direct_runtime_api);
    RUN_TEST(&state, test_layout_overflow);
    TEST_SUMMARY(&state);
}
