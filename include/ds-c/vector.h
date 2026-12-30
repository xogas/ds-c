#ifndef DS_C_VECTOR_H
#define DS_C_VECTOR_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Growable contiguous array of int32_t elements.
 *
 * Invariants:
 *   data points to cap int32_t slots, or is nullptr when cap == 0.
 *   len is the number of live elements in data[0..len); len <= cap.
 *   Fields are public for inspection; modifying them directly breaks the
 *   invariants above.
 *
 * Growth and limits:
 *   Growing from zero capacity starts at 8 elements; reserve and growing
 *   resize double capacity until the requested length fits. Capacity is
 *   capped at min(SIZE_MAX, PTRDIFF_MAX) / sizeof(int32_t); larger requests
 *   return DS_ERR_OVERFLOW. shrink_to_fit sets cap to len.
 *
 * Contract:
 *   Status-returning functions return DS_OK, DS_ERR_NOMEM, or DS_ERR_OVERFLOW;
 *   failure leaves the vector unchanged. v must be non-null; index must be
 *   < len, except insert where index may equal len. init must be called on
 *   uninitialized or freed storage. free is idempotent and resets the vector
 *   to the empty state (the same state as init). Reallocation and free
 *   invalidate data. resize fills added elements with value; when shrinking,
 *   value is ignored and only len is reduced. Not thread-safe.
 *
 * Complexity: push amortized O(1); insert/remove O(len - index); reserve,
 * shrink_to_fit, and growing resize O(cap); get/set O(1); free O(1).
 */
struct ds_vector {
    int32_t *data;
    size_t len;
    size_t cap;
};

void ds_vector_init(struct ds_vector *v);

void ds_vector_free(struct ds_vector *v);

enum ds_status ds_vector_reserve(struct ds_vector *v, size_t min_cap);

enum ds_status ds_vector_shrink_to_fit(struct ds_vector *v);

enum ds_status ds_vector_resize(struct ds_vector *v, size_t new_len, int32_t value);

enum ds_status ds_vector_push(struct ds_vector *v, int32_t value);

enum ds_status ds_vector_insert(struct ds_vector *v, size_t index, int32_t value);

void ds_vector_set(struct ds_vector *v, size_t index, int32_t value);

int32_t ds_vector_get(const struct ds_vector *v, size_t index);

int32_t ds_vector_remove(struct ds_vector *v, size_t index);

#endif /* DS_C_VECTOR_H */
