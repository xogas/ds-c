#include "ds-c/heap.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t heap_initial_capacity = 8;

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t heap_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static enum ds_status heap_grow(struct ds_heap *heap) {
    size_t max_cap = heap_capacity_limit();
    size_t new_cap = 0;
    if (heap->cap == 0) {
        new_cap = heap_initial_capacity;
    } else if (heap->cap > max_cap / 2) {
        new_cap = max_cap;
    } else {
        new_cap = heap->cap * 2;
    }
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    if (new_cap <= heap->cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, new_cap, sizeof(int32_t))) {
        return DS_ERR_OVERFLOW;
    }
    int32_t *new_data = nullptr;
    if (heap->data == nullptr) {
        new_data = malloc(bytes);
    } else {
        new_data = realloc(heap->data, bytes);
    }
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    heap->data = new_data;
    heap->cap = new_cap;
    return DS_OK;
}

static bool heap_comes_before(const struct ds_heap *heap, int32_t a, int32_t b) {
    if (heap->order == DS_HEAP_MIN) {
        return a < b;
    }
    return a > b;
}

static void heap_swap(int32_t *a, int32_t *b) {
    int32_t tmp = *a;
    *a = *b;
    *b = tmp;
}

static void heap_sift_up(struct ds_heap *heap, size_t index) {
    while (index > 0) {
        size_t parent = (index - 1) / 2;
        if (!heap_comes_before(heap, heap->data[index], heap->data[parent])) {
            break;
        }
        heap_swap(&heap->data[parent], &heap->data[index]);
        index = parent;
    }
}

static void heap_sift_down(struct ds_heap *heap, size_t index) {
    while (true) {
        size_t left = index * 2 + 1;
        if (left >= heap->len) {
            break;
        }
        size_t best = left;
        size_t right = left + 1;
        if (right < heap->len && heap_comes_before(heap, heap->data[right], heap->data[left])) {
            best = right;
        }
        if (!heap_comes_before(heap, heap->data[best], heap->data[index])) {
            break;
        }
        heap_swap(&heap->data[index], &heap->data[best]);
        index = best;
    }
}

void ds_heap_init(struct ds_heap *heap, enum ds_heap_order order) {
    assert(heap != nullptr);
    assert(order == DS_HEAP_MIN || order == DS_HEAP_MAX);
    heap->data = nullptr;
    heap->len = 0;
    heap->cap = 0;
    heap->order = order;
}

void ds_heap_free(struct ds_heap *heap) {
    assert(heap != nullptr);
    free(heap->data);
    *heap = (struct ds_heap){ .data = nullptr, .len = 0, .cap = 0, .order = DS_HEAP_MIN };
}

void ds_heap_clear(struct ds_heap *heap) {
    assert(heap != nullptr);
    heap->len = 0;
}

enum ds_status ds_heap_push(struct ds_heap *heap, int32_t value) {
    assert(heap != nullptr);
    if (heap->len == heap->cap) {
        enum ds_status st = heap_grow(heap);
        if (st != DS_OK) {
            return st;
        }
    }
    heap->data[heap->len] = value;
    heap->len++;
    heap_sift_up(heap, heap->len - 1);
    return DS_OK;
}

bool ds_heap_pop(struct ds_heap *heap, int32_t *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    if (heap->len == 0) {
        return false;
    }
    *out = heap->data[0];
    heap->len--;
    if (heap->len > 0) {
        heap->data[0] = heap->data[heap->len];
        heap_sift_down(heap, 0);
    }
    return true;
}

bool ds_heap_peek(const struct ds_heap *heap, int32_t *out) {
    assert(heap != nullptr);
    assert(out != nullptr);
    if (heap->len == 0) {
        return false;
    }
    *out = heap->data[0];
    return true;
}
