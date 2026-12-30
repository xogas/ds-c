#include "ds-c/stack.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t stack_initial_capacity = 8;

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t stack_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static enum ds_status stack_grow(struct ds_stack *stack) {
    size_t max_cap = stack_capacity_limit();
    size_t new_cap = 0;
    if (stack->cap == 0) {
        new_cap = stack_initial_capacity;
    } else if (stack->cap > max_cap / 2) {
        new_cap = max_cap;
    } else {
        new_cap = stack->cap * 2;
    }
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    if (new_cap <= stack->cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (ckd_mul(&bytes, new_cap, sizeof(int32_t))) {
        return DS_ERR_OVERFLOW;
    }
    int32_t *new_data = nullptr;
    if (stack->data == nullptr) {
        new_data = malloc(bytes);
    } else {
        new_data = realloc(stack->data, bytes);
    }
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    stack->data = new_data;
    stack->cap = new_cap;
    return DS_OK;
}

void ds_stack_init(struct ds_stack *stack) {
    assert(stack != nullptr);
    stack->data = nullptr;
    stack->len = 0;
    stack->cap = 0;
}

void ds_stack_free(struct ds_stack *stack) {
    assert(stack != nullptr);
    free(stack->data);
    *stack = (struct ds_stack){ .data = nullptr, .len = 0, .cap = 0 };
}

void ds_stack_clear(struct ds_stack *stack) {
    assert(stack != nullptr);
    stack->len = 0;
}

enum ds_status ds_stack_push(struct ds_stack *stack, int32_t value) {
    assert(stack != nullptr);
    if (stack->len == stack->cap) {
        enum ds_status st = stack_grow(stack);
        if (st != DS_OK) {
            return st;
        }
    }
    stack->data[stack->len] = value;
    stack->len++;
    return DS_OK;
}

bool ds_stack_pop(struct ds_stack *stack, int32_t *out) {
    assert(stack != nullptr);
    assert(out != nullptr);
    if (stack->len == 0) {
        return false;
    }
    *out = stack->data[stack->len - 1];
    stack->len--;
    return true;
}

bool ds_stack_peek(const struct ds_stack *stack, int32_t *out) {
    assert(stack != nullptr);
    assert(out != nullptr);
    if (stack->len == 0) {
        return false;
    }
    *out = stack->data[stack->len - 1];
    return true;
}
