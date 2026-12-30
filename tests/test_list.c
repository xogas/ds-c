#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/list.h"
#include "ds-c/status.h"
#include "test.h"

static bool values_match(const struct ds_list *list, const int32_t *expected, size_t count) {
    if (list->len != count) {
        return false;
    }

    const struct ds_list_node *node = list->sentinel.next;
    for (size_t i = 0; i < count; i++) {
        if (node == &list->sentinel || node->value != expected[i]) {
            return false;
        }
        node = node->next;
    }
    if (node != &list->sentinel) {
        return false;
    }

    node = list->sentinel.prev;
    for (size_t i = count; i > 0; i--) {
        if (node == &list->sentinel || node->value != expected[i - 1]) {
            return false;
        }
        node = node->prev;
    }
    if (node != &list->sentinel) {
        return false;
    }
    return list->sentinel.next->prev == &list->sentinel && list->sentinel.prev->next == &list->sentinel;
}

TEST(test_init_and_empty) {
    struct ds_list list;
    ds_list_init(&list);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);

    int32_t out = -1;
    TEST_ASSERT(!ds_list_pop_front(&list, &out));
    TEST_ASSERT(!ds_list_pop_back(&list, &out));
    TEST_ASSERT(!ds_list_peek_front(&list, &out));
    TEST_ASSERT(!ds_list_peek_back(&list, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(list.len == 0);

    ds_list_clear(&list);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);
    ds_list_free(&list);
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);
    ds_list_free(&list);
}

TEST(test_push_pop_both_ends) {
    struct ds_list list;
    ds_list_init(&list);

    TEST_ASSERT(ds_list_push_back(&list, 2) == DS_OK);
    TEST_ASSERT(ds_list_push_back(&list, 3) == DS_OK);
    TEST_ASSERT(ds_list_push_front(&list, 1) == DS_OK);
    int32_t expected[] = { 1, 2, 3 };
    TEST_ASSERT(values_match(&list, expected, 3));
    TEST_ASSERT(list.sentinel.next->value == 1);
    TEST_ASSERT(list.sentinel.prev->value == 3);

    int32_t out = 0;
    TEST_ASSERT(ds_list_peek_front(&list, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_list_peek_back(&list, &out));
    TEST_ASSERT(out == 3);

    TEST_ASSERT(ds_list_pop_front(&list, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_list_pop_back(&list, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_list_pop_front(&list, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);
    TEST_ASSERT(!ds_list_pop_front(&list, &out));
    TEST_ASSERT(!ds_list_pop_back(&list, &out));
    ds_list_free(&list);
}

TEST(test_insert_remove) {
    struct ds_list list;
    ds_list_init(&list);

    TEST_ASSERT(ds_list_insert(&list, 0, 1) == DS_OK);
    TEST_ASSERT(ds_list_insert(&list, 1, 3) == DS_OK);
    TEST_ASSERT(ds_list_insert(&list, 1, 2) == DS_OK);
    TEST_ASSERT(ds_list_insert(&list, list.len, 4) == DS_OK);
    TEST_ASSERT(ds_list_insert(&list, 0, 0) == DS_OK);
    int32_t expected1[] = { 0, 1, 2, 3, 4 };
    TEST_ASSERT(values_match(&list, expected1, 5));

    TEST_ASSERT(ds_list_remove(&list, 2) == 2);
    int32_t expected2[] = { 0, 1, 3, 4 };
    TEST_ASSERT(values_match(&list, expected2, 4));

    TEST_ASSERT(ds_list_remove(&list, 0) == 0);
    TEST_ASSERT(ds_list_remove(&list, list.len - 1) == 4);
    int32_t expected3[] = { 1, 3 };
    TEST_ASSERT(values_match(&list, expected3, 2));

    TEST_ASSERT(ds_list_remove(&list, 1) == 3);
    TEST_ASSERT(ds_list_remove(&list, 0) == 1);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(values_match(&list, expected3, 0));
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);
    ds_list_free(&list);
}

TEST(test_clear_and_reuse) {
    struct ds_list list;
    ds_list_init(&list);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_list_push_back(&list, i) == DS_OK);
    }
    TEST_ASSERT(list.len == 100);
    TEST_ASSERT(list.sentinel.next->value == 0);
    TEST_ASSERT(list.sentinel.prev->value == 99);

    ds_list_clear(&list);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.sentinel.next == &list.sentinel);
    TEST_ASSERT(list.sentinel.prev == &list.sentinel);

    TEST_ASSERT(ds_list_push_front(&list, 7) == DS_OK);
    TEST_ASSERT(ds_list_push_back(&list, 8) == DS_OK);
    int32_t expected[] = { 7, 8 };
    TEST_ASSERT(values_match(&list, expected, 2));
    ds_list_free(&list);
}

int main(void) {
    struct test_state state = { 0 };
    printf("list tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_push_pop_both_ends);
    RUN_TEST(&state, test_insert_remove);
    RUN_TEST(&state, test_clear_and_reuse);
    TEST_SUMMARY(&state);
}
