#include "ds-c/list.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

struct list_node {
    struct ds_intrusive_list_node link;
};

void ds_list_init(struct ds_list *list, size_t elem_size) {
    assert(list != nullptr);
    assert(elem_size > 0);

    ds_intrusive_list_init(&list->base);
    list->elem_size = elem_size;
    list->payload_offset = 0;
    list->node_bytes = 0;
    size_t cursor = sizeof(struct list_node);
    size_t payload_offset = 0;
    if (ds_internal_layout_reserve(&cursor, alignof(max_align_t), elem_size, &payload_offset)) {
        list->payload_offset = payload_offset;
        list->node_bytes = cursor;
    }
}

void ds_list_free(struct ds_list *list) {
    assert(list != nullptr);
    ds_list_clear(list);
    *list = (struct ds_list){ 0 };
}

size_t ds_list_len(const struct ds_list *list) {
    assert(list != nullptr);
    return ds_intrusive_list_len(&list->base);
}

static enum ds_status list_push(struct ds_list *list, const void *value, bool front) {
    assert(list != nullptr);
    assert(value != nullptr);
    if (list->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    struct list_node *node = malloc(list->node_bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    ds_intrusive_list_node_init(&node->link);
    memcpy((unsigned char *)node + list->payload_offset, value, list->elem_size);
    if (front) {
        ds_intrusive_list_push_front(&list->base, &node->link);
    } else {
        ds_intrusive_list_push_back(&list->base, &node->link);
    }
    return DS_OK;
}

enum ds_status ds_list_push_front(struct ds_list *list, const void *value) {
    return list_push(list, value, true);
}

enum ds_status ds_list_push_back(struct ds_list *list, const void *value) {
    return list_push(list, value, false);
}

static bool list_pop(struct ds_list *list, void *out, bool front) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (ds_intrusive_list_len(&list->base) == 0) {
        return false;
    }

    struct ds_intrusive_list_node *link = front ? list->base.head.next : list->base.head.prev;
    struct list_node *node = DS_INTRUSIVE_LIST_ENTRY(link, struct list_node, link);
    memcpy(out, (const unsigned char *)node + list->payload_offset, list->elem_size);
    ds_intrusive_list_remove(&list->base, link);
    free(node);
    return true;
}

bool ds_list_pop_front(struct ds_list *list, void *out) {
    return list_pop(list, out, true);
}

bool ds_list_pop_back(struct ds_list *list, void *out) {
    return list_pop(list, out, false);
}

static bool list_peek(const struct ds_list *list, void *out, bool front) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (ds_intrusive_list_len(&list->base) == 0) {
        return false;
    }

    struct ds_intrusive_list_node *link = front ? list->base.head.next : list->base.head.prev;
    struct list_node *node = DS_INTRUSIVE_LIST_ENTRY(link, struct list_node, link);
    memcpy(out, (const unsigned char *)node + list->payload_offset, list->elem_size);
    return true;
}

bool ds_list_peek_front(const struct ds_list *list, void *out) {
    return list_peek(list, out, true);
}

bool ds_list_peek_back(const struct ds_list *list, void *out) {
    return list_peek(list, out, false);
}

void ds_list_clear(struct ds_list *list) {
    assert(list != nullptr);
    struct ds_intrusive_list_node *head = &list->base.head;
    if (head->next == nullptr) {
        return;
    }

    struct ds_intrusive_list_node *link = head->next;
    while (link != head) {
        struct ds_intrusive_list_node *next = link->next;
        ds_intrusive_list_remove(&list->base, link);
        free(DS_INTRUSIVE_LIST_ENTRY(link, struct list_node, link));
        link = next;
    }
}
