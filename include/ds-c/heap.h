#ifndef DS_C_HEAP_H
#define DS_C_HEAP_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

enum ds_heap_order {
    DS_HEAP_MIN,
    DS_HEAP_MAX,
};

/*
 * Invariants:
 *   data is nullptr when cap == 0; otherwise it points to cap int32_t slots.
 *   len <= cap; data[0..len) holds the heap elements.
 *   For order DS_HEAP_MIN, data[(i - 1) / 2] <= data[i] for every i in
 *   [1, len), so data[0] is the minimum. For order DS_HEAP_MAX, the
 *   comparisons are reversed and data[0] is the maximum.
 */
struct ds_heap {
    int32_t *data;
    size_t len;
    size_t cap;
    enum ds_heap_order order;
};

void ds_heap_init(struct ds_heap *heap, enum ds_heap_order order);

void ds_heap_free(struct ds_heap *heap);

void ds_heap_clear(struct ds_heap *heap);

enum ds_status ds_heap_push(struct ds_heap *heap, int32_t value);

bool ds_heap_pop(struct ds_heap *heap, int32_t *out);

bool ds_heap_peek(const struct ds_heap *heap, int32_t *out);

#endif /* DS_C_HEAP_H */
