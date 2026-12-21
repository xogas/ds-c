#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/heap.h"
#include "ds-c/status.h"
#include "ds-c/vector.h"

static unsigned char *heap_element(ds_heap *heap, size_t index) {
    return (unsigned char *)ds_vector_data(&heap->vector) + index * heap->vector.elem_size;
}

static const unsigned char *heap_celement(const ds_heap *heap, size_t index) {
    return (const unsigned char *)ds_vector_cdata(&heap->vector) + index * heap->vector.elem_size;
}

static int heap_compare(const ds_heap *heap, size_t lhs, size_t rhs) {
    return heap->compare(heap_celement(heap, lhs), heap_celement(heap, rhs), heap->ctx);
}

static void heap_swap(ds_heap *heap, size_t lhs, size_t rhs) {
    unsigned char *left = heap_element(heap, lhs);
    unsigned char *right = heap_element(heap, rhs);
    for (size_t i = 0; i < heap->vector.elem_size; i++) {
        unsigned char tmp = left[i];
        left[i] = right[i];
        right[i] = tmp;
    }
}

static void heap_sift_up(ds_heap *heap, size_t index) {
    while (index > 0) {
        size_t parent = (index - 1) / 2;
        if (heap_compare(heap, index, parent) >= 0) {
            break;
        }
        heap_swap(heap, index, parent);
        index = parent;
    }
}

static void heap_sift_down(ds_heap *heap, size_t index) {
    size_t len = heap->vector.len;
    while (index < len / 2) {
        size_t left = index * 2 + 1;
        size_t right = left + 1;
        size_t smallest = left;
        if (right < len && heap_compare(heap, right, left) < 0) {
            smallest = right;
        }
        if (heap_compare(heap, smallest, index) >= 0) {
            break;
        }
        heap_swap(heap, index, smallest);
        index = smallest;
    }
}

static void heap_heapify(ds_heap *heap) {
    for (size_t i = heap->vector.len / 2; i > 0; i--) {
        heap_sift_down(heap, i - 1);
    }
}

void ds_heap_init(
    ds_heap *heap, size_t elem_size, ds_heap_compare_fn compare, void *ctx, const ds_allocator *alloc
) {
    assert(heap != nullptr);
    assert(compare != nullptr);
    ds_vector_init(&heap->vector, elem_size, alloc);
    heap->compare = compare;
    heap->ctx = ctx;
}

void ds_heap_free(ds_heap *heap) {
    assert(heap != nullptr);
    ds_vector_free(&heap->vector);
    *heap = (ds_heap){0};
}

void ds_heap_clear(ds_heap *heap) {
    assert(heap != nullptr);
    ds_vector_clear(&heap->vector);
}

size_t ds_heap_len(const ds_heap *heap) {
    assert(heap != nullptr);
    return ds_vector_len(&heap->vector);
}

size_t ds_heap_cap(const ds_heap *heap) {
    assert(heap != nullptr);
    return ds_vector_cap(&heap->vector);
}

bool ds_heap_is_empty(const ds_heap *heap) {
    assert(heap != nullptr);
    return ds_vector_is_empty(&heap->vector);
}

ds_status ds_heap_reserve(ds_heap *heap, size_t min_cap) {
    assert(heap != nullptr);
    return ds_vector_reserve(&heap->vector, min_cap);
}

ds_status ds_heap_build(ds_heap *heap, const void *values, size_t count) {
    assert(heap != nullptr);
    assert(values != nullptr || count == 0);
    if (count == 0) {
        ds_vector_clear(&heap->vector);
        return DS_OK;
    }

    ds_status st = ds_vector_reserve(&heap->vector, count);
    if (st != DS_OK) {
        return st;
    }
    st = ds_vector_resize(&heap->vector, count, nullptr);
    if (st != DS_OK) {
        return st;
    }

    const unsigned char *src = (const unsigned char *)values;
    for (size_t i = 0; i < count; i++) {
        ds_vector_set(&heap->vector, i, src + i * heap->vector.elem_size);
    }
    heap_heapify(heap);
    return DS_OK;
}

ds_status ds_heap_push(ds_heap *heap, const void *value) {
    assert(heap != nullptr);
    assert(value != nullptr);
    ds_status st = ds_vector_push(&heap->vector, value);
    if (st != DS_OK) {
        return st;
    }
    heap_sift_up(heap, heap->vector.len - 1);
    return DS_OK;
}

void *ds_heap_pop(ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    assert(heap->vector.len > 0);

    size_t len = heap->vector.len;
    size_t elem_size = heap->vector.elem_size;
    unsigned char *root = heap_element(heap, 0);
    memcpy(out, root, elem_size);
    if (len > 1) {
        unsigned char *last = heap_element(heap, len - 1);
        memcpy(root, last, elem_size);
    }
    heap->vector.len = len - 1;
    if (len > 1) {
        heap_sift_down(heap, 0);
    }
    return out;
}

void *ds_heap_peek(const ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    assert(heap->vector.len > 0);
    memcpy(out, heap_celement(heap, 0), heap->vector.elem_size);
    return out;
}
