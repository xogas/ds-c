#include <assert.h>

#include "adt/stack.h"

void ds_stack_init(ds_stack *s, size_t elem_size) {
    assert(s != nullptr);
    ds_vector_init(&s->base, elem_size);
}

void ds_stack_free(ds_stack *s) {
    assert(s != nullptr);
    ds_vector_free(&s->base);
}

size_t ds_stack_len(const ds_stack *s) {
    assert(s != nullptr);
    return ds_vector_len(&s->base);
}

ds_status ds_stack_push(ds_stack *s, const void *value) {
    assert(s != nullptr);
    assert(value != nullptr);
    return ds_vector_push(&s->base, value);
}

bool ds_stack_pop(ds_stack *s, void *out) {
    assert(s != nullptr);
    assert(out != nullptr);
    size_t len = ds_vector_len(&s->base);
    if (len == 0) {
        return false;
    }
    ds_vector_remove(&s->base, len - 1, out);
    return true;
}

bool ds_stack_peek(const ds_stack *s, void *out) {
    assert(s != nullptr);
    assert(out != nullptr);
    size_t len = ds_vector_len(&s->base);
    if (len == 0) {
        return false;
    }
    ds_vector_get(&s->base, len - 1, out);
    return true;
}

void ds_stack_clear(ds_stack *s) {
    assert(s != nullptr);
    ds_vector_resize(&s->base, 0, nullptr);
}
