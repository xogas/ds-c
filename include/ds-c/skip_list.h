#ifndef DS_C_SKIP_LIST_H
#define DS_C_SKIP_LIST_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

enum {
    DS_SKIP_LIST_MAX_LEVEL = 32,
};

/*
 * Invariants:
 *   head is a sentinel with level == DS_SKIP_LIST_MAX_LEVEL.
 *   level is in [1, DS_SKIP_LIST_MAX_LEVEL]; head.next[i] is nullptr for
 *   i >= level; head.next[i] is the first node in level i's chain, or nullptr.
 *   For each node, 1 <= node->level <= DS_SKIP_LIST_MAX_LEVEL and
 *   node->next[i] is nullptr for i >= node->level.
 *   Keys strictly increase along every level chain; level 0 contains every
 *   node exactly once. Keys are unique; len is the number of nodes.
 */
struct ds_skip_list_node {
    int32_t key;
    int32_t value;
    int32_t level;
    struct ds_skip_list_node *next[DS_SKIP_LIST_MAX_LEVEL];
};

struct ds_skip_list {
    struct ds_skip_list_node head;
    size_t len;
    int32_t level;
    uint32_t rng;
};

void ds_skip_list_init(struct ds_skip_list *list);

void ds_skip_list_free(struct ds_skip_list *list);

void ds_skip_list_clear(struct ds_skip_list *list);

enum ds_status ds_skip_list_set(struct ds_skip_list *list, int32_t key, int32_t value);

bool ds_skip_list_get(const struct ds_skip_list *list, int32_t key, int32_t *out);

bool ds_skip_list_remove(struct ds_skip_list *list, int32_t key);

#endif /* DS_C_SKIP_LIST_H */
