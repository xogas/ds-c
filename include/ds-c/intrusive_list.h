#ifndef DS_C_INTRUSIVE_LIST_H
#define DS_C_INTRUSIVE_LIST_H

#include <stddef.h>

/*
 * Intrusive doubly linked list. Caller owns the list, nodes, and elements; the
 * list never allocates, copies, or frees. Not thread-safe.
 *
 * head is a sentinel: the first node is head.next and the last is head.prev.
 * Nodes must be detached before insertion. pos must be a node in the same list
 * or &list->head.
 */
struct ds_intrusive_list_node {
    struct ds_intrusive_list_node *prev;
    struct ds_intrusive_list_node *next;
};

struct ds_intrusive_list {
    struct ds_intrusive_list_node head;
    size_t len;
};

#define DS_INTRUSIVE_LIST_ENTRY(node, type, member) ((type *)((char *)(node) - offsetof(type, member)))

void ds_intrusive_list_init(struct ds_intrusive_list *intrusive_list);

void ds_intrusive_list_node_init(struct ds_intrusive_list_node *node);

size_t ds_intrusive_list_len(const struct ds_intrusive_list *intrusive_list);

void ds_intrusive_list_push_front(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node);

void ds_intrusive_list_push_back(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node);

void ds_intrusive_list_insert_before(
    struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *pos, struct ds_intrusive_list_node *node
);

void ds_intrusive_list_remove(struct ds_intrusive_list *intrusive_list, struct ds_intrusive_list_node *node);

#endif /* DS_C_INTRUSIVE_LIST_H */
