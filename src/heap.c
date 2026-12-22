#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/heap.h"
#include "ds-c/status.h"

enum {
    HEAP_INITIAL_CAP = 8,
};

static unsigned char *heap_element(ds_heap *heap, size_t index) {
    return heap->data + index * heap->elem_size;
}

static const unsigned char *heap_celement(const ds_heap *heap, size_t index) {
    return heap->data + index * heap->elem_size;
}

static int heap_compare(const ds_heap *heap, size_t lhs, size_t rhs) {
    return heap->compare(heap_celement(heap, lhs), heap_celement(heap, rhs), heap->ctx);
}

static void heap_swap(ds_heap *heap, size_t lhs, size_t rhs) {
    unsigned char *left = heap_element(heap, lhs);
    unsigned char *right = heap_element(heap, rhs);
    for (size_t i = 0; i < heap->elem_size; i++) {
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
    size_t len = heap->len;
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
    for (size_t i = heap->len / 2; i > 0; i--) {
        heap_sift_down(heap, i - 1);
    }
}

static ds_status heap_reserve_storage(ds_heap *heap, size_t min_cap) {
    if (min_cap <= heap->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_capacity_limit(heap->elem_size);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = heap->cap == 0 ? HEAP_INITIAL_CAP : heap->cap;
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    while (new_cap < min_cap) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(new_cap, 2, &doubled) || doubled > max_cap) {
            new_cap = min_cap;
            break;
        }
        new_cap = doubled;
    }

    size_t old_bytes = 0;
    size_t new_bytes = 0;
    if (!ds_checked_size_mul(heap->cap, heap->elem_size, &old_bytes) ||
        !ds_checked_size_mul(new_cap, heap->elem_size, &new_bytes)) {
        return DS_ERR_OVERFLOW;
    }

    void *new_data = nullptr;
    if (heap->data == nullptr) {
        new_data = heap->alloc.alloc(heap->alloc.ctx, new_bytes);
    } else if (heap->alloc.realloc != nullptr) {
        new_data = heap->alloc.realloc(heap->alloc.ctx, heap->data, old_bytes, new_bytes);
    } else {
        new_data = heap->alloc.alloc(heap->alloc.ctx, new_bytes);
        if (new_data != nullptr) {
            memcpy(new_data, heap->data, heap->len * heap->elem_size);
            heap->alloc.free(heap->alloc.ctx, heap->data, old_bytes);
        }
    }

    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    heap->data = new_data;
    heap->cap = new_cap;
    return DS_OK;
}

void ds_heap_init(
    ds_heap *heap, size_t elem_size, ds_heap_compare_fn compare, void *ctx,
    const ds_allocator *alloc
) {
    assert(heap != nullptr);
    assert(compare != nullptr);
    assert(elem_size > 0);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    heap->data = nullptr;
    heap->len = 0;
    heap->cap = 0;
    heap->elem_size = elem_size;
    heap->compare = compare;
    heap->ctx = ctx;
    heap->alloc = *alloc;
}

void ds_heap_free(ds_heap *heap) {
    assert(heap != nullptr);
    if (heap->data != nullptr) {
        heap->alloc.free(heap->alloc.ctx, heap->data, heap->cap * heap->elem_size);
    }
    *heap = (ds_heap){0};
}

void ds_heap_clear(ds_heap *heap) {
    assert(heap != nullptr);
    heap->len = 0;
}

size_t ds_heap_len(const ds_heap *heap) {
    assert(heap != nullptr);
    return heap->len;
}

size_t ds_heap_cap(const ds_heap *heap) {
    assert(heap != nullptr);
    return heap->cap;
}

bool ds_heap_is_empty(const ds_heap *heap) {
    assert(heap != nullptr);
    return heap->len == 0;
}

ds_status ds_heap_reserve(ds_heap *heap, size_t min_cap) {
    assert(heap != nullptr);
    return heap_reserve_storage(heap, min_cap);
}

ds_status ds_heap_build(ds_heap *heap, const void *values, size_t count) {
    assert(heap != nullptr);
    assert(values != nullptr || count == 0);
    if (count == 0) {
        heap->len = 0;
        return DS_OK;
    }

    ds_status st = heap_reserve_storage(heap, count);
    if (st != DS_OK) {
        return st;
    }

    const unsigned char *src = (const unsigned char *)values;
    memcpy(heap->data, src, count * heap->elem_size);
    heap->len = count;
    heap_heapify(heap);
    return DS_OK;
}

ds_status ds_heap_push(ds_heap *heap, const void *value) {
    assert(heap != nullptr);
    assert(value != nullptr);

    size_t new_len = 0;
    if (!ds_checked_size_add(heap->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = heap_reserve_storage(heap, new_len);
    if (st != DS_OK) {
        return st;
    }

    memcpy(heap_element(heap, heap->len), value, heap->elem_size);
    heap->len = new_len;
    heap_sift_up(heap, heap->len - 1);
    return DS_OK;
}

void *ds_heap_pop(ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    assert(heap->len > 0);

    size_t len = heap->len;
    unsigned char *root = heap_element(heap, 0);
    memcpy(out, root, heap->elem_size);
    if (len > 1) {
        unsigned char *last = heap_element(heap, len - 1);
        memcpy(root, last, heap->elem_size);
    }
    heap->len = len - 1;
    if (len > 1) {
        heap_sift_down(heap, 0);
    }
    return out;
}

void *ds_heap_peek(const ds_heap *heap, void *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    assert(heap->len > 0);
    memcpy(out, heap_celement(heap, 0), heap->elem_size);
    return out;
}
