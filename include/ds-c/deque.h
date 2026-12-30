#ifndef DS_C_DEQUE_H
#define DS_C_DEQUE_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   data is nullptr when cap == 0; otherwise it points to cap int32_t slots.
 *   len <= cap; len == 0 implies head == 0.
 *   When cap > 0, head < cap.
 *   Element i from the front is data[(head + i) % cap] for i in [0, len);
 *   the back element is i = len - 1.
 */
struct ds_deque {
    int32_t *data;
    size_t cap;
    size_t head;
    size_t len;
};

void ds_deque_init(struct ds_deque *deque);

void ds_deque_free(struct ds_deque *deque);

void ds_deque_clear(struct ds_deque *deque);

enum ds_status ds_deque_push_front(struct ds_deque *deque, int32_t value);

enum ds_status ds_deque_push_back(struct ds_deque *deque, int32_t value);

bool ds_deque_pop_front(struct ds_deque *deque, int32_t *out);

bool ds_deque_pop_back(struct ds_deque *deque, int32_t *out);

bool ds_deque_peek_front(const struct ds_deque *deque, int32_t *out);

bool ds_deque_peek_back(const struct ds_deque *deque, int32_t *out);

#endif /* DS_C_DEQUE_H */
