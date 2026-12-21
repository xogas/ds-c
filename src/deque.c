#include <assert.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/deque.h"
#include "ds-c/status.h"

enum {
    DEQUE_INITIAL_CAP = 8,
};

static size_t deque_physical_index(const ds_deque *d, size_t index) {
    size_t tail = d->cap - d->head;
    return index < tail ? d->head + index : index - tail;
}

static void *deque_slot(ds_deque *d, size_t index) {
    return (char *)d->data + deque_physical_index(d, index) * d->elem_size;
}

static const void *deque_cslot(const ds_deque *d, size_t index) {
    return (const char *)d->data + deque_physical_index(d, index) * d->elem_size;
}

static ds_status deque_reserve_storage(ds_deque *d, size_t min_cap) {
    if (min_cap <= d->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_capacity_limit(d->elem_size);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = d->cap == 0 ? DEQUE_INITIAL_CAP : d->cap;
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    while (new_cap < min_cap) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(new_cap, 2, &doubled) || doubled > max_cap) {
            new_cap = min_cap;
            break;
        }
        new_cap = doubled;
    }

    size_t old_bytes = 0;
    size_t new_bytes = 0;
    if (!ds_checked_size_mul(d->cap, d->elem_size, &old_bytes) ||
        !ds_checked_size_mul(new_cap, d->elem_size, &new_bytes)) {
        return DS_ERR_OVERFLOW;
    }

    void *new_data = d->alloc.alloc(d->alloc.ctx, new_bytes);
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }

    if (d->len > 0) {
        const char *old_data = (const char *)d->data;
        char *fresh_data = (char *)new_data;
        size_t first = d->cap - d->head;
        if (first > d->len) {
            first = d->len;
        }
        if (first > 0) {
            memcpy(fresh_data, old_data + d->head * d->elem_size, first * d->elem_size);
        }
        if (d->len > first) {
            memcpy(fresh_data + first * d->elem_size, old_data, (d->len - first) * d->elem_size);
        }
    }

    if (d->data != nullptr) {
        d->alloc.free(d->alloc.ctx, d->data, old_bytes);
    }
    d->data = new_data;
    d->cap = new_cap;
    d->head = 0;
    return DS_OK;
}

void ds_deque_init(ds_deque *d, size_t elem_size, const ds_allocator *alloc) {
    assert(d != nullptr);
    assert(elem_size > 0);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    d->data = nullptr;
    d->len = 0;
    d->cap = 0;
    d->head = 0;
    d->elem_size = elem_size;
    d->alloc = *alloc;
}

void ds_deque_free(ds_deque *d) {
    assert(d != nullptr);
    if (d->data != nullptr) {
        d->alloc.free(d->alloc.ctx, d->data, d->cap * d->elem_size);
    }
    *d = (ds_deque){0};
}

void ds_deque_clear(ds_deque *d) {
    assert(d != nullptr);
    d->len = 0;
    d->head = 0;
}

size_t ds_deque_len(const ds_deque *d) {
    assert(d != nullptr);
    return d->len;
}

size_t ds_deque_cap(const ds_deque *d) {
    assert(d != nullptr);
    return d->cap;
}

bool ds_deque_is_empty(const ds_deque *d) {
    assert(d != nullptr);
    return d->len == 0;
}

ds_status ds_deque_reserve(ds_deque *d, size_t min_cap) {
    assert(d != nullptr);
    return deque_reserve_storage(d, min_cap);
}

ds_status ds_deque_push_back(ds_deque *d, const void *value) {
    assert(d != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (!ds_checked_size_add(d->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = deque_reserve_storage(d, new_len);
    if (st != DS_OK) {
        return st;
    }

    memcpy(deque_slot(d, d->len), value, d->elem_size);
    d->len = new_len;
    return DS_OK;
}

ds_status ds_deque_push_front(ds_deque *d, const void *value) {
    assert(d != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (!ds_checked_size_add(d->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = deque_reserve_storage(d, new_len);
    if (st != DS_OK) {
        return st;
    }

    size_t new_head = d->head == 0 ? d->cap - 1 : d->head - 1;
    memcpy((char *)d->data + new_head * d->elem_size, value, d->elem_size);
    d->head = new_head;
    d->len = new_len;
    return DS_OK;
}

void *ds_deque_pop_back(ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    assert(d->len > 0);

    memcpy(out, deque_slot(d, d->len - 1), d->elem_size);
    d->len--;
    if (d->len == 0) {
        d->head = 0;
    }
    return out;
}

void *ds_deque_pop_front(ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    assert(d->len > 0);

    memcpy(out, deque_slot(d, 0), d->elem_size);
    d->len--;
    if (d->len == 0) {
        d->head = 0;
    } else {
        d->head++;
        if (d->head == d->cap) {
            d->head = 0;
        }
    }
    return out;
}

void *ds_deque_get(const ds_deque *d, size_t index, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    assert(index < d->len);

    memcpy(out, deque_cslot(d, index), d->elem_size);
    return out;
}

void ds_deque_set(ds_deque *d, size_t index, const void *value) {
    assert(d != nullptr);
    assert(value != nullptr);
    assert(index < d->len);

    memcpy(deque_slot(d, index), value, d->elem_size);
}

void *ds_deque_at(ds_deque *d, size_t index) {
    assert(d != nullptr);
    assert(index < d->len);
    return deque_slot(d, index);
}

const void *ds_deque_cat(const ds_deque *d, size_t index) {
    assert(d != nullptr);
    assert(index < d->len);
    return deque_cslot(d, index);
}
