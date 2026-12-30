#include "ds-c/deque.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t deque_initial_capacity = 8;

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t deque_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static enum ds_status deque_grow(struct ds_deque *deque) {
    size_t max_cap = deque_capacity_limit();
    size_t new_cap = 0;
    if (deque->cap == 0) {
        new_cap = deque_initial_capacity;
    } else if (deque->cap > max_cap / 2) {
        new_cap = max_cap;
    } else {
        new_cap = deque->cap * 2;
    }
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    if (new_cap <= deque->cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, new_cap, sizeof(int32_t))) {
        return DS_ERR_OVERFLOW;
    }
    int32_t *new_data = malloc(bytes);
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < deque->len; i++) {
        new_data[i] = deque->data[(deque->head + i) % deque->cap];
    }
    free(deque->data);
    deque->data = new_data;
    deque->cap = new_cap;
    deque->head = 0;
    return DS_OK;
}

void ds_deque_init(struct ds_deque *deque) {
    assert(deque != nullptr);
    deque->data = nullptr;
    deque->cap = 0;
    deque->head = 0;
    deque->len = 0;
}

void ds_deque_free(struct ds_deque *deque) {
    assert(deque != nullptr);
    free(deque->data);
    *deque = (struct ds_deque){ .data = nullptr, .cap = 0, .head = 0, .len = 0 };
}

void ds_deque_clear(struct ds_deque *deque) {
    assert(deque != nullptr);
    deque->head = 0;
    deque->len = 0;
}

enum ds_status ds_deque_push_front(struct ds_deque *deque, int32_t value) {
    assert(deque != nullptr);
    if (deque->len == deque->cap) {
        enum ds_status st = deque_grow(deque);
        if (st != DS_OK) {
            return st;
        }
    }

    size_t index = deque->head == 0 ? deque->cap - 1 : deque->head - 1;
    deque->data[index] = value;
    deque->head = index;
    deque->len++;
    return DS_OK;
}

enum ds_status ds_deque_push_back(struct ds_deque *deque, int32_t value) {
    assert(deque != nullptr);
    if (deque->len == deque->cap) {
        enum ds_status st = deque_grow(deque);
        if (st != DS_OK) {
            return st;
        }
    }

    size_t index = (deque->head + deque->len) % deque->cap;
    deque->data[index] = value;
    deque->len++;
    return DS_OK;
}

bool ds_deque_pop_front(struct ds_deque *deque, int32_t *out) {
    assert(deque != nullptr);
    assert(out != nullptr);
    if (deque->len == 0) {
        return false;
    }

    *out = deque->data[deque->head];
    deque->len--;
    if (deque->len == 0) {
        deque->head = 0;
    } else {
        deque->head = (deque->head + 1) % deque->cap;
    }
    return true;
}

bool ds_deque_pop_back(struct ds_deque *deque, int32_t *out) {
    assert(deque != nullptr);
    assert(out != nullptr);
    if (deque->len == 0) {
        return false;
    }

    size_t index = (deque->head + deque->len - 1) % deque->cap;
    *out = deque->data[index];
    deque->len--;
    if (deque->len == 0) {
        deque->head = 0;
    }
    return true;
}

bool ds_deque_peek_front(const struct ds_deque *deque, int32_t *out) {
    assert(deque != nullptr);
    assert(out != nullptr);
    if (deque->len == 0) {
        return false;
    }
    *out = deque->data[deque->head];
    return true;
}

bool ds_deque_peek_back(const struct ds_deque *deque, int32_t *out) {
    assert(deque != nullptr);
    assert(out != nullptr);
    if (deque->len == 0) {
        return false;
    }
    size_t index = (deque->head + deque->len - 1) % deque->cap;
    *out = deque->data[index];
    return true;
}
