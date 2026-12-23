#ifndef DS_C_ILIST_H
#define DS_C_ILIST_H

#include <stddef.h>

/*
 * Intrusive doubly linked list. Caller owns ilist, nodes, and elements; the
 * list never allocates, copies, or frees. All operations are O(1). Not
 * thread-safe.
 *
 * head is a sentinel: the first node is head.next and the last is head.prev.
 * Nodes must be detached (self-linked by ds_ilist_node_init or remove) before
 * insertion. pos must be a node in the same ilist or &ilist->head.
 */
typedef struct ds_ilist_node {
    struct ds_ilist_node *prev;
    struct ds_ilist_node *next;
} ds_ilist_node;

typedef struct ds_ilist {
    ds_ilist_node head;
    size_t len;
} ds_ilist;

/* Recovers the enclosing object from an embedded node. */
#define DS_ILIST_ENTRY(node, type, member) ((type *)((char *)(node) - offsetof(type, member)))

void ds_ilist_init(ds_ilist *ilist);

void ds_ilist_node_init(ds_ilist_node *node);

size_t ds_ilist_len(const ds_ilist *ilist);

void ds_ilist_push_front(ds_ilist *ilist, ds_ilist_node *node);

void ds_ilist_push_back(ds_ilist *ilist, ds_ilist_node *node);

void ds_ilist_insert_before(ds_ilist *ilist, ds_ilist_node *pos, ds_ilist_node *node);

void ds_ilist_remove(ds_ilist *ilist, ds_ilist_node *node);

#endif /* DS_C_ILIST_H */
