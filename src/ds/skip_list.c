#include "ds/skip_list.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

typedef struct ds_skip_list_node node;

struct ds_skip_list_node {
    size_t level;
    unsigned char data[];
};

static node **skip_list_forward(const ds_skip_list *list, node *item) {
    return (node **)((unsigned char *)item + list->forward_offset);
}

static unsigned char *skip_list_key(const ds_skip_list *list, node *item) {
    return (unsigned char *)item + list->key_offset;
}

static const unsigned char *skip_list_ckey(const ds_skip_list *list, const node *item) {
    return (const unsigned char *)item + list->key_offset;
}

static unsigned char *skip_list_value(const ds_skip_list *list, node *item) {
    return (unsigned char *)item + list->value_offset;
}

static const unsigned char *skip_list_cvalue(const ds_skip_list *list, const node *item) {
    return (const unsigned char *)item + list->value_offset;
}

static uint64_t skip_list_next_random(ds_skip_list *list) {
    uint64_t x = list->rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    list->rng_state = x;
    return x * UINT64_C(2685821657736338717);
}

static size_t skip_list_random_level(ds_skip_list *list) {
    size_t level = 1;
    while (level < DS_SKIP_LIST_MAX_LEVEL && (skip_list_next_random(list) & UINT64_C(3)) == 0) {
        level++;
    }
    return level;
}

static ds_status skip_list_new_node(ds_skip_list *list, size_t level, const void *key, const void *value, node **out) {
    size_t forward_bytes = 0;
    if (ckd_mul(&forward_bytes, level, sizeof(node *))) {
        return DS_ERR_OVERFLOW;
    }
    size_t node_bytes = 0;
    if (ckd_add(&node_bytes, list->forward_offset, forward_bytes)) {
        return DS_ERR_OVERFLOW;
    }

    node *new_node = malloc(node_bytes);
    if (new_node == nullptr) {
        return DS_ERR_NOMEM;
    }
    new_node->level = level;
    node **forward = skip_list_forward(list, new_node);
    for (size_t i = 0; i < level; i++) {
        forward[i] = nullptr;
    }
    memcpy(skip_list_key(list, new_node), key, list->key_size);
    if (list->value_size > 0) {
        memcpy(skip_list_value(list, new_node), value, list->value_size);
    }
    *out = new_node;
    return DS_OK;
}

static node *skip_list_find_ge(const ds_skip_list *list, const void *key, node **update) {
    node *position = nullptr;
    node *next = nullptr;
    for (size_t level = DS_SKIP_LIST_MAX_LEVEL; level > 0; level--) {
        size_t index = level - 1;
        next = position != nullptr ? skip_list_forward(list, position)[index] : list->head[index];
        while (next != nullptr && list->compare(skip_list_ckey(list, next), key, list->ctx) < 0) {
            position = next;
            next = skip_list_forward(list, position)[index];
        }
        if (update != nullptr) {
            update[index] = position;
        }
    }
    return next;
}

void ds_skip_list_init(
    ds_skip_list *list, size_t key_size, size_t value_size, ds_skip_list_compare_fn compare, void *ctx
) {
    assert(list != nullptr);
    assert(key_size > 0);
    assert(compare != nullptr);

    for (size_t i = 0; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
        list->head[i] = nullptr;
    }
    list->len = 0;
    list->key_size = key_size;
    list->value_size = value_size;
    list->compare = compare;
    list->ctx = ctx;
    list->rng_state = UINT64_C(0x9e3779b97f4a7c15);

    size_t cursor = offsetof(node, data);
    size_t key_offset = 0;
    size_t value_offset = 0;
    size_t forward_offset = 0;
    if (!ds_internal_layout_reserve(&cursor, alignof(max_align_t), key_size, &key_offset) ||
        !ds_internal_layout_reserve(&cursor, alignof(max_align_t), value_size, &value_offset) ||
        !ds_internal_layout_reserve(&cursor, alignof(node *), 0, &forward_offset)) {
        key_offset = 0;
        value_offset = 0;
        forward_offset = 0;
    }
    list->key_offset = key_offset;
    list->value_offset = value_offset;
    list->forward_offset = forward_offset;
}

