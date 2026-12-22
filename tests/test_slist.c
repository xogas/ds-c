#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/slist.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

DS_SLIST_DEFINE(int_slist, int);
DS_SLIST_DEFINE(pair_slist, struct pair);
DS_SLIST_DEFINE(long_slist, long);
DS_SLIST_DEFINE(int_ptr_slist, int *);

static bool int_slist_equals(const int_slist *list, const int *expected, size_t count) {
    if (int_slist_len(list) != count) {
        return false;
    }
    size_t i = 0;
    for (int_slist_iter it = int_slist_head(list); it != int_slist_end(list);
         it = int_slist_next(list, it)) {
        if (i >= count || int_slist_get(list, it) != expected[i]) {
            return false;
        }
        i++;
    }
    return i == count;
}

TEST(test_init_and_empty) {
    int_slist list;
    int_slist_init(&list);
    CHECK(int_slist_len(&list) == 0);
    CHECK(int_slist_is_empty(&list));
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    CHECK(int_slist_tail(&list) == int_slist_end(&list));
    CHECK(int_slist_next(&list, int_slist_end(&list)) == int_slist_end(&list));

    int_slist_clear(&list);
    CHECK(int_slist_len(&list) == 0);
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    int_slist_free(&list);
    CHECK(int_slist_len(&list) == 0);
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    CHECK(int_slist_tail(&list) == int_slist_end(&list));
    int_slist_free(&list);
}

TEST(test_push_pop_and_traversal) {
    int_slist list;
    int_slist_init(&list);

    CHECK(int_slist_push_front(&list, 7) == DS_OK);
    CHECK(int_slist_len(&list) == 1);
    CHECK(int_slist_head(&list) == int_slist_tail(&list));
    CHECK(int_slist_get(&list, int_slist_head(&list)) == 7);
    CHECK(int_slist_pop_front(&list) == 7);
    CHECK(int_slist_is_empty(&list));

    CHECK(int_slist_push_back(&list, 7) == DS_OK);
    CHECK(int_slist_len(&list) == 1);
    CHECK(int_slist_head(&list) == int_slist_tail(&list));
    CHECK(int_slist_get(&list, int_slist_head(&list)) == 7);
    CHECK(int_slist_pop_front(&list) == 7);
    CHECK(int_slist_is_empty(&list));

    CHECK(int_slist_push_back(&list, 2) == DS_OK);
    CHECK(int_slist_push_back(&list, 3) == DS_OK);
    CHECK(int_slist_push_front(&list, 1) == DS_OK);
    const int expected[] = {1, 2, 3};
    CHECK(int_slist_equals(&list, expected, 3));
    CHECK(int_slist_get(&list, int_slist_head(&list)) == 1);
    CHECK(int_slist_get(&list, int_slist_tail(&list)) == 3);

    size_t i = 0;
    for (int_slist_iter it = int_slist_head(&list); it != int_slist_end(&list);
         it = int_slist_next(&list, it)) {
        CHECK(i < 3);
        CHECK(int_slist_get(&list, it) == expected[i]);
        i++;
    }
    CHECK(i == 3);
    CHECK(int_slist_next(&list, int_slist_tail(&list)) == int_slist_end(&list));

    int_slist_iter saved_head = int_slist_head(&list);
    int_slist_iter saved_tail = int_slist_tail(&list);
    CHECK(int_slist_push_front(&list, 0) == DS_OK);
    const int expected_with_zero[] = {0, 1, 2, 3};
    CHECK(int_slist_equals(&list, expected_with_zero, 4));
    CHECK(int_slist_get(&list, saved_head) == 1);
    CHECK(int_slist_get(&list, saved_tail) == 3);
    CHECK(int_slist_tail(&list) == saved_tail);
    CHECK(int_slist_pop_front(&list) == 0);
    CHECK(int_slist_pop_front(&list) == 1);
    const int expected_after_pops[] = {2, 3};
    CHECK(int_slist_equals(&list, expected_after_pops, 2));

    CHECK(int_slist_push_back(&list, 4) == DS_OK);
    const int expected_with_four[] = {2, 3, 4};
    CHECK(int_slist_equals(&list, expected_with_four, 3));
    CHECK(int_slist_get(&list, int_slist_tail(&list)) == 4);
    CHECK(int_slist_pop_front(&list) == 2);
    CHECK(int_slist_pop_front(&list) == 3);
    CHECK(int_slist_pop_front(&list) == 4);
    CHECK(int_slist_is_empty(&list));
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    CHECK(int_slist_tail(&list) == int_slist_end(&list));
    int_slist_free(&list);
}

