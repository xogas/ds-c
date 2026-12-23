#include <assert.h>

#include "ds/ilist.h"

static void ilist_link_between(ds_ilist_node *prev, ds_ilist_node *node, ds_ilist_node *next) {
    node->prev = prev;
    node->next = next;
    prev->next = node;
    next->prev = node;
}

void ds_ilist_init(ds_ilist *ilist) {
    assert(ilist != nullptr);
    ilist->head.prev = &ilist->head;
    ilist->head.next = &ilist->head;
    ilist->len = 0;
}

void ds_ilist_node_init(ds_ilist_node *node) {
    assert(node != nullptr);
    node->prev = node;
    node->next = node;
}

size_t ds_ilist_len(const ds_ilist *ilist) {
    assert(ilist != nullptr);
    return ilist->len;
}

void ds_ilist_insert_before(ds_ilist *ilist, ds_ilist_node *pos, ds_ilist_node *node) {
    assert(ilist != nullptr);
    assert(pos != nullptr);
    assert(node != nullptr);
    assert(node != &ilist->head);
    assert(pos != node);
    assert(node->prev == node && node->next == node);
    ilist_link_between(pos->prev, node, pos);
    ilist->len++;
}

void ds_ilist_push_front(ds_ilist *ilist, ds_ilist_node *node) {
    assert(ilist != nullptr);
    ds_ilist_insert_before(ilist, ilist->head.next, node);
}

void ds_ilist_push_back(ds_ilist *ilist, ds_ilist_node *node) {
    assert(ilist != nullptr);
    ds_ilist_insert_before(ilist, &ilist->head, node);
}

void ds_ilist_remove(ds_ilist *ilist, ds_ilist_node *node) {
    assert(ilist != nullptr);
    assert(node != nullptr);
    assert(node != &ilist->head);
    assert(ilist->len > 0);
    assert(node->prev != node && node->next != node);
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node;
    node->next = node;
    ilist->len--;
}
