#include <stddef.h>
#include <stdio.h>

#include "ds-c/intrusive_list.h"
#include "test.h"

struct item {
    int value;
    struct ds_intrusive_list_node node;
};

static bool values_match(struct ds_intrusive_list *intrusive_list, const int *expected, size_t count) {
    if (ds_intrusive_list_len(intrusive_list) != count) {
        return false;
    }

    struct ds_intrusive_list_node *node = intrusive_list->head.next;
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
    struct ds_intrusive_list intrusive_list;
    ds_intrusive_list_init(&intrusive_list);
    TEST_ASSERT(ds_intrusive_list_len(&intrusive_list) == 0);
    TEST_ASSERT(intrusive_list.head.next == &intrusive_list.head);
    TEST_ASSERT(intrusive_list.head.prev == &intrusive_list.head);

    struct ds_intrusive_list_node node;
    ds_intrusive_list_node_init(&node);
    TEST_ASSERT(node.next == &node);
    TEST_ASSERT(node.prev == &node);
}

TEST(test_push_front_back) {
    struct ds_intrusive_list intrusive_list;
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
    TEST_ASSERT(values_match(&intrusive_list, expected, 3));
    TEST_ASSERT(intrusive_list.head.next == &c.node);
    TEST_ASSERT(intrusive_list.head.prev == &b.node);
    TEST_ASSERT(c.node.prev == &intrusive_list.head);
    TEST_ASSERT(b.node.next == &intrusive_list.head);
}

TEST(test_insert_before) {
    struct ds_intrusive_list intrusive_list;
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
    TEST_ASSERT(values_match(&intrusive_list, expected1, 3));

    ds_intrusive_list_insert_before(&intrusive_list, &intrusive_list.head, &four.node);
    ds_intrusive_list_insert_before(&intrusive_list, intrusive_list.head.next, &zero.node);
    const int expected2[] = { 0, 1, 2, 3, 4 };
    TEST_ASSERT(values_match(&intrusive_list, expected2, 5));
}

TEST(test_remove) {
    struct ds_intrusive_list intrusive_list;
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
    TEST_ASSERT(two.node.prev == &two.node);
    TEST_ASSERT(two.node.next == &two.node);
    const int expected1[] = { 1, 3, 4 };
    TEST_ASSERT(values_match(&intrusive_list, expected1, 3));

    ds_intrusive_list_remove(&intrusive_list, intrusive_list.head.next);
    ds_intrusive_list_remove(&intrusive_list, intrusive_list.head.prev);
    const int expected2[] = { 3 };
    TEST_ASSERT(values_match(&intrusive_list, expected2, 1));

    ds_intrusive_list_remove(&intrusive_list, &three.node);
    TEST_ASSERT(ds_intrusive_list_len(&intrusive_list) == 0);
    TEST_ASSERT(intrusive_list.head.next == &intrusive_list.head);
    TEST_ASSERT(intrusive_list.head.prev == &intrusive_list.head);

    ds_intrusive_list_push_front(&intrusive_list, &two.node);
    const int expected3[] = { 2 };
    TEST_ASSERT(values_match(&intrusive_list, expected3, 1));
}

int main(void) {
    struct test_state state = { 0 };
    printf("intrusive_list tests:\n");
    RUN_TEST(&state, test_init);
    RUN_TEST(&state, test_push_front_back);
    RUN_TEST(&state, test_insert_before);
    RUN_TEST(&state, test_remove);
    TEST_SUMMARY(&state);
}