TEST(test_insert_after_erase_after_and_iterators) {
    int_slist list;
    int_slist_init(&list);
    CHECK(int_slist_push_back(&list, 10) == DS_OK);
    CHECK(int_slist_push_back(&list, 40) == DS_OK);
    int_slist_iter saved_head = int_slist_head(&list);
    int_slist_iter saved_tail = int_slist_tail(&list);
    int_slist_iter inserted = nullptr;

    CHECK(int_slist_insert_after(&list, saved_head, 20, &inserted) == DS_OK);
    CHECK(inserted != int_slist_end(&list));
    CHECK(int_slist_get(&list, inserted) == 20);
    const int expected_middle[] = {10, 20, 40};
    CHECK(int_slist_equals(&list, expected_middle, 3));
    CHECK(int_slist_tail(&list) == saved_tail);

    CHECK(int_slist_insert_after(&list, saved_tail, 50, &inserted) == DS_OK);
    CHECK(int_slist_get(&list, inserted) == 50);
    CHECK(int_slist_tail(&list) == inserted);
    CHECK(int_slist_insert_after(&list, inserted, 60, &inserted) == DS_OK);
    CHECK(int_slist_get(&list, inserted) == 60);
    CHECK(int_slist_tail(&list) == inserted);
    CHECK(int_slist_insert_after(&list, saved_head, 15, nullptr) == DS_OK);
    const int expected_after_inserts[] = {10, 15, 20, 40, 50, 60};
    CHECK(int_slist_equals(&list, expected_after_inserts, 6));
    CHECK(int_slist_get(&list, saved_head) == 10);
    CHECK(int_slist_get(&list, saved_tail) == 40);

    int_slist_iter next = int_slist_erase_after(&list, saved_head);
    CHECK(next != int_slist_end(&list));
    CHECK(int_slist_get(&list, next) == 20);
    const int expected_after_first_erase[] = {10, 20, 40, 50, 60};
    CHECK(int_slist_equals(&list, expected_after_first_erase, 5));
    CHECK(int_slist_get(&list, saved_head) == 10);

    next = int_slist_erase_after(&list, saved_tail);
    CHECK(next != int_slist_end(&list));
    CHECK(int_slist_get(&list, next) == 60);
    const int expected_after_middle_erase[] = {10, 20, 40, 60};
    CHECK(int_slist_equals(&list, expected_after_middle_erase, 4));

    next = int_slist_erase_after(&list, saved_head);
    CHECK(next != int_slist_end(&list));
    CHECK(int_slist_get(&list, next) == 40);
    const int expected_after_second_erase[] = {10, 40, 60};
    CHECK(int_slist_equals(&list, expected_after_second_erase, 3));

    next = int_slist_erase_after(&list, saved_tail);
    CHECK(next == int_slist_end(&list));
    const int expected_after_tail_erase[] = {10, 40};
    CHECK(int_slist_equals(&list, expected_after_tail_erase, 2));
    CHECK(int_slist_tail(&list) == saved_tail);

    next = int_slist_erase_after(&list, saved_head);
    CHECK(next == int_slist_end(&list));
    CHECK(int_slist_len(&list) == 1);
    CHECK(int_slist_tail(&list) == saved_head);
    CHECK(int_slist_get(&list, saved_head) == 10);
    CHECK(int_slist_pop_front(&list) == 10);
    CHECK(int_slist_is_empty(&list));
    int_slist_free(&list);
}

