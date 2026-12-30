#ifndef DS_C_STACK_H
#define DS_C_STACK_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   data is nullptr when cap == 0; otherwise it points to cap int32_t slots.
 *   len <= cap; data[0..len) holds the live elements.
 *   The top of the stack is data[len - 1] when len > 0.
 */
struct ds_stack {
    int32_t *data;
    size_t len;
    size_t cap;
};

void ds_stack_init(struct ds_stack *stack);

void ds_stack_free(struct ds_stack *stack);

void ds_stack_clear(struct ds_stack *stack);

enum ds_status ds_stack_push(struct ds_stack *stack, int32_t value);

bool ds_stack_pop(struct ds_stack *stack, int32_t *out);

bool ds_stack_peek(const struct ds_stack *stack, int32_t *out);

#endif /* DS_C_STACK_H */
