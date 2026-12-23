#include <stddef.h>
#include <stdio.h>

#include "ds/ilist.h"
#include "test_common.h"

struct item {
    int value;
    ds_ilist_node node;
};

static bool values_match(ds_ilist *ilist, const int *expected, size_t count) {
    if (ds_ilist_len(ilist) != count) {
        return false;
    }

    ds_ilist_node *node = ilist->head.next;
    for (size_t i = 0; i < count; i++) {
        if (node == &ilist->head) {
            return false;
        }
        struct item *item = DS_ILIST_ENTRY(node, struct item, node);
        if (item->value != expected[i]) {
            return false;
        }
        node = node->next;
    }
    if (node != &ilist->head) {
        return false;
    }

    node = ilist->head.prev;
    for (size_t i = count; i > 0; i--) {
        if (node == &ilist->head) {
            return false;
        }
        struct item *item = DS_ILIST_ENTRY(node, struct item, node);
        if (item->value != expected[i - 1]) {
            return false;
        }
        node = node->prev;
    }
    return node == &ilist->head;
}

TEST(test_init) {
    ds_ilist ilist;
    ds_ilist_init(&ilist);
    CHECK(ds_ilist_len(&ilist) == 0);
    CHECK(ilist.head.next == &ilist.head);
    CHECK(ilist.head.prev == &ilist.head);

    ds_ilist_node node;
    ds_ilist_node_init(&node);
    CHECK(node.next == &node);
    CHECK(node.prev == &node);
}

TEST(test_push_front_back) {
    ds_ilist ilist;
    ds_ilist_init(&ilist);
    struct item a = {.value = 1};
    struct item b = {.value = 2};
    struct item c = {.value = 3};
    ds_ilist_node_init(&a.node);
    ds_ilist_node_init(&b.node);
    ds_ilist_node_init(&c.node);

    ds_ilist_push_front(&ilist, &c.node);
    ds_ilist_push_back(&ilist, &a.node);
    ds_ilist_push_back(&ilist, &b.node);
    const int expected[] = {3, 1, 2};
    CHECK(values_match(&ilist, expected, 3));
    CHECK(ilist.head.next == &c.node);
    CHECK(ilist.head.prev == &b.node);
    CHECK(c.node.prev == &ilist.head);
    CHECK(b.node.next == &ilist.head);
}

TEST(test_insert_before) {
    ds_ilist ilist;
    ds_ilist_init(&ilist);
    struct item one = {.value = 1};
    struct item two = {.value = 2};
    struct item three = {.value = 3};
    struct item zero = {.value = 0};
    struct item four = {.value = 4};
    ds_ilist_node_init(&one.node);
    ds_ilist_node_init(&two.node);
    ds_ilist_node_init(&three.node);
    ds_ilist_node_init(&zero.node);
    ds_ilist_node_init(&four.node);

    ds_ilist_push_back(&ilist, &one.node);
    ds_ilist_push_back(&ilist, &three.node);
    ds_ilist_insert_before(&ilist, &three.node, &two.node);
    const int expected1[] = {1, 2, 3};
    CHECK(values_match(&ilist, expected1, 3));

    ds_ilist_insert_before(&ilist, &ilist.head, &four.node);
    ds_ilist_insert_before(&ilist, ilist.head.next, &zero.node);
    const int expected2[] = {0, 1, 2, 3, 4};
    CHECK(values_match(&ilist, expected2, 5));
}

TEST(test_remove) {
    ds_ilist ilist;
    ds_ilist_init(&ilist);
    struct item one = {.value = 1};
    struct item two = {.value = 2};
    struct item three = {.value = 3};
    struct item four = {.value = 4};
    ds_ilist_node_init(&one.node);
    ds_ilist_node_init(&two.node);
    ds_ilist_node_init(&three.node);
    ds_ilist_node_init(&four.node);

    ds_ilist_push_back(&ilist, &one.node);
    ds_ilist_push_back(&ilist, &two.node);
    ds_ilist_push_back(&ilist, &three.node);
    ds_ilist_push_back(&ilist, &four.node);

    ds_ilist_remove(&ilist, &two.node);
    CHECK(two.node.prev == &two.node);
    CHECK(two.node.next == &two.node);
    const int expected1[] = {1, 3, 4};
    CHECK(values_match(&ilist, expected1, 3));

    ds_ilist_remove(&ilist, ilist.head.next);
    ds_ilist_remove(&ilist, ilist.head.prev);
    const int expected2[] = {3};
    CHECK(values_match(&ilist, expected2, 1));

    ds_ilist_remove(&ilist, &three.node);
    CHECK(ds_ilist_len(&ilist) == 0);
    CHECK(ilist.head.next == &ilist.head);
    CHECK(ilist.head.prev == &ilist.head);

    ds_ilist_push_front(&ilist, &two.node);
    const int expected3[] = {2};
    CHECK(values_match(&ilist, expected3, 1));
}

int main(void) {
    test_state ts = {0};
    printf("ilist tests:\n");
    RUN_TEST(&ts, test_init);
    RUN_TEST(&ts, test_push_front_back);
    RUN_TEST(&ts, test_insert_before);
    RUN_TEST(&ts, test_remove);
    TEST_SUMMARY(&ts);
}
