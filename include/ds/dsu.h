#ifndef DS_C_DSU_H
#define DS_C_DSU_H

#include <stddef.h>

#include "ds/vector.h"
#include "status.h"

/*
 * Disjoint-set union with path compression and union by size. Elements are
 * size_t ids assigned by make_set. Caller owns *dsu; dsu owns its backing
 * storage. There is no element payload.
 *
 * init creates an empty universe. make_set appends a singleton set, stores its
 * new id in *id, and grows storage as needed. make_set returns DS_ERR_OVERFLOW
 * when the element count would overflow and DS_ERR_NOMEM when allocation
 * fails; failures leave dsu and id unchanged.
 *
 * find returns the representative of elem and compresses the path. unite
 * merges the sets containing a and b and returns true when they were
 * different; otherwise it returns false. same reports whether a and b have the
 * same representative. find, unite, and same require elem, a, and b < len.
 * len returns the number of elements. free is idempotent and zeroes dsu.
 *
 * Complexity: init, len, and free are O(1); make_set is amortized O(1); find
 * and same are amortized O(alpha(len)); unite is amortized O(alpha(len)).
 * Calls are not thread-safe.
 */
typedef struct ds_dsu {
    ds_vector base;
} ds_dsu;

/* elem_size is fixed internally; caller does not supply an element type. */
void ds_dsu_init(ds_dsu *dsu);

/* Idempotent; zeroes dsu. */
void ds_dsu_free(ds_dsu *dsu);

size_t ds_dsu_len(const ds_dsu *dsu);

/* Adds a singleton set and stores its new id in *id; id must be non-null. */
ds_status ds_dsu_make_set(ds_dsu *dsu, size_t *id);

/* Returns the representative of elem and compresses its path. */
size_t ds_dsu_find(ds_dsu *dsu, size_t elem);

/* Merges the sets containing a and b; returns true when they were different. */
bool ds_dsu_unite(ds_dsu *dsu, size_t a, size_t b);

/* Reports whether a and b belong to the same set. */
bool ds_dsu_same(ds_dsu *dsu, size_t a, size_t b);

#endif /* DS_C_DSU_H */
