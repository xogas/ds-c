#ifndef DS_C_INTRUSIVE_LIST_H
#define DS_C_INTRUSIVE_LIST_H

#include <stddef.h>

/*
 * Intrusive doubly linked list. Caller owns intrusive_list, nodes, and elements; the
 * list never allocates, copies, or frees. All operations are O(1). Not
 * thread-safe.
 *
 * head is a sentinel: the first node is head.next and the last is head.prev.
 * Nodes must be detached (self-linked by ds_intrusive_list_node_init or remove) before
 * insertion. pos must be a node in the same intrusive_list or &intrusive_list->head.
 */
typedef struct ds_intrusive_list_node {
    struct ds_intrusive_list_node *prev;
    struct ds_intrusive_list_node *next;
} ds_intrusive_list_node;

typedef struct ds_intrusive_list {
    ds_intrusive_list_node head;
    size_t len;
} ds_intrusive_list;

/* Recovers the enclosing object from an embedded node. */
#define DS_INTRUSIVE_LIST_ENTRY(node, type, member) \
    ((type *)((char *)(node) - offsetof(type, member)))

void ds_intrusive_list_init(ds_intrusive_list *intrusive_list);

void ds_intrusive_list_node_init(ds_intrusive_list_node *node);

size_t ds_intrusive_list_len(const ds_intrusive_list *intrusive_list);

void ds_intrusive_list_push_front(ds_intrusive_list *intrusive_list, ds_intrusive_list_node *node);

void ds_intrusive_list_push_back(ds_intrusive_list *intrusive_list, ds_intrusive_list_node *node);

void ds_intrusive_list_insert_before(
    ds_intrusive_list *intrusive_list, ds_intrusive_list_node *pos, ds_intrusive_list_node *node
);

void ds_intrusive_list_remove(ds_intrusive_list *intrusive_list, ds_intrusive_list_node *node);

#endif /* DS_C_INTRUSIVE_LIST_H */
