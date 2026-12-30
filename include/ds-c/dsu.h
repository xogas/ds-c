#ifndef DS_C_DSU_H
#define DS_C_DSU_H

#include <stddef.h>

#include "status.h"

/*
 * Invariants:
 *   nodes is nullptr when cap == 0; otherwise it points to cap node slots.
 *   len <= cap; live element ids are 0..len-1.
 *   For every live element i, parent is a live element id and following
 *   parent links reaches a root r with parent == r.
 *   size is meaningful only at roots and equals the number of elements in
 *   that set; root sizes sum to len.
 */
struct ds_dsu_node {
    size_t parent;
    size_t size;
};

struct ds_dsu {
    struct ds_dsu_node *nodes;
    size_t len;
    size_t cap;
};

void ds_dsu_init(struct ds_dsu *dsu);

void ds_dsu_free(struct ds_dsu *dsu);

enum ds_status ds_dsu_make_set(struct ds_dsu *dsu, size_t *id);

size_t ds_dsu_find(struct ds_dsu *dsu, size_t elem);

bool ds_dsu_unite(struct ds_dsu *dsu, size_t a, size_t b);

bool ds_dsu_same(struct ds_dsu *dsu, size_t a, size_t b);

#endif /* DS_C_DSU_H */
