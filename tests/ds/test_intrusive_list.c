#include <stddef.h>
#include <stdio.h>

#include "ds/intrusive_list.h"
#include "test_common.h"

struct item {
    int value;
    ds_intrusive_list_node node;
};

static bool values_match(ds_intrusive_list *intrusive_list, const int *expected, size_t count) {
    if (ds_intrusive_list_len(intrusive_list) != count) {
        return false;
    }

    ds_intrusive_list_node *node = intrusive_list->head.next;
    for (size_t i = 0; i < count; i++) {
        if (node == &intrusive_list->head) {
            return false;
        }
        struct item *item = DS_INTRUSIVE_LIST_ENTRY(node, struct item, node);
        if (item->value != expected[i]) {
            return false;
        }
        node = node->next;
    }
    if (node != &intrusive_list->head) {
        return false;
    }

    node = intrusive_list->head.prev;
    for (size_t i = count; i > 0; i--) {
        if (node == &intrusive_list->head) {
            return false;
        }
        struct item *item = DS_INTRUSIVE_LIST_ENTRY(node, struct item, node);
        if (item->value != expected[i - 1]) {
            return false;
        }
        node = node->prev;
    }
    return node == &intrusive_list->head;
}

TEST(test_init) {
    ds_intrusive_list intrusive_list;
    ds_intrusive_list_init(&intrusive_list);
    CHECK(ds_intrusive_list_len(&intrusive_list) == 0);
    CHECK(intrusive_list.head.next == &intrusive_list.head);
    CHECK(intrusive_list.head.prev == &intrusive_list.head);

    ds_intrusive_list_node node;
    ds_intrusive_list_node_init(&node);
    CHECK(node.next == &node);
    CHECK(node.prev == &node);
}

TEST(test_push_front_back) {
    ds_intrusive_list intrusive_list;
    ds_intrusive_list_init(&intrusive_list);
    struct item a = { .value = 1 };
    struct item b = { .value = 2 };
    struct item c = { .value = 3 };
    ds_intrusive_list_node_init(&a.node);
    ds_intrusive_list_node_init(&b.node);
    ds_intrusive_list_node_init(&c.node);

    ds_intrusive_list_push_front(&intrusive_list, &c.node);
    ds_intrusive_list_push_back(&intrusive_list, &a.node);
    ds_intrusive_list_push_back(&intrusive_list, &b.node);
    const int expected[] = { 3, 1, 2 };
    CHECK(values_match(&intrusive_list, expected, 3));
    CHECK(intrusive_list.head.next == &c.node);
    CHECK(intrusive_list.head.prev == &b.node);
    CHECK(c.node.prev == &intrusive_list.head);
    CHECK(b.node.next == &intrusive_list.head);
}

TEST(test_insert_before) {
    ds_intrusive_list intrusive_list;
    ds_intrusive_list_init(&intrusive_list);
    struct item one = { .value = 1 };
    struct item two = { .value = 2 };
    struct item three = { .value = 3 };
    struct item zero = { .value = 0 };
    struct item four = { .value = 4 };
    ds_intrusive_list_node_init(&one.node);
    ds_intrusive_list_node_init(&two.node);
    ds_intrusive_list_node_init(&three.node);
    ds_intrusive_list_node_init(&zero.node);
    ds_intrusive_list_node_init(&four.node);

    ds_intrusive_list_push_back(&intrusive_list, &one.node);
    ds_intrusive_list_push_back(&intrusive_list, &three.node);
    ds_intrusive_list_insert_before(&intrusive_list, &three.node, &two.node);
    const int expected1[] = { 1, 2, 3 };
    CHECK(values_match(&intrusive_list, expected1, 3));

    ds_intrusive_list_insert_before(&intrusive_list, &intrusive_list.head, &four.node);
    ds_intrusive_list_insert_before(&intrusive_list, intrusive_list.head.next, &zero.node);
    const int expected2[] = { 0, 1, 2, 3, 4 };
    CHECK(values_match(&intrusive_list, expected2, 5));
}

TEST(test_remove) {
    ds_intrusive_list intrusive_list;
    ds_intrusive_list_init(&intrusive_list);
    struct item one = { .value = 1 };
    struct item two = { .value = 2 };
    struct item three = { .value = 3 };
    struct item four = { .value = 4 };
    ds_intrusive_list_node_init(&one.node);
    ds_intrusive_list_node_init(&two.node);
    ds_intrusive_list_node_init(&three.node);
    ds_intrusive_list_node_init(&four.node);

    ds_intrusive_list_push_back(&intrusive_list, &one.node);
    ds_intrusive_list_push_back(&intrusive_list, &two.node);
    ds_intrusive_list_push_back(&intrusive_list, &three.node);
    ds_intrusive_list_push_back(&intrusive_list, &four.node);

    ds_intrusive_list_remove(&intrusive_list, &two.node);
    CHECK(two.node.prev == &two.node);
    CHECK(two.node.next == &two.node);
    const int expected1[] = { 1, 3, 4 };
    CHECK(values_match(&intrusive_list, expected1, 3));

    ds_intrusive_list_remove(&intrusive_list, intrusive_list.head.next);
    ds_intrusive_list_remove(&intrusive_list, intrusive_list.head.prev);
    const int expected2[] = { 3 };
    CHECK(values_match(&intrusive_list, expected2, 1));

    ds_intrusive_list_remove(&intrusive_list, &three.node);
    CHECK(ds_intrusive_list_len(&intrusive_list) == 0);
    CHECK(intrusive_list.head.next == &intrusive_list.head);
    CHECK(intrusive_list.head.prev == &intrusive_list.head);

    ds_intrusive_list_push_front(&intrusive_list, &two.node);
    const int expected3[] = { 2 };
    CHECK(values_match(&intrusive_list, expected3, 1));
}

int main(void) {
    test_state ts = { 0 };
    printf("intrusive_list tests:\n");
    RUN_TEST(&ts, test_init);
    RUN_TEST(&ts, test_push_front_back);
    RUN_TEST(&ts, test_insert_before);
    RUN_TEST(&ts, test_remove);
    TEST_SUMMARY(&ts);
}
