#include "ds/ring_buffer.h"

#include <assert.h>
#include <stdckdint.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"
#include "status.h"

void ds_ring_buffer_init(ds_ring_buffer *rb, size_t elem_size) {
    assert(rb != nullptr);
    assert(elem_size > 0);

    rb->data = nullptr;
    rb->head = 0;
    rb->len = 0;
    rb->cap = 0;
    rb->elem_size = elem_size;
}

void ds_ring_buffer_free(ds_ring_buffer *rb) {
    assert(rb != nullptr);
    free(rb->data);
    memset(rb, 0, sizeof(*rb));
}

size_t ds_ring_buffer_len(const ds_ring_buffer *rb) {
    assert(rb != nullptr);
    return rb->len;
}

size_t ds_ring_buffer_cap(const ds_ring_buffer *rb) {
    assert(rb != nullptr);
    return rb->cap;
}

ds_status ds_ring_buffer_reserve(ds_ring_buffer *rb, size_t min_cap) {
    assert(rb != nullptr);
    if (min_cap <= rb->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_internal_capacity_limit(rb->elem_size);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = ds_internal_grow_capacity(rb->cap, 8, min_cap, max_cap);
    size_t new_bytes = 0;
    if (ckd_mul(&new_bytes, new_cap, rb->elem_size)) {
        return DS_ERR_OVERFLOW;
    }

    void *new_data = malloc(new_bytes);
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }

    if (rb->len > 0) {
        const char *old_data = rb->data;
        size_t es = rb->elem_size;
        size_t first = rb->cap - rb->head;
        if (first > rb->len) {
            first = rb->len;
        }
        memcpy(new_data, old_data + rb->head * es, first * es);
        if (rb->len > first) {
            memcpy((char *)new_data + first * es, old_data, (rb->len - first) * es);
        }
    }

    free(rb->data);
    rb->data = new_data;
    rb->head = 0;
    rb->cap = new_cap;
    return DS_OK;
}

void ds_ring_buffer_clear(ds_ring_buffer *rb) {
    assert(rb != nullptr);
    rb->head = 0;
    rb->len = 0;
}

static size_t ring_buffer_back_index(const ds_ring_buffer *rb) {
    size_t index = rb->head + rb->len - 1;
    if (index >= rb->cap) {
        index -= rb->cap;
    }
    return index;
}

ds_status ds_ring_buffer_push(ds_ring_buffer *rb, const void *value) {
    assert(rb != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, rb->len, 1)) {
        return DS_ERR_OVERFLOW;
    }

    ds_status st = ds_ring_buffer_reserve(rb, new_len);
    if (st != DS_OK) {
        return st;
    }

    size_t tail = rb->head + rb->len;
    if (tail >= rb->cap) {
        tail -= rb->cap;
    }
    memcpy((char *)rb->data + tail * rb->elem_size, value, rb->elem_size);
    rb->len = new_len;
    return DS_OK;
}

ds_status ds_ring_buffer_push_front(ds_ring_buffer *rb, const void *value) {
    assert(rb != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (ckd_add(&new_len, rb->len, 1)) {
        return DS_ERR_OVERFLOW;
    }

    ds_status st = ds_ring_buffer_reserve(rb, new_len);
    if (st != DS_OK) {
        return st;
    }

    size_t front = rb->head == 0 ? rb->cap - 1 : rb->head - 1;
    memcpy((char *)rb->data + front * rb->elem_size, value, rb->elem_size);
    rb->head = front;
    rb->len = new_len;
    return DS_OK;
}

void *ds_ring_buffer_pop(ds_ring_buffer *rb, void *out) {
    assert(rb != nullptr);
    assert(out != nullptr);
    assert(rb->len > 0);

    memcpy(out, (char *)rb->data + rb->head * rb->elem_size, rb->elem_size);
    rb->len--;
    if (rb->len == 0) {
        rb->head = 0;
    } else {
        rb->head++;
        if (rb->head == rb->cap) {
            rb->head = 0;
        }
    }
    return out;
}

void *ds_ring_buffer_peek(const ds_ring_buffer *rb, void *out) {
    assert(rb != nullptr);
    assert(out != nullptr);
    assert(rb->len > 0);

    memcpy(out, (const char *)rb->data + rb->head * rb->elem_size, rb->elem_size);
    return out;
}

void *ds_ring_buffer_pop_back(ds_ring_buffer *rb, void *out) {
    assert(rb != nullptr);
    assert(out != nullptr);
    assert(rb->len > 0);

    size_t back = ring_buffer_back_index(rb);
    memcpy(out, (char *)rb->data + back * rb->elem_size, rb->elem_size);
    rb->len--;
    if (rb->len == 0) {
        rb->head = 0;
    }
    return out;
}

void *ds_ring_buffer_peek_back(const ds_ring_buffer *rb, void *out) {
    assert(rb != nullptr);
    assert(out != nullptr);
    assert(rb->len > 0);

    size_t back = ring_buffer_back_index(rb);
    memcpy(out, (const char *)rb->data + back * rb->elem_size, rb->elem_size);
    return out;
}
