#include "adt/deque.h"

#include <assert.h>

void ds_deque_init(ds_deque *d, size_t elem_size) {
    assert(d != nullptr);
    ds_ring_buffer_init(&d->base, elem_size);
}

void ds_deque_free(ds_deque *d) {
    assert(d != nullptr);
    ds_ring_buffer_free(&d->base);
}

size_t ds_deque_len(const ds_deque *d) {
    assert(d != nullptr);
    return ds_ring_buffer_len(&d->base);
}

ds_status ds_deque_push_front(ds_deque *d, const void *value) {
    assert(d != nullptr);
    assert(value != nullptr);
    return ds_ring_buffer_push_front(&d->base, value);
}

ds_status ds_deque_push_back(ds_deque *d, const void *value) {
    assert(d != nullptr);
    assert(value != nullptr);
    return ds_ring_buffer_push(&d->base, value);
}

bool ds_deque_pop_front(ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&d->base) == 0) {
        return false;
    }
    ds_ring_buffer_pop(&d->base, out);
    return true;
}

bool ds_deque_pop_back(ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&d->base) == 0) {
        return false;
    }
    ds_ring_buffer_pop_back(&d->base, out);
    return true;
}

bool ds_deque_peek_front(const ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&d->base) == 0) {
        return false;
    }
    ds_ring_buffer_peek(&d->base, out);
    return true;
}

bool ds_deque_peek_back(const ds_deque *d, void *out) {
    assert(d != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&d->base) == 0) {
        return false;
    }
    ds_ring_buffer_peek_back(&d->base, out);
    return true;
}

void ds_deque_clear(ds_deque *d) {
    assert(d != nullptr);
    ds_ring_buffer_clear(&d->base);
}