TEST(test_clear_releases_nodes) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_slist list;
    int_slist_init_with(&list, &alloc);
    CHECK(int_slist_push_front(&list, 1) == DS_OK);
    CHECK(int_slist_push_back(&list, 2) == DS_OK);
    CHECK(int_slist_len(&list) == 2);
    CHECK(st.live_bytes > 0);

    int_slist_clear(&list);
    CHECK(int_slist_len(&list) == 0);
    CHECK(int_slist_is_empty(&list));
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    CHECK(int_slist_tail(&list) == int_slist_end(&list));
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);

    CHECK(int_slist_push_back(&list, 3) == DS_OK);
    CHECK(int_slist_push_back(&list, 4) == DS_OK);
    CHECK(int_slist_len(&list) == 2);
    CHECK(int_slist_erase_after(&list, int_slist_head(&list)) == int_slist_end(&list));
    CHECK(int_slist_len(&list) == 1);
    CHECK(int_slist_get(&list, int_slist_tail(&list)) == 3);
    CHECK(int_slist_pop_front(&list) == 3);
    CHECK(int_slist_is_empty(&list));
    int_slist_free(&list);
    CHECK(int_slist_len(&list) == 0);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_typed_elements) {
    pair_slist pairs;
    pair_slist_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_slist_push_back(&pairs, p1) == DS_OK);
    CHECK(pair_slist_push_front(&pairs, p2) == DS_OK);
    pair_slist_iter it = pair_slist_head(&pairs);
    CHECK(it != pair_slist_end(&pairs));
    CHECK(pair_slist_get(&pairs, it).a == 3);
    CHECK(pair_slist_get(&pairs, it).b == 4);
    pair_slist_set(&pairs, it, ((struct pair){.a = 5, .b = 6}));
    CHECK(pair_slist_get(&pairs, it).a == 5);
    it = pair_slist_next(&pairs, it);
    CHECK(pair_slist_get(&pairs, it).b == 2);
    CHECK(pair_slist_pop_front(&pairs).a == 5);
    CHECK(pair_slist_pop_front(&pairs).a == 1);
    pair_slist_free(&pairs);

    long_slist longs;
    long_slist_init(&longs);
    CHECK(long_slist_push_back(&longs, 1) == DS_OK);
    CHECK(long_slist_get(&longs, long_slist_head(&longs)) == 1L);
    CHECK(long_slist_pop_front(&longs) == 1L);
    long_slist_free(&longs);

    int_ptr_slist ptrs;
    int_ptr_slist_init(&ptrs);
    int pointed = 9;
    CHECK(int_ptr_slist_push_back(&ptrs, nullptr) == DS_OK);
    CHECK(int_ptr_slist_push_back(&ptrs, &pointed) == DS_OK);
    CHECK(int_ptr_slist_get(&ptrs, int_ptr_slist_head(&ptrs)) == nullptr);
    CHECK(int_ptr_slist_get(&ptrs, int_ptr_slist_tail(&ptrs)) == &pointed);
    CHECK(int_ptr_slist_pop_front(&ptrs) == nullptr);
    CHECK(int_ptr_slist_pop_front(&ptrs) == &pointed);
    CHECK(int_ptr_slist_is_empty(&ptrs));
    int_ptr_slist_free(&ptrs);
}