void ds_skip_list_clear(ds_skip_list *list) {
    assert(list != nullptr);
    node *current = list->head[0];
    while (current != nullptr) {
        node *next = skip_list_forward(list, current)[0];
        free(current);
        current = next;
    }
    for (size_t i = 0; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
        list->head[i] = nullptr;
    }
    list->len = 0;
}

void ds_skip_list_free(ds_skip_list *list) {
    assert(list != nullptr);
    ds_skip_list_clear(list);
    *list = (ds_skip_list){ 0 };
}

size_t ds_skip_list_len(const ds_skip_list *list) {
    assert(list != nullptr);
    return list->len;
}

bool ds_skip_list_is_empty(const ds_skip_list *list) {
    assert(list != nullptr);
    return list->len == 0;
}

ds_status ds_skip_list_insert(ds_skip_list *list, const void *key, const void *value, bool *inserted) {
    assert(list != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || list->value_size == 0);
    if (list->forward_offset == 0) {
        return DS_ERR_OVERFLOW;
    }

    node *update[DS_SKIP_LIST_MAX_LEVEL];
    node *existing = skip_list_find_ge(list, key, update);
    if (existing != nullptr && list->compare(skip_list_ckey(list, existing), key, list->ctx) == 0) {
        if (list->value_size > 0) {
            memcpy(skip_list_value(list, existing), value, list->value_size);
        }
        if (inserted != nullptr) {
            *inserted = false;
        }
        return DS_OK;
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, list->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    uint64_t saved_rng_state = list->rng_state;
    size_t level = skip_list_random_level(list);
    node *new_node = nullptr;
    ds_status st = skip_list_new_node(list, level, key, value, &new_node);
    if (st != DS_OK) {
        list->rng_state = saved_rng_state;
        return st;
    }

    for (size_t i = 0; i < level; i++) {
        node *previous = update[i];
        node *next = previous != nullptr ? skip_list_forward(list, previous)[i] : list->head[i];
        skip_list_forward(list, new_node)[i] = next;
        if (previous != nullptr) {
            skip_list_forward(list, previous)[i] = new_node;
        } else {
            list->head[i] = new_node;
        }
    }
    list->len = new_len;
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_skip_list_find(const ds_skip_list *list, const void *key, void *out_value) {
    assert(list != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || list->value_size == 0);

    node *candidate = skip_list_find_ge(list, key, nullptr);
    if (candidate == nullptr || list->compare(skip_list_ckey(list, candidate), key, list->ctx) != 0) {
        return false;
    }
    if (list->value_size > 0) {
        memcpy(out_value, skip_list_cvalue(list, candidate), list->value_size);
    }
    return true;
}

bool ds_skip_list_erase(ds_skip_list *list, const void *key) {
    assert(list != nullptr);
    assert(key != nullptr);

    node *update[DS_SKIP_LIST_MAX_LEVEL];
    node *target = skip_list_find_ge(list, key, update);
    if (target == nullptr || list->compare(skip_list_ckey(list, target), key, list->ctx) != 0) {
        return false;
    }

    for (size_t i = 0; i < target->level; i++) {
        node *previous = update[i];
        node *next = skip_list_forward(list, target)[i];
        if (previous != nullptr) {
            skip_list_forward(list, previous)[i] = next;
        } else {
            list->head[i] = next;
        }
    }
    free(target);
    list->len--;
    return true;
}

bool ds_skip_list_for_each_range(
    const ds_skip_list *list, const void *lower, const void *upper, ds_skip_list_visit_fn visit, void *ctx
) {
    assert(list != nullptr);
    assert(visit != nullptr);

    node *current = lower != nullptr ? skip_list_find_ge(list, lower, nullptr) : list->head[0];
    while (current != nullptr) {
        const void *key = skip_list_ckey(list, current);
        if (upper != nullptr && list->compare(key, upper, list->ctx) >= 0) {
            return true;
        }
        const void *value = list->value_size > 0 ? skip_list_cvalue(list, current) : nullptr;
        if (!visit(key, value, ctx)) {
            return false;
        }
        current = skip_list_forward(list, current)[0];
    }
    return true;
}

bool ds_skip_list_for_each(const ds_skip_list *list, ds_skip_list_visit_fn visit, void *ctx) {
    return ds_skip_list_for_each_range(list, nullptr, nullptr, visit, ctx);
}
