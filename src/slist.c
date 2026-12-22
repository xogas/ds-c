#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/slist.h"
#include "ds-c/status.h"

struct ds_slist_node {
    struct ds_slist_node *next;
    /* Forces the following payload to a max_align_t boundary. */
    max_align_t alignment;
};

static_assert(
    sizeof(ds_slist_node) % alignof(max_align_t) == 0,
    "slist node payload must be max_align_t aligned"
);

static unsigned char *slist_node_value(ds_slist_node *node) {
    return (unsigned char *)node + sizeof(*node);
}

static const unsigned char *slist_node_cvalue(const ds_slist_node *node) {
    return (const unsigned char *)node + sizeof(*node);
}

static ds_status slist_new_node(ds_slist *list, const void *value, ds_slist_node **out) {
    size_t bytes = 0;
    if (ckd_add(&bytes, sizeof(ds_slist_node), list->elem_size)) {
        return DS_ERR_OVERFLOW;
    }
    ds_slist_node *node = list->alloc.alloc(list->alloc.ctx, bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->next = nullptr;
    memcpy(slist_node_value(node), value, list->elem_size);
    *out = node;
    return DS_OK;
}

static void slist_free_node(ds_slist *list, ds_slist_node *node) {
    size_t bytes = sizeof(ds_slist_node) + list->elem_size;
    list->alloc.free(list->alloc.ctx, node, bytes);
}

void ds_slist_init(ds_slist *list, size_t elem_size, const ds_allocator *alloc) {
    assert(list != nullptr);
    assert(elem_size > 0);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    list->head = nullptr;
    list->tail = nullptr;
    list->len = 0;
    list->elem_size = elem_size;
    list->alloc = *alloc;
}

void ds_slist_free(ds_slist *list) {
    assert(list != nullptr);
    ds_slist_clear(list);
    *list = (ds_slist){0};
}

void ds_slist_clear(ds_slist *list) {
    assert(list != nullptr);
    ds_slist_iter iter = list->head;
    while (iter != nullptr) {
        ds_slist_iter next = iter->next;
        slist_free_node(list, iter);
        iter = next;
    }
    list->head = nullptr;
    list->tail = nullptr;
    list->len = 0;
}

size_t ds_slist_len(const ds_slist *list) {
    assert(list != nullptr);
    return list->len;
}

bool ds_slist_is_empty(const ds_slist *list) {
    assert(list != nullptr);
    return list->len == 0;
}

ds_slist_iter ds_slist_head(const ds_slist *list) {
    assert(list != nullptr);
    return list->head;
}

ds_slist_iter ds_slist_tail(const ds_slist *list) {
    assert(list != nullptr);
    return list->tail;
}

ds_slist_iter ds_slist_end(const ds_slist *list) {
    assert(list != nullptr);
    (void)list;
    return nullptr;
}

ds_slist_iter ds_slist_next(const ds_slist *list, ds_slist_iter iter) {
    assert(list != nullptr);
    (void)list;
    if (iter == nullptr) {
        return nullptr;
    }
    return iter->next;
}

ds_status ds_slist_push_front(ds_slist *list, const void *value) {
    assert(list != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, list->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    ds_slist_node *node = nullptr;
    ds_status st = slist_new_node(list, value, &node);
    if (st != DS_OK) {
        return st;
    }
    node->next = list->head;
    list->head = node;
    if (list->tail == nullptr) {
        list->tail = node;
    }
    list->len = new_len;
    return DS_OK;
}

ds_status ds_slist_push_back(ds_slist *list, const void *value) {
    assert(list != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, list->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    ds_slist_node *node = nullptr;
    ds_status st = slist_new_node(list, value, &node);
    if (st != DS_OK) {
        return st;
    }
    if (list->tail == nullptr) {
        list->head = node;
    } else {
        list->tail->next = node;
    }
    list->tail = node;
    list->len = new_len;
    return DS_OK;
}

void *ds_slist_pop_front(ds_slist *list, void *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    assert(list->head != nullptr);

    ds_slist_node *node = list->head;
    memcpy(out, slist_node_cvalue(node), list->elem_size);
    list->head = node->next;
    if (list->head == nullptr) {
        list->tail = nullptr;
    }
    list->len--;
    slist_free_node(list, node);
    return out;
}

ds_status ds_slist_insert_after(
    ds_slist *list, ds_slist_iter pos, const void *value, ds_slist_iter *out
) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, list->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    ds_slist_node *node = nullptr;
    ds_status st = slist_new_node(list, value, &node);
    if (st != DS_OK) {
        return st;
    }
    node->next = pos->next;
    pos->next = node;
    if (list->tail == pos) {
        list->tail = node;
    }
    list->len = new_len;
    if (out != nullptr) {
        *out = node;
    }
    return DS_OK;
}

ds_slist_iter ds_slist_erase_after(ds_slist *list, ds_slist_iter pos) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(pos->next != nullptr);

    ds_slist_node *node = pos->next;
    ds_slist_iter next = node->next;
    pos->next = next;
    if (list->tail == node) {
        list->tail = pos;
    }
    list->len--;
    slist_free_node(list, node);
    return next;
}

void *ds_slist_get(const ds_slist *list, ds_slist_iter pos, void *out) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(out != nullptr);
    memcpy(out, slist_node_cvalue(pos), list->elem_size);
    return out;
}

void ds_slist_set(ds_slist *list, ds_slist_iter pos, const void *value) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(value != nullptr);
    memcpy(slist_node_value(pos), value, list->elem_size);
}
