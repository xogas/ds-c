#include "ds-c/intrusive_list.h"

#include <assert.h>

static void intrusive_list_link_between(
    struct ds_intrusive_list_node *prev, struct ds_intrusive_list_node *node, struct ds_intrusive_list_node *next
) {
    node->prev = prev;
    node->next = next;
    prev->next = node;
    next->prev = node;
}

void ds_intrusive_list_init(struct ds_intrusive_list *intrusive_list) {
    assert(intrusive_list != nullptr);
    intrusive_list->head.prev = &intrusive_list->head;
    intrusive_list->head.next = &intrusive_list->head;
    intrusive_list->len = 0;
}

void ds_intrusive_list_node_init(struct ds_intrusive_list_node *node) {
    assert(node != nullptr);
    node->prev = node;
    node->next = node;
}

size_t ds_intrusive_list_len(const struct ds_intrusive_list *intrusive_list) {
    assert(intrusive_list != nullptr);
    return intrusive_list->len;
}

void ds_intrusive_list_insert_before(
    struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *pos, struct ds_intrusive_list_node *node
) {
    assert(intrusive_list != nullptr);
    assert(pos != nullptr);
    assert(node != nullptr);
    assert(node != &intrusive_list->head);
    assert(pos != node);
    assert(node->prev == node && node->next == node);
    intrusive_list_link_between(pos->prev, node, pos);
    intrusive_list->len++;
}

void ds_intrusive_list_push_front(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node) {
    assert(intrusive_list != nullptr);
    ds_intrusive_list_insert_before(intrusive_list, intrusive_list->head.next, node);
}

void ds_intrusive_list_push_back(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node) {
    assert(intrusive_list != nullptr);
    ds_intrusive_list_insert_before(intrusive_list, &intrusive_list->head, node);
}

void ds_intrusive_list_remove(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node) {
    assert(intrusive_list != nullptr);
    assert(node != nullptr);
    assert(node != &intrusive_list->head);
    assert(intrusive_list->len > 0);
    assert(node->prev != node && node->next != node);
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node;
    node->next = node;
    intrusive_list->len--;
}
