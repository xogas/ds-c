#include "ds-c/dsu.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t dsu_initial_capacity = 8;

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t dsu_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(struct ds_dsu_node);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(struct ds_dsu_node);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static enum ds_status dsu_grow(struct ds_dsu *dsu) {
    size_t max_cap = dsu_capacity_limit();
    size_t new_cap = 0;
    if (dsu->cap == 0) {
        new_cap = dsu_initial_capacity;
    } else if (dsu->cap > max_cap / 2) {
        new_cap = max_cap;
    } else {
        new_cap = dsu->cap * 2;
    }
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    if (new_cap <= dsu->cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, new_cap, sizeof(*dsu->nodes))) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_dsu_node *new_nodes = nullptr;
    if (dsu->nodes == nullptr) {
        new_nodes = malloc(bytes);
    } else {
        new_nodes = realloc(dsu->nodes, bytes);
    }
    if (new_nodes == nullptr) {
        return DS_ERR_NOMEM;
    }
    dsu->nodes = new_nodes;
    dsu->cap = new_cap;
    return DS_OK;
}

void ds_dsu_init(struct ds_dsu *dsu) {
    assert(dsu != nullptr);
    dsu->nodes = nullptr;
    dsu->len = 0;
    dsu->cap = 0;
}

void ds_dsu_free(struct ds_dsu *dsu) {
    assert(dsu != nullptr);
    free(dsu->nodes);
    *dsu = (struct ds_dsu){ .nodes = nullptr, .len = 0, .cap = 0 };
}

enum ds_status ds_dsu_make_set(struct ds_dsu *dsu, size_t *id) {
    assert(dsu != nullptr);
    assert(id != nullptr);
    if (dsu->len == dsu->cap) {
        enum ds_status st = dsu_grow(dsu);
        if (st != DS_OK) {
            return st;
        }
    }

    size_t new_id = dsu->len;
    dsu->nodes[new_id].parent = new_id;
    dsu->nodes[new_id].size = 1;
    dsu->len++;
    *id = new_id;
    return DS_OK;
}

size_t ds_dsu_find(struct ds_dsu *dsu, size_t elem) {
    assert(dsu != nullptr);
    assert(elem < dsu->len);

    size_t root = elem;
    while (dsu->nodes[root].parent != root) {
        root = dsu->nodes[root].parent;
    }
    while (dsu->nodes[elem].parent != elem) {
        size_t next = dsu->nodes[elem].parent;
        dsu->nodes[elem].parent = root;
        elem = next;
    }
    return root;
}

bool ds_dsu_unite(struct ds_dsu *dsu, size_t a, size_t b) {
    assert(dsu != nullptr);
    size_t root_a = ds_dsu_find(dsu, a);
    size_t root_b = ds_dsu_find(dsu, b);
    if (root_a == root_b) {
        return false;
    }
    if (dsu->nodes[root_a].size < dsu->nodes[root_b].size) {
        size_t tmp = root_a;
        root_a = root_b;
        root_b = tmp;
    }
    dsu->nodes[root_b].parent = root_a;
    dsu->nodes[root_a].size += dsu->nodes[root_b].size;
    return true;
}

bool ds_dsu_same(struct ds_dsu *dsu, size_t a, size_t b) {
    assert(dsu != nullptr);
    return ds_dsu_find(dsu, a) == ds_dsu_find(dsu, b);
}
