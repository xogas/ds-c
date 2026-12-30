#include "ds-c/list.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static struct ds_list_node *list_node_new(int32_t value) {
    struct ds_list_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->value = value;
    node->prev = nullptr;
    node->next = nullptr;
    return node;
}

static enum ds_status list_insert_before(struct ds_list *list, struct ds_list_node *pos, int32_t value) {
    size_t new_len = 0;
    if (ckd_add(&new_len, list->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_list_node *node = list_node_new(value);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }

    node->prev = pos->prev;
    node->next = pos;
    pos->prev->next = node;
    pos->prev = node;
    list->len = new_len;
    return DS_OK;
}

static struct ds_list_node *list_node_at(const struct ds_list *list, size_t index) {
    assert(list != nullptr);
    assert(index < list->len);
    struct ds_list_node *node = list->sentinel.next;
    for (size_t i = 0; i < index; i++) {
        node = node->next;
    }
    return node;
}

static void list_unlink(struct ds_list *list, struct ds_list_node *node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = nullptr;
    node->next = nullptr;
    list->len--;
}

void ds_list_init(struct ds_list *list) {
    assert(list != nullptr);
    list->sentinel.value = 0;
    list->sentinel.prev = &list->sentinel;
    list->sentinel.next = &list->sentinel;
    list->len = 0;
}

void ds_list_clear(struct ds_list *list) {
    assert(list != nullptr);
    struct ds_list_node *node = list->sentinel.next;
    while (node != &list->sentinel) {
        struct ds_list_node *next = node->next;
        free(node);
        node = next;
    }
    list->sentinel.prev = &list->sentinel;
    list->sentinel.next = &list->sentinel;
    list->len = 0;
}

void ds_list_free(struct ds_list *list) {
    assert(list != nullptr);
    ds_list_clear(list);
}

enum ds_status ds_list_push_front(struct ds_list *list, int32_t value) {
    assert(list != nullptr);
    return list_insert_before(list, list->sentinel.next, value);
}

enum ds_status ds_list_push_back(struct ds_list *list, int32_t value) {
    assert(list != nullptr);
    return list_insert_before(list, &list->sentinel, value);
}

enum ds_status ds_list_insert(struct ds_list *list, size_t index, int32_t value) {
    assert(list != nullptr);
    assert(index <= list->len);
    struct ds_list_node *pos = index == list->len ? &list->sentinel : list_node_at(list, index);
    return list_insert_before(list, pos, value);
}

bool ds_list_pop_front(struct ds_list *list, int32_t *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (list->sentinel.next == &list->sentinel) {
        return false;
    }
    struct ds_list_node *node = list->sentinel.next;
    int32_t value = node->value;
    list_unlink(list, node);
    free(node);
    *out = value;
    return true;
}

bool ds_list_pop_back(struct ds_list *list, int32_t *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (list->sentinel.prev == &list->sentinel) {
        return false;
    }
    struct ds_list_node *node = list->sentinel.prev;
    int32_t value = node->value;
    list_unlink(list, node);
    free(node);
    *out = value;
    return true;
}

bool ds_list_peek_front(const struct ds_list *list, int32_t *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (list->sentinel.next == &list->sentinel) {
        return false;
    }
    *out = list->sentinel.next->value;
    return true;
}

bool ds_list_peek_back(const struct ds_list *list, int32_t *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    if (list->sentinel.prev == &list->sentinel) {
        return false;
    }
    *out = list->sentinel.prev->value;
    return true;
}

int32_t ds_list_remove(struct ds_list *list, size_t index) {
    struct ds_list_node *node = list_node_at(list, index);
    int32_t value = node->value;
    list_unlink(list, node);
    free(node);
    return value;
}
