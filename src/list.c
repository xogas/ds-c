#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/list.h"
#include "ds-c/status.h"

struct ds_list_node {
    struct ds_list_node *prev;
    struct ds_list_node *next;
    /* Forces the following payload to a max_align_t boundary. */
    max_align_t alignment;
};

static_assert(
    sizeof(ds_list_node) % alignof(max_align_t) == 0,
    "list node payload must be max_align_t aligned"
);

static unsigned char *list_node_value(ds_list_node *node) {
    return (unsigned char *)node + sizeof(*node);
}

static const unsigned char *list_node_cvalue(const ds_list_node *node) {
    return (const unsigned char *)node + sizeof(*node);
}

static ds_status list_new_node(ds_list *list, const void *value, ds_list_node **out) {
    size_t bytes = 0;
    if (!ds_checked_size_add(sizeof(ds_list_node), list->elem_size, &bytes)) {
        return DS_ERR_OVERFLOW;
    }
    ds_list_node *node = list->alloc.alloc(list->alloc.ctx, bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->prev = nullptr;
    node->next = nullptr;
    memcpy(list_node_value(node), value, list->elem_size);
    *out = node;
    return DS_OK;
}

static void list_free_node(ds_list *list, ds_list_node *node) {
    size_t bytes = sizeof(ds_list_node) + list->elem_size;
    list->alloc.free(list->alloc.ctx, node, bytes);
}

static void list_link_before(ds_list *list, ds_list_node *pos, ds_list_node *node) {
    node->next = pos;
    if (pos != nullptr) {
        node->prev = pos->prev;
        if (pos->prev != nullptr) {
            pos->prev->next = node;
        } else {
            list->head = node;
        }
        pos->prev = node;
    } else {
        node->prev = list->tail;
        if (list->tail != nullptr) {
            list->tail->next = node;
        } else {
            list->head = node;
        }
        list->tail = node;
    }
}

static ds_list_iter list_unlink(ds_list *list, ds_list_node *node) {
    ds_list_iter next = node->next;
    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        list->head = node->next;
    }
    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        list->tail = node->prev;
    }
    list->len--;
    return next;
}

static ds_status list_insert_node(
    ds_list *list, ds_list_node *pos, const void *value, ds_list_node **out
) {
    size_t new_len = 0;
    if (!ds_checked_size_add(list->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    ds_list_node *node = nullptr;
    ds_status st = list_new_node(list, value, &node);
    if (st != DS_OK) {
        return st;
    }
    list_link_before(list, pos, node);
    list->len = new_len;
    if (out != nullptr) {
        *out = node;
    }
    return DS_OK;
}

void ds_list_init(ds_list *list, size_t elem_size, const ds_allocator *alloc) {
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

void ds_list_free(ds_list *list) {
    assert(list != nullptr);
    ds_list_clear(list);
    *list = (ds_list){0};
}

void ds_list_clear(ds_list *list) {
    assert(list != nullptr);
    ds_list_iter iter = list->head;
    while (iter != nullptr) {
        ds_list_iter next = iter->next;
        list_free_node(list, iter);
        iter = next;
    }
    list->head = nullptr;
    list->tail = nullptr;
    list->len = 0;
}

size_t ds_list_len(const ds_list *list) {
    assert(list != nullptr);
    return list->len;
}

bool ds_list_is_empty(const ds_list *list) {
    assert(list != nullptr);
    return list->len == 0;
}

ds_list_iter ds_list_head(const ds_list *list) {
    assert(list != nullptr);
    return list->head;
}

ds_list_iter ds_list_tail(const ds_list *list) {
    assert(list != nullptr);
    return list->tail;
}

ds_list_iter ds_list_end(const ds_list *list) {
    assert(list != nullptr);
    (void)list;
    return nullptr;
}

ds_list_iter ds_list_next(const ds_list *list, ds_list_iter iter) {
    assert(list != nullptr);
    (void)list;
    if (iter == nullptr) {
        return nullptr;
    }
    return iter->next;
}

ds_list_iter ds_list_prev(const ds_list *list, ds_list_iter iter) {
    assert(list != nullptr);
    if (iter == nullptr) {
        return list->tail;
    }
    return iter->prev;
}

ds_status ds_list_push_front(ds_list *list, const void *value) {
    assert(list != nullptr);
    assert(value != nullptr);
    return list_insert_node(list, list->head, value, nullptr);
}

ds_status ds_list_push_back(ds_list *list, const void *value) {
    assert(list != nullptr);
    assert(value != nullptr);
    return list_insert_node(list, nullptr, value, nullptr);
}

void *ds_list_pop_front(ds_list *list, void *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    assert(list->head != nullptr);
    ds_list_node *node = list->head;
    memcpy(out, list_node_cvalue(node), list->elem_size);
    (void)list_unlink(list, node);
    list_free_node(list, node);
    return out;
}

void *ds_list_pop_back(ds_list *list, void *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    assert(list->tail != nullptr);
    ds_list_node *node = list->tail;
    memcpy(out, list_node_cvalue(node), list->elem_size);
    (void)list_unlink(list, node);
    list_free_node(list, node);
    return out;
}

ds_status ds_list_insert_before(
    ds_list *list, ds_list_iter pos, const void *value, ds_list_iter *out
) {
    assert(list != nullptr);
    assert(value != nullptr);
    return list_insert_node(list, pos, value, out);
}

ds_status ds_list_insert_after(
    ds_list *list, ds_list_iter pos, const void *value, ds_list_iter *out
) {
    assert(list != nullptr);
    assert(value != nullptr);
    assert(pos != nullptr);
    return list_insert_node(list, pos->next, value, out);
}

ds_list_iter ds_list_erase(ds_list *list, ds_list_iter pos) {
    assert(list != nullptr);
    assert(pos != nullptr);
    ds_list_iter next = list_unlink(list, pos);
    list_free_node(list, pos);
    return next;
}

void *ds_list_get(const ds_list *list, ds_list_iter pos, void *out) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(out != nullptr);
    memcpy(out, list_node_cvalue(pos), list->elem_size);
    return out;
}

void ds_list_set(ds_list *list, ds_list_iter pos, const void *value) {
    assert(list != nullptr);
    assert(pos != nullptr);
    assert(value != nullptr);
    memcpy(list_node_value(pos), value, list->elem_size);
}
