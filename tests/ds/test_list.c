#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds/list.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_LIST_DEFINE(int_list, int);
DS_LIST_DEFINE(pair_list, struct pair);
DS_LIST_DEFINE(int_ptr_list, int *);

TEST(test_init_and_empty) {
    int_list list;
    int_list_init(&list);
    CHECK(int_list_len(&list) == 0);

    int out = -1;
    CHECK(!int_list_pop_front(&list, &out));
    CHECK(out == -1);
    CHECK(!int_list_pop_back(&list, &out));
    CHECK(out == -1);
    CHECK(!int_list_peek_front(&list, &out));
    CHECK(out == -1);
    CHECK(!int_list_peek_back(&list, &out));
    CHECK(out == -1);
    CHECK(int_list_len(&list) == 0);

    int_list_clear(&list);
    CHECK(int_list_len(&list) == 0);
    int_list_free(&list);
    CHECK(int_list_len(&list) == 0);
    int_list_free(&list);
}

TEST(test_push_pop_both_ends) {
    int_list list;
    int_list_init(&list);

    CHECK(int_list_push_back(&list, 2) == DS_OK);
    CHECK(int_list_push_back(&list, 3) == DS_OK);
    CHECK(int_list_push_front(&list, 1) == DS_OK);
    CHECK(int_list_len(&list) == 3);

    int out = -1;
    CHECK(int_list_peek_front(&list, &out));
    CHECK(out == 1);
    CHECK(int_list_peek_back(&list, &out));
    CHECK(out == 3);
    CHECK(int_list_len(&list) == 3);

    CHECK(int_list_push_front(&list, 0) == DS_OK);
    CHECK(int_list_push_back(&list, 4) == DS_OK);
    CHECK(int_list_len(&list) == 5);
    CHECK(int_list_pop_front(&list, &out));
    CHECK(out == 0);
    CHECK(int_list_pop_back(&list, &out));
    CHECK(out == 4);
    CHECK(int_list_pop_front(&list, &out));
    CHECK(out == 1);
    CHECK(int_list_pop_back(&list, &out));
    CHECK(out == 3);
    CHECK(int_list_len(&list) == 1);
    CHECK(int_list_peek_front(&list, &out));
    CHECK(out == 2);
    CHECK(int_list_peek_back(&list, &out));
    CHECK(out == 2);
    CHECK(int_list_pop_front(&list, &out));
    CHECK(out == 2);
    CHECK(int_list_len(&list) == 0);
    CHECK(!int_list_pop_front(&list, &out));
    CHECK(!int_list_pop_back(&list, &out));
    CHECK(!int_list_peek_front(&list, &out));
    CHECK(!int_list_peek_back(&list, &out));
    int_list_free(&list);
}

