#include <assert.h>

#include "ds-c/allocator.h"
#include "ds-c/stack.h"
#include "ds-c/status.h"
#include "ds-c/vector.h"

void ds_stack_init(ds_stack *s, size_t elem_size, const ds_allocator *alloc) {
    assert(s != nullptr);
    ds_vector_init(&s->base, elem_size, alloc);
}

void ds_stack_free(ds_stack *s) {
    assert(s != nullptr);
    ds_vector_free(&s->base);
}

void ds_stack_clear(ds_stack *s) {
    assert(s != nullptr);
    ds_vector_clear(&s->base);
}

size_t ds_stack_len(const ds_stack *s) {
    assert(s != nullptr);
    return ds_vector_len(&s->base);
}

bool ds_stack_is_empty(const ds_stack *s) {
    assert(s != nullptr);
    return ds_vector_is_empty(&s->base);
}

ds_status ds_stack_push(ds_stack *s, const void *value) {
    assert(s != nullptr);
    assert(value != nullptr);
    return ds_vector_push(&s->base, value);
}

void *ds_stack_pop(ds_stack *s, void *out) {
    assert(s != nullptr);
    assert(out != nullptr);
    return ds_vector_pop(&s->base, out);
}

void *ds_stack_peek(const ds_stack *s, void *out) {
    assert(s != nullptr);
    assert(out != nullptr);
    size_t len = ds_vector_len(&s->base);
    assert(len > 0);
    return ds_vector_get(&s->base, len - 1, out);
}
