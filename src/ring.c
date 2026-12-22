#include <assert.h>
#include <stdckdint.h>
#include <string.h>

#include "ds-c/ring.h"
#include "internal.h"

static size_t ring_physical_index(const ds_ring *r, size_t index) {
    size_t tail = r->cap - r->head;
    return index < tail ? r->head + index : index - tail;
}

static void *ring_slot(ds_ring *r, size_t index) {
    return (unsigned char *)r->data + ring_physical_index(r, index) * r->elem_size;
}

static const void *ring_cslot(const ds_ring *r, size_t index) {
    return (const unsigned char *)r->data + ring_physical_index(r, index) * r->elem_size;
}

ds_status ds_ring_init(ds_ring *r, size_t elem_size, size_t capacity, const ds_allocator *alloc) {
    assert(r != nullptr);
    assert(elem_size > 0);
    assert(capacity > 0);

    *r = (ds_ring){0};
    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    if (capacity > ds_internal_capacity_limit(elem_size)) {
        return DS_ERR_OVERFLOW;
    }
    size_t bytes = 0;
    if (ckd_mul(&bytes, capacity, elem_size)) {
        return DS_ERR_OVERFLOW;
    }
    void *data = alloc->alloc(alloc->ctx, bytes);
    if (data == nullptr) {
        return DS_ERR_NOMEM;
    }

    r->data = data;
    r->cap = capacity;
    r->elem_size = elem_size;
    r->alloc = *alloc;
    return DS_OK;
}

void ds_ring_free(ds_ring *r) {
    assert(r != nullptr);
    if (r->data != nullptr) {
        r->alloc.free(r->alloc.ctx, r->data, r->cap * r->elem_size);
    }
    *r = (ds_ring){0};
}

void ds_ring_clear(ds_ring *r) {
    assert(r != nullptr);
    r->len = 0;
    r->head = 0;
}

size_t ds_ring_len(const ds_ring *r) {
    assert(r != nullptr);
    return r->len;
}

size_t ds_ring_cap(const ds_ring *r) {
    assert(r != nullptr);
    return r->cap;
}

bool ds_ring_is_empty(const ds_ring *r) {
    assert(r != nullptr);
    return r->len == 0;
}

bool ds_ring_is_full(const ds_ring *r) {
    assert(r != nullptr);
    return r->len == r->cap;
}

bool ds_ring_push(ds_ring *r, const void *value) {
    assert(r != nullptr);
    assert(value != nullptr);

    if (r->len == r->cap) {
        return false;
    }
    memcpy(ring_slot(r, r->len), value, r->elem_size);
    r->len++;
    return true;
}

void *ds_ring_pop(ds_ring *r, void *out) {
    assert(r != nullptr);
    assert(out != nullptr);
    assert(r->len > 0);

    memcpy(out, ring_cslot(r, 0), r->elem_size);
    r->len--;
    if (r->len == 0) {
        r->head = 0;
    } else {
        r->head++;
        if (r->head == r->cap) {
            r->head = 0;
        }
    }
    return out;
}

void *ds_ring_peek(const ds_ring *r, void *out) {
    assert(r != nullptr);
    assert(out != nullptr);
    assert(r->len > 0);

    memcpy(out, ring_cslot(r, 0), r->elem_size);
    return out;
}