TEST(test_clear_and_reuse) {
    int_list list;
    int_list_init(&list);
    for (int i = 0; i < 100; i++) {
        CHECK(int_list_push_back(&list, i) == DS_OK);
    }
    CHECK(int_list_len(&list) == 100);
    int out = 0;
    CHECK(int_list_peek_front(&list, &out));
    CHECK(out == 0);
    CHECK(int_list_peek_back(&list, &out));
    CHECK(out == 99);

    int_list_clear(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(!int_list_pop_front(&list, &out));
    CHECK(!int_list_pop_back(&list, &out));

    CHECK(int_list_push_front(&list, 7) == DS_OK);
    CHECK(int_list_push_back(&list, 8) == DS_OK);
    CHECK(int_list_len(&list) == 2);
    CHECK(int_list_pop_front(&list, &out));
    CHECK(out == 7);
    CHECK(int_list_pop_back(&list, &out));
    CHECK(out == 8);
    CHECK(int_list_len(&list) == 0);
    int_list_free(&list);
}

TEST(test_typed_elements) {
    pair_list pairs;
    pair_list_init(&pairs);
    struct pair p0 = { .a = 0, .b = 1 };
    struct pair p1 = { .a = 2, .b = 3 };
    struct pair p2 = { .a = 4, .b = 5 };
    CHECK(pair_list_push_back(&pairs, p1) == DS_OK);
    CHECK(pair_list_push_front(&pairs, p0) == DS_OK);
    CHECK(pair_list_push_back(&pairs, p2) == DS_OK);
    struct pair out;
    CHECK(pair_list_peek_front(&pairs, &out));
    CHECK(out.a == 0);
    CHECK(out.b == 1);
    CHECK(pair_list_peek_back(&pairs, &out));
    CHECK(out.a == 4);
    CHECK(out.b == 5);
    CHECK(pair_list_pop_front(&pairs, &out));
    CHECK(out.a == 0);
    CHECK(out.b == 1);
    CHECK(pair_list_pop_back(&pairs, &out));
    CHECK(out.a == 4);
    CHECK(out.b == 5);
    CHECK(pair_list_pop_front(&pairs, &out));
    CHECK(out.a == 2);
    CHECK(out.b == 3);
    CHECK(!pair_list_pop_front(&pairs, &out));
    CHECK(!pair_list_pop_back(&pairs, &out));
    pair_list_free(&pairs);

    int_ptr_list ptrs;
    int_ptr_list_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    int *outp = nullptr;
    CHECK(int_ptr_list_push_front(&ptrs, pa) == DS_OK);
    CHECK(int_ptr_list_push_back(&ptrs, pb) == DS_OK);
    CHECK(int_ptr_list_push_front(&ptrs, nullptr) == DS_OK);
    CHECK(int_ptr_list_peek_front(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_list_peek_back(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_list_pop_front(&ptrs, &outp));
    CHECK(outp == nullptr);
    CHECK(int_ptr_list_pop_back(&ptrs, &outp));
    CHECK(outp == pb);
    CHECK(int_ptr_list_pop_front(&ptrs, &outp));
    CHECK(outp == pa);
    CHECK(!int_ptr_list_pop_back(&ptrs, &outp));
    int_ptr_list_free(&ptrs);
}

TEST(test_direct_runtime_api) {
    ds_list list;
    ds_list_init(&list, sizeof(int));
    CHECK(ds_list_len(&list) == 0);

    int a = 1;
    int b = 2;
    int c = 3;
    int out = 0;
    CHECK(ds_list_push_back(&list, &a) == DS_OK);
    CHECK(ds_list_push_back(&list, &b) == DS_OK);
    CHECK(ds_list_push_front(&list, &c) == DS_OK);
    CHECK(ds_list_len(&list) == 3);
    CHECK(ds_list_peek_front(&list, &out));
    CHECK(out == 3);
    CHECK(ds_list_peek_back(&list, &out));
    CHECK(out == 2);
    CHECK(ds_list_pop_front(&list, &out));
    CHECK(out == 3);
    CHECK(ds_list_pop_back(&list, &out));
    CHECK(out == 2);
    CHECK(ds_list_pop_front(&list, &out));
    CHECK(out == 1);
    CHECK(!ds_list_pop_back(&list, &out));
    ds_list_clear(&list);
    CHECK(ds_list_len(&list) == 0);
    ds_list_free(&list);
    CHECK(ds_list_len(&list) == 0);
}

TEST(test_layout_overflow) {
    ds_list list;
    ds_list_init(&list, SIZE_MAX);
    int value = 1;
    CHECK(ds_list_push_front(&list, &value) == DS_ERR_OVERFLOW);
    CHECK(ds_list_push_back(&list, &value) == DS_ERR_OVERFLOW);
    CHECK(ds_list_len(&list) == 0);
    ds_list_free(&list);
}

int main(void) {
    test_state ts = { 0 };
    printf("list tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_both_ends);
    RUN_TEST(&ts, test_clear_and_reuse);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    RUN_TEST(&ts, test_layout_overflow);
    TEST_SUMMARY(&ts);
}