TEST(test_direct_runtime_api_and_size_overflow) {
    ds_slist list;
    ds_slist_init(&list, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    int c = 3;
    int value = 0;
    CHECK(ds_slist_push_back(&list, &a) == DS_OK);
    CHECK(ds_slist_push_front(&list, &b) == DS_OK);
    CHECK(ds_slist_get(&list, ds_slist_head(&list), &value) == &value);
    CHECK(value == 2);
    ds_slist_iter it = nullptr;
    CHECK(ds_slist_insert_after(&list, ds_slist_head(&list), &c, &it) == DS_OK);
    CHECK(it != ds_slist_end(&list));
    CHECK(ds_slist_get(&list, it, &value) == &value);
    CHECK(value == 3);
    ds_slist_set(&list, it, &a);
    CHECK(ds_slist_get(&list, it, &value) == &value);
    CHECK(value == 1);
    CHECK(ds_slist_pop_front(&list, &value) == &value);
    CHECK(value == 2);
    ds_slist_iter next = ds_slist_erase_after(&list, ds_slist_head(&list));
    CHECK(next == ds_slist_end(&list));
    CHECK(ds_slist_len(&list) == 1);
    CHECK(ds_slist_pop_front(&list, &value) == &value);
    CHECK(value == 1);
    CHECK(ds_slist_is_empty(&list));
    ds_slist_free(&list);

    ds_slist huge;
    ds_slist_init(&huge, SIZE_MAX, nullptr);
    int v = 1;
    CHECK(ds_slist_push_back(&huge, &v) == DS_ERR_OVERFLOW);
    CHECK(ds_slist_len(&huge) == 0);
    CHECK(ds_slist_head(&huge) == ds_slist_end(&huge));
    CHECK(ds_slist_tail(&huge) == ds_slist_end(&huge));
    CHECK(ds_slist_push_front(&huge, &v) == DS_ERR_OVERFLOW);
    CHECK(ds_slist_len(&huge) == 0);
    CHECK(ds_slist_head(&huge) == ds_slist_end(&huge));
    ds_slist_free(&huge);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_slist list;
    int_slist_init_with(&list, &alloc);
    st.fail_alloc = true;
    CHECK(int_slist_push_back(&list, 1) == DS_ERR_NOMEM);
    CHECK(int_slist_len(&list) == 0);
    CHECK(int_slist_head(&list) == int_slist_end(&list));
    CHECK(int_slist_tail(&list) == int_slist_end(&list));
    CHECK(int_slist_push_front(&list, 1) == DS_ERR_NOMEM);
    CHECK(int_slist_len(&list) == 0);
    CHECK(st.live_bytes == 0);

    st.fail_alloc = false;
    CHECK(int_slist_push_back(&list, 10) == DS_OK);
    CHECK(int_slist_push_back(&list, 20) == DS_OK);
    CHECK(int_slist_push_back(&list, 30) == DS_OK);
    const int expected[] = {10, 20, 30};
    CHECK(int_slist_equals(&list, expected, 3));
    size_t live_before = st.live_bytes;
    int_slist_iter saved_head = int_slist_head(&list);
    int_slist_iter saved_tail = int_slist_tail(&list);
    int_slist_iter out = saved_head;

    st.fail_alloc = true;
    CHECK(int_slist_push_front(&list, 0) == DS_ERR_NOMEM);
    CHECK(int_slist_len(&list) == 3);
    CHECK(int_slist_head(&list) == saved_head);
    CHECK(int_slist_tail(&list) == saved_tail);
    CHECK(int_slist_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);
    CHECK(int_slist_push_back(&list, 40) == DS_ERR_NOMEM);
    CHECK(int_slist_len(&list) == 3);
    CHECK(int_slist_head(&list) == saved_head);
    CHECK(int_slist_tail(&list) == saved_tail);
    CHECK(int_slist_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);

    out = saved_head;
    CHECK(int_slist_insert_after(&list, saved_tail, 99, &out) == DS_ERR_NOMEM);
    CHECK(out == saved_head);
    CHECK(int_slist_len(&list) == 3);
    CHECK(int_slist_head(&list) == saved_head);
    CHECK(int_slist_tail(&list) == saved_tail);
    CHECK(int_slist_equals(&list, expected, 3));
    CHECK(st.live_bytes == live_before);

    st.fail_alloc = false;
    CHECK(int_slist_insert_after(&list, saved_head, 15, &out) == DS_OK);
    CHECK(out != int_slist_end(&list));
    CHECK(int_slist_get(&list, out) == 15);
    const int expected_after_retry[] = {10, 15, 20, 30};
    CHECK(int_slist_equals(&list, expected_after_retry, 4));
    int_slist_free(&list);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

int main(void) {
    test_state ts = {0};
    printf("slist tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_traversal);
    RUN_TEST(&ts, test_insert_after_erase_after_and_iterators);
    RUN_TEST(&ts, test_clear_releases_nodes);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api_and_size_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
