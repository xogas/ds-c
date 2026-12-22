#include <stddef.h>
#include <stdio.h>

#include "datastruct/list.h"
#include "test_common.h"

struct item {
    int value;
    ds_list_node node;
};

static bool values_match(ds_list *list, const int *expected, size_t count) {
    if (ds_list_len(list) != count) {
        return false;
    }

    ds_list_node *node = list->head.next;
    for (size_t i = 0; i < count; i++) {
        if (node == &list->head) {
            return false;
        }
        struct item *item = DS_LIST_ENTRY(node, struct item, node);
        if (item->value != expected[i]) {
            return false;
        }
        node = node->next;
    }
    if (node != &list->head) {
        return false;
    }

    node = list->head.prev;
    for (size_t i = count; i > 0; i--) {
        if (node == &list->head) {
            return false;
        }
        struct item *item = DS_LIST_ENTRY(node, struct item, node);
        if (item->value != expected[i - 1]) {
            return false;
        }
        node = node->prev;
    }
    return node == &list->head;
}

TEST(test_init) {
    ds_list list;
    ds_list_init(&list);
    CHECK(ds_list_len(&list) == 0);
    CHECK(list.head.next == &list.head);
    CHECK(list.head.prev == &list.head);

    ds_list_node node;
    ds_list_node_init(&node);
    CHECK(node.next == &node);
    CHECK(node.prev == &node);
}

TEST(test_push_front_back) {
    ds_list list;
    ds_list_init(&list);
    struct item a = {.value = 1};
    struct item b = {.value = 2};
    struct item c = {.value = 3};
    ds_list_node_init(&a.node);
    ds_list_node_init(&b.node);
    ds_list_node_init(&c.node);

    ds_list_push_front(&list, &c.node);
    ds_list_push_back(&list, &a.node);
    ds_list_push_back(&list, &b.node);
    const int expected[] = {3, 1, 2};
    CHECK(values_match(&list, expected, 3));
    CHECK(list.head.next == &c.node);
    CHECK(list.head.prev == &b.node);
    CHECK(c.node.prev == &list.head);
    CHECK(b.node.next == &list.head);
}

TEST(test_insert_before) {
    ds_list list;
    ds_list_init(&list);
    struct item one = {.value = 1};
    struct item two = {.value = 2};
    struct item three = {.value = 3};
    struct item zero = {.value = 0};
    struct item four = {.value = 4};
    ds_list_node_init(&one.node);
    ds_list_node_init(&two.node);
    ds_list_node_init(&three.node);
    ds_list_node_init(&zero.node);
    ds_list_node_init(&four.node);

    ds_list_push_back(&list, &one.node);
    ds_list_push_back(&list, &three.node);
    ds_list_insert_before(&list, &three.node, &two.node);
    const int expected1[] = {1, 2, 3};
    CHECK(values_match(&list, expected1, 3));

    ds_list_insert_before(&list, &list.head, &four.node);
    ds_list_insert_before(&list, list.head.next, &zero.node);
    const int expected2[] = {0, 1, 2, 3, 4};
    CHECK(values_match(&list, expected2, 5));
}

TEST(test_remove) {
    ds_list list;
    ds_list_init(&list);
    struct item one = {.value = 1};
    struct item two = {.value = 2};
    struct item three = {.value = 3};
    struct item four = {.value = 4};
    ds_list_node_init(&one.node);
    ds_list_node_init(&two.node);
    ds_list_node_init(&three.node);
    ds_list_node_init(&four.node);

    ds_list_push_back(&list, &one.node);
    ds_list_push_back(&list, &two.node);
    ds_list_push_back(&list, &three.node);
    ds_list_push_back(&list, &four.node);

    ds_list_remove(&list, &two.node);
    CHECK(two.node.prev == &two.node);
    CHECK(two.node.next == &two.node);
    const int expected1[] = {1, 3, 4};
    CHECK(values_match(&list, expected1, 3));

    ds_list_remove(&list, list.head.next);
    ds_list_remove(&list, list.head.prev);
    const int expected2[] = {3};
    CHECK(values_match(&list, expected2, 1));

    ds_list_remove(&list, &three.node);
    CHECK(ds_list_len(&list) == 0);
    CHECK(list.head.next == &list.head);
    CHECK(list.head.prev == &list.head);

    ds_list_push_front(&list, &two.node);
    const int expected3[] = {2};
    CHECK(values_match(&list, expected3, 1));
}

int main(void) {
    test_state ts = {0};
    printf("list tests:\n");
    RUN_TEST(&ts, test_init);
    RUN_TEST(&ts, test_push_front_back);
    RUN_TEST(&ts, test_insert_before);
    RUN_TEST(&ts, test_remove);
    TEST_SUMMARY(&ts);
}
