#include <assert.h>

#include "datastruct/list.h"

static void list_link_between(ds_list_node *prev, ds_list_node *node, ds_list_node *next) {
    node->prev = prev;
    node->next = next;
    prev->next = node;
    next->prev = node;
}

void ds_list_init(ds_list *list) {
    assert(list != nullptr);
    list->head.prev = &list->head;
    list->head.next = &list->head;
    list->len = 0;
}

void ds_list_node_init(ds_list_node *node) {
    assert(node != nullptr);
    node->prev = node;
    node->next = node;
}

size_t ds_list_len(const ds_list *list) {
    assert(list != nullptr);
    return list->len;
}

void ds_list_insert_before(ds_list *list, ds_list_node *pos, ds_list_node *node) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(node != nullptr);
    assert(node != &list->head);
    assert(pos != node);
    assert(node->prev == node && node->next == node);
    list_link_between(pos->prev, node, pos);
    list->len++;
}

void ds_list_push_front(ds_list *list, ds_list_node *node) {
    assert(list != nullptr);
    ds_list_insert_before(list, list->head.next, node);
}

void ds_list_push_back(ds_list *list, ds_list_node *node) {
    assert(list != nullptr);
    ds_list_insert_before(list, &list->head, node);
}

void ds_list_remove(ds_list *list, ds_list_node *node) {
    assert(list != nullptr);
    assert(node != nullptr);
    assert(node != &list->head);
    assert(list->len > 0);
    assert(node->prev != node && node->next != node);
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node;
    node->next = node;
    list->len--;
}
