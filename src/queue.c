#include <assert.h>

#include "ds-c/allocator.h"
#include "ds-c/deque.h"
#include "ds-c/queue.h"
#include "ds-c/status.h"

void ds_queue_init(ds_queue *q, size_t elem_size, const ds_allocator *alloc) {
    assert(q != nullptr);
    ds_deque_init(&q->base, elem_size, alloc);
}

void ds_queue_free(ds_queue *q) {
    assert(q != nullptr);
    ds_deque_free(&q->base);
}

void ds_queue_clear(ds_queue *q) {
    assert(q != nullptr);
    ds_deque_clear(&q->base);
}

size_t ds_queue_len(const ds_queue *q) {
    assert(q != nullptr);
    return ds_deque_len(&q->base);
}

bool ds_queue_is_empty(const ds_queue *q) {
    assert(q != nullptr);
    return ds_deque_is_empty(&q->base);
}

ds_status ds_queue_push(ds_queue *q, const void *value) {
    assert(q != nullptr);
    assert(value != nullptr);
    return ds_deque_push_back(&q->base, value);
}

void *ds_queue_pop(ds_queue *q, void *out) {
    assert(q != nullptr);
    assert(out != nullptr);
    return ds_deque_pop_front(&q->base, out);
}

void *ds_queue_peek(const ds_queue *q, void *out) {
    assert(q != nullptr);
    assert(out != nullptr);
    assert(ds_deque_len(&q->base) > 0);
    return ds_deque_get(&q->base, 0, out);
}
