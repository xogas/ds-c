#ifndef DS_C_RING_H
#define DS_C_RING_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   cap > 0; data points to cap int32_t slots.
 *   head < cap; len <= cap.
 *   The empty ring has head == 0 and len == 0.
 *   Element i from the front is data[(head + i) % cap] for i in [0, len);
 *   the next write goes to data[(head + len) % cap].
 */
struct ds_ring {
    int32_t *data;
    size_t cap;
    size_t head;
    size_t len;
};

enum ds_status ds_ring_init(struct ds_ring *ring, size_t capacity);

void ds_ring_free(struct ds_ring *ring);

void ds_ring_clear(struct ds_ring *ring);

enum ds_status ds_ring_push(struct ds_ring *ring, int32_t value);

bool ds_ring_pop(struct ds_ring *ring, int32_t *out);

bool ds_ring_peek(const struct ds_ring *ring, int32_t *out);

#endif /* DS_C_RING_H */
