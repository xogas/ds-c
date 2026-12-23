#include <assert.h>

#include "ds/heap.h"

static void heap_swap(unsigned char *a, unsigned char *b, size_t elem_size) {
    for (size_t i = 0; i < elem_size; i++) {
        unsigned char tmp = a[i];
        a[i] = b[i];
        b[i] = tmp;
    }
}

static void heap_sift_up(ds_heap *heap, size_t index) {
    size_t elem_size = heap->base.elem_size;
    unsigned char *data = ds_vector_data(&heap->base);

    while (index > 0) {
        size_t parent = (index - 1) / 2;
        unsigned char *child = data + index * elem_size;
        unsigned char *parent_ptr = data + parent * elem_size;
        if (heap->compare(child, parent_ptr, heap->ctx) >= 0) {
            break;
        }
        heap_swap(child, parent_ptr, elem_size);
        index = parent;
    }
}

static void heap_sift_down(ds_heap *heap, size_t index) {
    size_t len = ds_vector_len(&heap->base);
    size_t elem_size = heap->base.elem_size;
    unsigned char *data = ds_vector_data(&heap->base);

    while (true) {
        size_t left = index * 2 + 1;
        if (left >= len) {
            break;
        }
        size_t best = left;
        size_t right = left + 1;
        if (right < len &&
            heap->compare(data + right * elem_size, data + left * elem_size, heap->ctx) < 0) {
            best = right;
        }
        if (heap->compare(data + best * elem_size, data + index * elem_size, heap->ctx) >= 0) {
            break;
        }
        heap_swap(data + best * elem_size, data + index * elem_size, elem_size);
        index = best;
    }
}

void ds_heap_init(ds_heap *heap, size_t elem_size, ds_heap_compare_fn compare, void *ctx) {
    assert(heap != nullptr);
    assert(compare != nullptr);
    ds_vector_init(&heap->base, elem_size);
    heap->compare = compare;
    heap->ctx = ctx;
}

void ds_heap_free(ds_heap *heap) {
    assert(heap != nullptr);
    ds_vector_free(&heap->base);
    heap->compare = nullptr;
    heap->ctx = nullptr;
}

size_t ds_heap_len(const ds_heap *heap) {
    assert(heap != nullptr);
    return ds_vector_len(&heap->base);
}

ds_status ds_heap_push(ds_heap *heap, const void *value) {
    assert(heap != nullptr);
    assert(value != nullptr);

    ds_status st = ds_vector_push(&heap->base, value);
    if (st != DS_OK) {
        return st;
    }
    heap_sift_up(heap, ds_vector_len(&heap->base) - 1);
    return DS_OK;
}

bool ds_heap_pop(ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);

    size_t len = ds_vector_len(&heap->base);
    if (len == 0) {
        return false;
    }
    if (len > 1) {
        unsigned char *data = ds_vector_data(&heap->base);
        heap_swap(data, data + (len - 1) * heap->base.elem_size, heap->base.elem_size);
    }
    ds_vector_remove(&heap->base, len - 1, out);
    heap_sift_down(heap, 0);
    return true;
}

bool ds_heap_peek(const ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);

    if (ds_vector_len(&heap->base) == 0) {
        return false;
    }
    ds_vector_get(&heap->base, 0, out);
    return true;
}

void ds_heap_clear(ds_heap *heap) {
    assert(heap != nullptr);
    ds_vector_resize(&heap->base, 0, nullptr);
}
