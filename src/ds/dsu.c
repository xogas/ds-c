#include "ds/dsu.h"

#include <assert.h>

typedef struct dsu_node {
    size_t parent;
    size_t size;
} dsu_node;

void ds_dsu_init(ds_dsu *dsu) {
    assert(dsu != nullptr);
    ds_vector_init(&dsu->base, sizeof(dsu_node));
}

void ds_dsu_free(ds_dsu *dsu) {
    assert(dsu != nullptr);
    ds_vector_free(&dsu->base);
}

size_t ds_dsu_len(const ds_dsu *dsu) {
    assert(dsu != nullptr);
    return ds_vector_len(&dsu->base);
}

ds_status ds_dsu_make_set(ds_dsu *dsu, size_t *id) {
    assert(dsu != nullptr);
    assert(id != nullptr);

    size_t new_id = ds_vector_len(&dsu->base);
    dsu_node node = { .parent = new_id, .size = 1 };
    ds_status st = ds_vector_push(&dsu->base, &node);
    if (st != DS_OK) {
        return st;
    }
    *id = new_id;
    return DS_OK;
}

size_t ds_dsu_find(ds_dsu *dsu, size_t elem) {
    assert(dsu != nullptr);
    assert(elem < ds_vector_len(&dsu->base));

    dsu_node *nodes = ds_vector_data(&dsu->base);
    size_t root = elem;
    while (nodes[root].parent != root) {
        root = nodes[root].parent;
    }
    while (nodes[elem].parent != elem) {
        size_t next = nodes[elem].parent;
        nodes[elem].parent = root;
        elem = next;
    }
    return root;
}

bool ds_dsu_unite(ds_dsu *dsu, size_t a, size_t b) {
    assert(dsu != nullptr);

    size_t root_a = ds_dsu_find(dsu, a);
    size_t root_b = ds_dsu_find(dsu, b);
    if (root_a == root_b) {
        return false;
    }

    dsu_node *nodes = ds_vector_data(&dsu->base);
    if (nodes[root_a].size < nodes[root_b].size) {
        size_t tmp = root_a;
        root_a = root_b;
        root_b = tmp;
    }
    nodes[root_b].parent = root_a;
    nodes[root_a].size += nodes[root_b].size;
    return true;
}

bool ds_dsu_same(ds_dsu *dsu, size_t a, size_t b) {
    assert(dsu != nullptr);
    return ds_dsu_find(dsu, a) == ds_dsu_find(dsu, b);
}
