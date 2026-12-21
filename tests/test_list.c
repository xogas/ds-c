#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/list.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_LIST_DEFINE(int_list, int);
DS_LIST_DEFINE(pair_list, struct pair);
DS_LIST_DEFINE(long_list, long);
DS_LIST_DEFINE(int_ptr_list, int *);

static bool int_list_equals(const int_list *list, const int *expected, size_t count) {
    if (int_list_len(list) != count) {
        return false;
    }
    size_t i = 0;
    for (int_list_iter it = int_list_head(list); it != int_list_end(list);
         it = int_list_next(list, it)) {
        if (i >= count || int_list_get(list, it) != expected[i]) {
            return false;
        }
        i++;
    }
    return i == count;
}

TEST(test_init_and_empty) {
    int_list list;
    int_list_init(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(int_list_is_empty(&list));
    CHECK(int_list_head(&list) == int_list_end(&list));
    CHECK(int_list_tail(&list) == int_list_end(&list));
    CHECK(int_list_next(&list, int_list_end(&list)) == int_list_end(&list));
    CHECK(int_list_prev(&list, int_list_end(&list)) == int_list_end(&list));

    int_list_clear(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(int_list_head(&list) == int_list_end(&list));
    int_list_free(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(int_list_head(&list) == int_list_end(&list));
    CHECK(int_list_tail(&list) == int_list_end(&list));
    int_list_free(&list);
}

TEST(test_push_pop_and_traversal) {
    int_list list;
    int_list_init(&list);

    CHECK(int_list_push_front(&list, 7) == DS_OK);
    CHECK(int_list_len(&list) == 1);
    CHECK(int_list_head(&list) == int_list_tail(&list));
    CHECK(int_list_get(&list, int_list_head(&list)) == 7);
    CHECK(int_list_pop_front(&list) == 7);
    CHECK(int_list_is_empty(&list));

    CHECK(int_list_push_back(&list, 7) == DS_OK);
    CHECK(int_list_len(&list) == 1);
    CHECK(int_list_get(&list, int_list_head(&list)) == 7);
    CHECK(int_list_pop_back(&list) == 7);
    CHECK(int_list_is_empty(&list));

    CHECK(int_list_push_back(&list, 2) == DS_OK);
    CHECK(int_list_push_back(&list, 3) == DS_OK);
    CHECK(int_list_push_front(&list, 1) == DS_OK);
    const int expected[] = {1, 2, 3};
    CHECK(int_list_equals(&list, expected, 3));
    CHECK(int_list_get(&list, int_list_head(&list)) == 1);
    CHECK(int_list_get(&list, int_list_tail(&list)) == 3);

    size_t i = 0;
    for (int_list_iter it = int_list_head(&list); it != int_list_end(&list);
         it = int_list_next(&list, it)) {
        CHECK(i < 3);
        CHECK(int_list_get(&list, it) == expected[i]);
        i++;
    }
    CHECK(i == 3);
    i = 3;
    for (int_list_iter it = int_list_tail(&list); it != int_list_end(&list);
         it = int_list_prev(&list, it)) {
        CHECK(i > 0);
        i--;
        CHECK(int_list_get(&list, it) == expected[i]);
    }
    CHECK(i == 0);

    CHECK(int_list_prev(&list, int_list_end(&list)) == int_list_tail(&list));
    CHECK(int_list_next(&list, int_list_end(&list)) == int_list_end(&list));
    CHECK(int_list_prev(&list, int_list_head(&list)) == int_list_end(&list));
    CHECK(int_list_next(&list, int_list_tail(&list)) == int_list_end(&list));

    CHECK(int_list_push_front(&list, 0) == DS_OK);
    CHECK(int_list_pop_back(&list) == 3);
    const int expected_after_pop_back[] = {0, 1, 2};
    CHECK(int_list_equals(&list, expected_after_pop_back, 3));
    CHECK(int_list_pop_front(&list) == 0);
    const int expected_after_pops[] = {1, 2};
    CHECK(int_list_equals(&list, expected_after_pops, 2));
    int_list_free(&list);
}

TEST(test_insert_erase_and_iterators) {
    int_list list;
    int_list_init(&list);
    CHECK(int_list_push_back(&list, 10) == DS_OK);
    CHECK(int_list_push_back(&list, 40) == DS_OK);
    int_list_iter saved_head = int_list_head(&list);
    int_list_iter saved_tail = int_list_tail(&list);
    int_list_iter inserted = nullptr;

    CHECK(int_list_insert_before(&list, saved_head, 5, &inserted) == DS_OK);
    CHECK(inserted != int_list_end(&list));
    CHECK(int_list_get(&list, inserted) == 5);
    CHECK(int_list_insert_after(&list, saved_tail, 50, &inserted) == DS_OK);
    CHECK(int_list_get(&list, inserted) == 50);
    CHECK(int_list_insert_after(&list, saved_head, 20, &inserted) == DS_OK);
    CHECK(int_list_get(&list, inserted) == 20);
    CHECK(int_list_insert_before(&list, saved_tail, 30, &inserted) == DS_OK);
    CHECK(int_list_get(&list, inserted) == 30);

    const int expected_after_inserts[] = {5, 10, 20, 30, 40, 50};
    CHECK(int_list_equals(&list, expected_after_inserts, 6));
    CHECK(int_list_get(&list, saved_head) == 10);
    CHECK(int_list_get(&list, saved_tail) == 40);

    CHECK(int_list_insert_before(&list, int_list_end(&list), 60, &inserted) == DS_OK);
    CHECK(int_list_get(&list, inserted) == 60);
    CHECK(int_list_get(&list, int_list_tail(&list)) == 60);
    CHECK(int_list_insert_after(&list, int_list_tail(&list), 70, &inserted) == DS_OK);
    CHECK(int_list_get(&list, inserted) == 70);
    CHECK(int_list_get(&list, int_list_tail(&list)) == 70);
    const int expected_after_append[] = {5, 10, 20, 30, 40, 50, 60, 70};
    CHECK(int_list_equals(&list, expected_after_append, 8));

    int_list_iter next = int_list_erase(&list, saved_head);
    CHECK(next != int_list_end(&list));
    CHECK(int_list_get(&list, next) == 20);
    const int expected_after_head_erase[] = {5, 20, 30, 40, 50, 60, 70};
    CHECK(int_list_equals(&list, expected_after_head_erase, 7));
    next = int_list_erase(&list, int_list_tail(&list));
    CHECK(next == int_list_end(&list));
    const int expected_after_tail_erase[] = {5, 20, 30, 40, 50, 60};
    CHECK(int_list_equals(&list, expected_after_tail_erase, 6));

    next = int_list_erase(&list, int_list_head(&list));
    CHECK(next != int_list_end(&list));
    CHECK(int_list_get(&list, next) == 20);
    const int expected_after_front_erase[] = {20, 30, 40, 50, 60};
    CHECK(int_list_equals(&list, expected_after_front_erase, 5));

    for (int_list_iter it = int_list_head(&list); it != int_list_end(&list);) {
        int value = int_list_get(&list, it);
        if (value == 30 || value == 50) {
            it = int_list_erase(&list, it);
        } else {
            it = int_list_next(&list, it);
        }
    }
    const int expected_after_erase_loop[] = {20, 40, 60};
    CHECK(int_list_equals(&list, expected_after_erase_loop, 3));
    CHECK(int_list_get(&list, saved_tail) == 40);
    CHECK(int_list_get(&list, int_list_head(&list)) == 20);
    CHECK(int_list_get(&list, int_list_tail(&list)) == 60);
    int_list_free(&list);
}

TEST(test_clear_releases_nodes) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_list list;
    int_list_init_with(&list, &alloc);
    CHECK(int_list_push_front(&list, 1) == DS_OK);
    CHECK(int_list_push_back(&list, 2) == DS_OK);
    CHECK(int_list_len(&list) == 2);
    CHECK(st.live_bytes > 0);

    int_list_clear(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(int_list_is_empty(&list));
    CHECK(int_list_head(&list) == int_list_end(&list));
    CHECK(int_list_tail(&list) == int_list_end(&list));
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);

    CHECK(int_list_push_back(&list, 3) == DS_OK);
    CHECK(int_list_len(&list) == 1);
    CHECK(int_list_get(&list, int_list_head(&list)) == 3);
    int_list_free(&list);
    CHECK(int_list_len(&list) == 0);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_typed_elements) {
    pair_list pairs;
    pair_list_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_list_push_back(&pairs, p1) == DS_OK);
    CHECK(pair_list_push_front(&pairs, p2) == DS_OK);
    pair_list_iter it = pair_list_head(&pairs);
    CHECK(it != pair_list_end(&pairs));
    CHECK(pair_list_get(&pairs, it).a == 3);
    CHECK(pair_list_get(&pairs, it).b == 4);
    pair_list_set(&pairs, it, ((struct pair){.a = 5, .b = 6}));
    CHECK(pair_list_get(&pairs, it).a == 5);
    it = pair_list_next(&pairs, it);
    CHECK(pair_list_get(&pairs, it).b == 2);
    CHECK(pair_list_pop_back(&pairs).a == 1);
    CHECK(pair_list_pop_front(&pairs).a == 5);
    pair_list_free(&pairs);

    long_list longs;
    long_list_init(&longs);
    CHECK(long_list_push_back(&longs, 1) == DS_OK);
    CHECK(long_list_get(&longs, long_list_head(&longs)) == 1L);
    CHECK(long_list_pop_front(&longs) == 1L);
    long_list_free(&longs);

    int_ptr_list ptrs;
    int_ptr_list_init(&ptrs);
    int pointed = 9;
    CHECK(int_ptr_list_push_back(&ptrs, nullptr) == DS_OK);
    CHECK(int_ptr_list_push_back(&ptrs, &pointed) == DS_OK);
    CHECK(int_ptr_list_get(&ptrs, int_ptr_list_head(&ptrs)) == nullptr);
    CHECK(int_ptr_list_get(&ptrs, int_ptr_list_tail(&ptrs)) == &pointed);
    CHECK(int_ptr_list_pop_back(&ptrs) == &pointed);
    CHECK(int_ptr_list_pop_front(&ptrs) == nullptr);
    CHECK(int_ptr_list_is_empty(&ptrs));
    int_ptr_list_free(&ptrs);
}

TEST(test_direct_runtime_api_and_size_overflow) {
    ds_list list;
    ds_list_init(&list, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    int c = 3;
    int value = 0;
    CHECK(ds_list_push_back(&list, &a) == DS_OK);
    CHECK(ds_list_push_front(&list, &b) == DS_OK);
    CHECK(ds_list_get(&list, ds_list_head(&list), &value) == &value);
    CHECK(value == 2);
    ds_list_iter it = nullptr;
    CHECK(ds_list_insert_before(&list, ds_list_end(&list), &c, &it) == DS_OK);
    CHECK(it != ds_list_end(&list));
    CHECK(ds_list_get(&list, it, &value) == &value);
    CHECK(value == 3);
    ds_list_set(&list, it, &a);
    CHECK(ds_list_pop_back(&list, &value) == &value);
    CHECK(value == 1);
    ds_list_iter next = ds_list_erase(&list, ds_list_head(&list));
    CHECK(next != ds_list_end(&list));
    CHECK(ds_list_get(&list, next, &value) == &value);
    CHECK(value == 1);
    ds_list_free(&list);

    ds_list huge;
    ds_list_init(&huge, SIZE_MAX, nullptr);
    int v = 1;
    CHECK(ds_list_push_back(&huge, &v) == DS_ERR_OVERFLOW);
    CHECK(ds_list_len(&huge) == 0);
    CHECK(ds_list_head(&huge) == ds_list_end(&huge));
    CHECK(ds_list_tail(&huge) == ds_list_end(&huge));
    CHECK(ds_list_insert_before(&huge, ds_list_end(&huge), &v, nullptr) == DS_ERR_OVERFLOW);
    CHECK(ds_list_len(&huge) == 0);
    ds_list_free(&huge);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_list list;
    int_list_init_with(&list, &alloc);
    st.fail_alloc = true;
    CHECK(int_list_push_back(&list, 1) == DS_ERR_NOMEM);
    CHECK(int_list_len(&list) == 0);
    CHECK(int_list_head(&list) == int_list_end(&list));
    CHECK(int_list_tail(&list) == int_list_end(&list));
    CHECK(st.live_bytes == 0);

    st.fail_alloc = false;
    CHECK(int_list_push_back(&list, 10) == DS_OK);
    CHECK(int_list_push_back(&list, 20) == DS_OK);
    CHECK(int_list_push_back(&list, 30) == DS_OK);
    const int expected[] = {10, 20, 30};
    CHECK(int_list_equals(&list, expected, 3));
    size_t live_before = st.live_bytes;
    int_list_iter saved_head = int_list_head(&list);
    int_list_iter saved_tail = int_list_tail(&list);
    int_list_iter out = saved_head;

    st.fail_alloc = true;
    CHECK(int_list_push_front(&list, 0) == DS_ERR_NOMEM);
    CHECK(int_list_len(&list) == 3);
    CHECK(int_list_head(&list) == saved_head);
    CHECK(int_list_tail(&list) == saved_tail);
    CHECK(int_list_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);
    CHECK(int_list_push_back(&list, 40) == DS_ERR_NOMEM);
    CHECK(int_list_len(&list) == 3);
    CHECK(int_list_head(&list) == saved_head);
    CHECK(int_list_tail(&list) == saved_tail);
    CHECK(int_list_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);

    out = saved_head;
    CHECK(int_list_insert_before(&list, saved_tail, 99, &out) == DS_ERR_NOMEM);
    CHECK(out == saved_head);
    CHECK(int_list_len(&list) == 3);
    CHECK(int_list_head(&list) == saved_head);
    CHECK(int_list_tail(&list) == saved_tail);
    CHECK(int_list_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);
    CHECK(int_list_insert_after(&list, saved_head, 99, &out) == DS_ERR_NOMEM);
    CHECK(out == saved_head);
    CHECK(int_list_len(&list) == 3);
    CHECK(int_list_head(&list) == saved_head);
    CHECK(int_list_tail(&list) == saved_tail);
    CHECK(int_list_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);

    st.fail_alloc = false;
    CHECK(int_list_insert_after(&list, saved_head, 15, &out) == DS_OK);
    CHECK(out != int_list_end(&list));
    CHECK(int_list_get(&list, out) == 15);
    const int expected_after_retry[] = {10, 15, 20, 30};
    CHECK(int_list_equals(&list, expected_after_retry, 4));
    int_list_free(&list);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

int main(void) {
    test_state ts = {0};
    printf("list tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_traversal);
    RUN_TEST(&ts, test_insert_erase_and_iterators);
    RUN_TEST(&ts, test_clear_releases_nodes);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api_and_size_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
