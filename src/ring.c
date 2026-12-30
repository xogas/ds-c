#include "ds-c/ring.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t ring_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

enum ds_status ds_ring_init(struct ds_ring *ring, size_t capacity) {
    assert(ring != nullptr);
    assert(capacity > 0);
    if (capacity > ring_capacity_limit()) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, capacity, sizeof(int32_t))) {
        return DS_ERR_OVERFLOW;
    }
    int32_t *data = malloc(bytes);
    if (data == nullptr) {
        return DS_ERR_NOMEM;
    }

    ring->data = data;
    ring->cap = capacity;
    ring->head = 0;
    ring->len = 0;
    return DS_OK;
}

void ds_ring_free(struct ds_ring *ring) {
    assert(ring != nullptr);
    free(ring->data);
    *ring = (struct ds_ring){ .data = nullptr, .cap = 0, .head = 0, .len = 0 };
}

void ds_ring_clear(struct ds_ring *ring) {
    assert(ring != nullptr);
    ring->head = 0;
    ring->len = 0;
}

enum ds_status ds_ring_push(struct ds_ring *ring, int32_t value) {
    assert(ring != nullptr);
    if (ring->len == ring->cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t index = (ring->head + ring->len) % ring->cap;
    ring->data[index] = value;
    ring->len++;
    return DS_OK;
}

bool ds_ring_pop(struct ds_ring *ring, int32_t *out) {
    assert(ring != nullptr);
    assert(out != nullptr);
    if (ring->len == 0) {
        return false;
    }

    *out = ring->data[ring->head];
    ring->len--;
    if (ring->len == 0) {
        ring->head = 0;
    } else {
        ring->head = (ring->head + 1) % ring->cap;
    }
    return true;
}

bool ds_ring_peek(const struct ds_ring *ring, int32_t *out) {
    assert(ring != nullptr);
    assert(out != nullptr);
    if (ring->len == 0) {
        return false;
    }
    *out = ring->data[ring->head];
    return true;
}
