#include <assert.h>

#include "adt/queue.h"

void ds_queue_init(ds_queue *q, size_t elem_size) {
    assert(q != nullptr);
    ds_ring_buffer_init(&q->base, elem_size);
}

void ds_queue_free(ds_queue *q) {
    assert(q != nullptr);
    ds_ring_buffer_free(&q->base);
}

size_t ds_queue_len(const ds_queue *q) {
    assert(q != nullptr);
    return ds_ring_buffer_len(&q->base);
}

ds_status ds_queue_push(ds_queue *q, const void *value) {
    assert(q != nullptr);
    assert(value != nullptr);
    return ds_ring_buffer_push(&q->base, value);
}

bool ds_queue_pop(ds_queue *q, void *out) {
    assert(q != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&q->base) == 0) {
        return false;
    }
    ds_ring_buffer_pop(&q->base, out);
    return true;
}

bool ds_queue_peek(const ds_queue *q, void *out) {
    assert(q != nullptr);
    assert(out != nullptr);
    if (ds_ring_buffer_len(&q->base) == 0) {
        return false;
    }
    ds_ring_buffer_peek(&q->base, out);
    return true;
}

void ds_queue_clear(ds_queue *q) {
    assert(q != nullptr);
    ds_ring_buffer_clear(&q->base);
}
