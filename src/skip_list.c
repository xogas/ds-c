#include "ds-c/skip_list.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr uint32_t skip_list_initial_seed = UINT32_C(0x9E3779B9);

/* xorshift32 with a fixed seed keeps generated levels reproducible. */
static uint32_t skip_list_next_random(struct ds_skip_list *list) {
    uint32_t x = list->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    list->rng = x;
    return x;
}

static int32_t skip_list_random_level(struct ds_skip_list *list) {
    int32_t level = 1;
    while (level < DS_SKIP_LIST_MAX_LEVEL && (skip_list_next_random(list) & UINT32_C(3)) == 0) {
        level++;
    }
    return level;
}

static void skip_list_reset(struct ds_skip_list *list) {
    list->head.key = 0;
    list->head.value = 0;
    list->head.level = DS_SKIP_LIST_MAX_LEVEL;
    for (int32_t i = 0; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
        list->head.next[i] = nullptr;
    }
    list->len = 0;
    list->level = 1;
    list->rng = skip_list_initial_seed;
}

void ds_skip_list_init(struct ds_skip_list *list) {
    assert(list != nullptr);
    skip_list_reset(list);
}

void ds_skip_list_clear(struct ds_skip_list *list) {
    assert(list != nullptr);
    struct ds_skip_list_node *node = list->head.next[0];
    while (node != nullptr) {
        struct ds_skip_list_node *next = node->next[0];
        free(node);
        node = next;
    }
    skip_list_reset(list);
}

void ds_skip_list_free(struct ds_skip_list *list) {
    assert(list != nullptr);
    ds_skip_list_clear(list);
}

enum ds_status ds_skip_list_set(struct ds_skip_list *list, int32_t key, int32_t value) {
    assert(list != nullptr);
    struct ds_skip_list_node *update[DS_SKIP_LIST_MAX_LEVEL];
    struct ds_skip_list_node *current = &list->head;
    for (int32_t i = list->level - 1; i >= 0; i--) {
        while (current->next[i] != nullptr && current->next[i]->key < key) {
            current = current->next[i];
        }
        update[i] = current;
    }

    struct ds_skip_list_node *existing = update[0]->next[0];
    if (existing != nullptr && existing->key == key) {
        existing->value = value;
        return DS_OK;
    }

    struct ds_skip_list_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->key = key;
    node->value = value;
    for (int32_t i = 0; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
        node->next[i] = nullptr;
    }
    int32_t node_level = skip_list_random_level(list);
    node->level = node_level;

    if (node_level > list->level) {
        for (int32_t i = list->level; i < node_level; i++) {
            update[i] = &list->head;
        }
        list->level = node_level;
    }
    for (int32_t i = 0; i < node_level; i++) {
        node->next[i] = update[i]->next[i];
        update[i]->next[i] = node;
    }
    list->len++;
    return DS_OK;
}

bool ds_skip_list_get(const struct ds_skip_list *list, int32_t key, int32_t *out) {
    assert(list != nullptr);
    assert(out != nullptr);
    const struct ds_skip_list_node *current = &list->head;
    for (int32_t i = list->level - 1; i >= 0; i--) {
        while (current->next[i] != nullptr && current->next[i]->key < key) {
            current = current->next[i];
        }
    }
    const struct ds_skip_list_node *node = current->next[0];
    if (node == nullptr || node->key != key) {
        return false;
    }
    *out = node->value;
    return true;
}

bool ds_skip_list_remove(struct ds_skip_list *list, int32_t key) {
    assert(list != nullptr);
    struct ds_skip_list_node *update[DS_SKIP_LIST_MAX_LEVEL];
    struct ds_skip_list_node *current = &list->head;
    for (int32_t i = list->level - 1; i >= 0; i--) {
        while (current->next[i] != nullptr && current->next[i]->key < key) {
            current = current->next[i];
        }
        update[i] = current;
    }

    struct ds_skip_list_node *node = update[0]->next[0];
    if (node == nullptr || node->key != key) {
        return false;
    }
    for (int32_t i = 0; i < node->level; i++) {
        assert(update[i]->next[i] == node);
        update[i]->next[i] = node->next[i];
    }
    free(node);
    list->len--;
    while (list->level > 1 && list->head.next[list->level - 1] == nullptr) {
        list->level--;
    }
    return true;
}
