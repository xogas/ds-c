#ifndef DS_C_VECTOR_H
#define DS_C_VECTOR_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   data is nullptr when cap == 0; otherwise it points to cap int32_t slots.
 *   len <= cap; data[0..len) holds the live elements.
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
