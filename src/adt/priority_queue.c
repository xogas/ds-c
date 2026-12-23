#include <assert.h>

#include "adt/priority_queue.h"

void ds_priority_queue_init(
    ds_priority_queue *pq, size_t elem_size, ds_heap_compare_fn compare, void *ctx
) {
    assert(pq != nullptr);
    assert(compare != nullptr);
    ds_heap_init(&pq->base, elem_size, compare, ctx);
}

void ds_priority_queue_free(ds_priority_queue *pq) {
    assert(pq != nullptr);
    ds_heap_free(&pq->base);
}

size_t ds_priority_queue_len(const ds_priority_queue *pq) {
    assert(pq != nullptr);
    return ds_heap_len(&pq->base);
}

ds_status ds_priority_queue_push(ds_priority_queue *pq, const void *value) {
    assert(pq != nullptr);
    assert(value != nullptr);
    return ds_heap_push(&pq->base, value);
}

bool ds_priority_queue_pop(ds_priority_queue *pq, void *out) {
    assert(pq != nullptr);
    assert(out != nullptr);
    return ds_heap_pop(&pq->base, out);
}

bool ds_priority_queue_peek(const ds_priority_queue *pq, void *out) {
    assert(pq != nullptr);
    assert(out != nullptr);
    return ds_heap_peek(&pq->base, out);
}

void ds_priority_queue_clear(ds_priority_queue *pq) {
    assert(pq != nullptr);
    ds_heap_clear(&pq->base);
}
