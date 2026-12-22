#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/union_find.h"
#include "internal.h"

struct ds_union_find_node {
    size_t parent;
    size_t size;
};

enum {
    UNION_FIND_INITIAL_CAP = 8,
};

static_assert(
    alignof(ds_union_find_node) <= alignof(max_align_t),
    "union-find node alignment exceeds max_align_t"
);

static ds_status union_find_reserve_storage(ds_union_find *uf, size_t min_cap) {
    if (min_cap <= uf->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_internal_capacity_limit(sizeof(ds_union_find_node));
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap =
        ds_internal_grow_capacity(uf->cap, UNION_FIND_INITIAL_CAP, min_cap, max_cap);

    size_t old_bytes = 0;
    size_t new_bytes = 0;
    if (ckd_mul(&old_bytes, uf->cap, sizeof(ds_union_find_node)) ||
        ckd_mul(&new_bytes, new_cap, sizeof(ds_union_find_node))) {
        return DS_ERR_OVERFLOW;
    }

    ds_union_find_node *new_nodes = nullptr;
    bool fallback_alloc = false;
    if (uf->nodes == nullptr) {
        new_nodes = uf->alloc.alloc(uf->alloc.ctx, new_bytes);
        if (new_nodes == nullptr) {
            return DS_ERR_NOMEM;
        }
    } else if (uf->alloc.realloc != nullptr) {
        new_nodes = uf->alloc.realloc(uf->alloc.ctx, uf->nodes, old_bytes, new_bytes);
        if (new_nodes == nullptr) {
            return DS_ERR_NOMEM;
        }
    } else {
        new_nodes = uf->alloc.alloc(uf->alloc.ctx, new_bytes);
        if (new_nodes == nullptr) {
            return DS_ERR_NOMEM;
        }
        memcpy(new_nodes, uf->nodes, uf->len * sizeof(ds_union_find_node));
        fallback_alloc = true;
    }

    if (fallback_alloc) {
        uf->alloc.free(uf->alloc.ctx, uf->nodes, old_bytes);
    }
    uf->nodes = new_nodes;
    uf->cap = new_cap;
    return DS_OK;
}

static size_t union_find_root(ds_union_find *uf, size_t index) {
    size_t root = index;
    while (uf->nodes[root].parent != root) {
        root = uf->nodes[root].parent;
    }
    while (uf->nodes[index].parent != index) {
        size_t parent = uf->nodes[index].parent;
        uf->nodes[index].parent = root;
        index = parent;
    }
    return root;
}

void ds_union_find_init(ds_union_find *uf, const ds_allocator *alloc) {
    assert(uf != nullptr);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    uf->nodes = nullptr;
    uf->len = 0;
    uf->cap = 0;
    uf->alloc = *alloc;
}

void ds_union_find_free(ds_union_find *uf) {
    assert(uf != nullptr);
    if (uf->nodes != nullptr) {
        uf->alloc.free(uf->alloc.ctx, uf->nodes, uf->cap * sizeof(ds_union_find_node));
    }
    *uf = (ds_union_find){0};
}

void ds_union_find_clear(ds_union_find *uf) {
    assert(uf != nullptr);
    uf->len = 0;
}

size_t ds_union_find_len(const ds_union_find *uf) {
    assert(uf != nullptr);
    return uf->len;
}

size_t ds_union_find_cap(const ds_union_find *uf) {
    assert(uf != nullptr);
    return uf->cap;
}

bool ds_union_find_is_empty(const ds_union_find *uf) {
    assert(uf != nullptr);
    return uf->len == 0;
}

ds_status ds_union_find_reserve(ds_union_find *uf, size_t min_cap) {
    assert(uf != nullptr);
    return union_find_reserve_storage(uf, min_cap);
}

ds_status ds_union_find_add(ds_union_find *uf, size_t *out) {
    assert(uf != nullptr);
    assert(out != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, uf->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = union_find_reserve_storage(uf, new_len);
    if (st != DS_OK) {
        return st;
    }

    size_t index = uf->len;
    uf->nodes[index].parent = index;
    uf->nodes[index].size = 1;
    uf->len = new_len;
    *out = index;
    return DS_OK;
}

size_t ds_union_find_find(ds_union_find *uf, size_t index) {
    assert(uf != nullptr);
    assert(index < uf->len);
    return union_find_root(uf, index);
}

bool ds_union_find_unite(ds_union_find *uf, size_t lhs, size_t rhs) {
    assert(uf != nullptr);
    assert(lhs < uf->len);
    assert(rhs < uf->len);

    size_t lhs_root = union_find_root(uf, lhs);
    size_t rhs_root = union_find_root(uf, rhs);
    if (lhs_root == rhs_root) {
        return false;
    }
    if (uf->nodes[lhs_root].size < uf->nodes[rhs_root].size) {
        size_t swap = lhs_root;
        lhs_root = rhs_root;
        rhs_root = swap;
    }
    uf->nodes[rhs_root].parent = lhs_root;
    uf->nodes[lhs_root].size += uf->nodes[rhs_root].size;
    return true;
}
