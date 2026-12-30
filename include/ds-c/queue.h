#ifndef DS_C_QUEUE_H
#define DS_C_QUEUE_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   len is the number of nodes.
 *   len == 0 iff head == nullptr and tail == nullptr.
 *   When len > 0, head is the front node, tail is the back node, and
 *   tail->next == nullptr.
 *   Following next from head visits exactly len nodes and ends at nullptr.
 */
struct ds_queue_node {
    int32_t value;
    struct ds_queue_node *next;
};

struct ds_queue {
    struct ds_queue_node *head;
    struct ds_queue_node *tail;
    size_t len;
};

void ds_queue_init(struct ds_queue *queue);

void ds_queue_free(struct ds_queue *queue);

void ds_queue_clear(struct ds_queue *queue);

enum ds_status ds_queue_push(struct ds_queue *queue, int32_t value);

bool ds_queue_pop(struct ds_queue *queue, int32_t *out);

bool ds_queue_peek(const struct ds_queue *queue, int32_t *out);

#endif /* DS_C_QUEUE_H */
