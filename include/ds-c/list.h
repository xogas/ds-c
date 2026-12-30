#ifndef DS_C_LIST_H
#define DS_C_LIST_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   sentinel is not an element and is not counted in len; its value is unused.
 *   sentinel.next is the first element, or &sentinel when the list is empty.
 *   sentinel.prev is the last element, or &sentinel when the list is empty.
 *   Element nodes form a circular chain with &sentinel: adjacent prev/next
 *   links agree, and following next from sentinel.next returns to &sentinel
 *   after len nodes.
 */
struct ds_list_node {
    int32_t value;
    struct ds_list_node *prev;
    struct ds_list_node *next;
};

struct ds_list {
    struct ds_list_node sentinel;
    size_t len;
};

void ds_list_init(struct ds_list *list);

void ds_list_free(struct ds_list *list);

void ds_list_clear(struct ds_list *list);

enum ds_status ds_list_push_front(struct ds_list *list, int32_t value);

enum ds_status ds_list_push_back(struct ds_list *list, int32_t value);

enum ds_status ds_list_insert(struct ds_list *list, size_t index, int32_t value);

bool ds_list_pop_front(struct ds_list *list, int32_t *out);

bool ds_list_pop_back(struct ds_list *list, int32_t *out);

bool ds_list_peek_front(const struct ds_list *list, int32_t *out);

bool ds_list_peek_back(const struct ds_list *list, int32_t *out);

int32_t ds_list_remove(struct ds_list *list, size_t index);

#endif /* DS_C_LIST_H */
