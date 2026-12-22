#ifndef DS_C_VECTOR_H
#define DS_C_VECTOR_H

#include <stddef.h>

#include "datastruct/status.h"

/*
 * Type-erased dynamic array. Caller owns *v; v owns its backing storage.
 * Elements are copied bytewise and never cleaned up.
 *
 * Element type must be a complete, unqualified, non-array object type with
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify elem_size.
 * Capacity is capped at min(SIZE_MAX, PTRDIFF_MAX) / elem_size; over-limit
 * requests return DS_ERR_OVERFLOW. Allocation failure returns DS_ERR_NOMEM;
 * failures leave v unchanged. Calls are not thread-safe.
 *
 * Input and output pointers must not overlap v's storage; value pointers must
 * be non-null except in resize. Index arguments must be < len except insert
 * (<= len); pop requires non-empty; out must be non-null. Pointers from at,
 * cat, data, cdata, end, and cend are invalidated by reallocation or free.
 *
 * Complexity: push amortized O(1); insert/remove O(len - index);
 * reserve/shrink_to_fit/growing resize O(cap); the rest O(1). Typed handle
 * resize zero-initializes added elements; runtime resize with value ==
 * nullptr zero-fills added bytes.
 */
typedef struct ds_vector {
    /* Owned by vector; nullptr when cap == 0. */
    void *data;
    size_t len;
    size_t cap;
    size_t elem_size;
} ds_vector;

/* elem_size must be > 0. */
void ds_vector_init(ds_vector *v, size_t elem_size);

/* Idempotent; zeroes v. */
void ds_vector_free(ds_vector *v);

void ds_vector_clear(ds_vector *v);

size_t ds_vector_len(const ds_vector *v);

size_t ds_vector_cap(const ds_vector *v);

bool ds_vector_is_empty(const ds_vector *v);

/* Rounds capacity up. */
ds_status ds_vector_reserve(ds_vector *v, size_t min_cap);

ds_status ds_vector_shrink_to_fit(ds_vector *v);

ds_status ds_vector_resize(ds_vector *v, size_t new_len, const void *value);

ds_status ds_vector_push(ds_vector *v, const void *value);

ds_status ds_vector_insert(ds_vector *v, size_t index, const void *value);

void ds_vector_set(ds_vector *v, size_t index, const void *value);

void *ds_vector_get(const ds_vector *v, size_t index, void *out);

void *ds_vector_remove(ds_vector *v, size_t index, void *out);

void *ds_vector_pop(ds_vector *v, void *out);

void *ds_vector_at(ds_vector *v, size_t index);

const void *ds_vector_cat(const ds_vector *v, size_t index);

void *ds_vector_data(ds_vector *v);

const void *ds_vector_cdata(const ds_vector *v);

void *ds_vector_end(ds_vector *v);

const void *ds_vector_cend(const ds_vector *v);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API plus resize_fill, begin, and cbegin.
 * Use at file scope with a trailing semicolon. Value parameters use the
 * element type; resize zero-initializes added elements. Wrappers inherit the
 * runtime contract.
 */
#define DS_VECTOR_DEFINE(name, type)                                                               \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_vector base;                                                                            \
    } name;                                                                                        \
    static inline void name##_init(name *v) {                                                      \
        ds_vector_init(&v->base, sizeof(name##_elem));                                             \
    }                                                                                              \
    static inline void name##_free(name *v) {                                                      \
        ds_vector_free(&v->base);                                                                  \
    }                                                                                              \
    static inline void name##_clear(name *v) {                                                     \
        ds_vector_clear(&v->base);                                                                 \
    }                                                                                              \
    static inline size_t name##_len(const name *v) {                                               \
        return ds_vector_len(&v->base);                                                            \
    }                                                                                              \
    static inline size_t name##_cap(const name *v) {                                               \
        return ds_vector_cap(&v->base);                                                            \
    }                                                                                              \
    static inline bool name##_is_empty(const name *v) {                                            \
        return ds_vector_is_empty(&v->base);                                                       \
    }                                                                                              \
    static inline ds_status name##_reserve(name *v, size_t min_cap) {                              \
        return ds_vector_reserve(&v->base, min_cap);                                               \
    }                                                                                              \
    static inline ds_status name##_shrink_to_fit(name *v) {                                        \
        return ds_vector_shrink_to_fit(&v->base);                                                  \
    }                                                                                              \
    static inline ds_status name##_resize(name *v, size_t new_len) {                               \
        name##_elem zero = {0};                                                                    \
        return ds_vector_resize(&v->base, new_len, &zero);                                         \
    }                                                                                              \
    static inline ds_status name##_resize_fill(name *v, size_t new_len, name##_elem value) {       \
        return ds_vector_resize(&v->base, new_len, &value);                                        \
    }                                                                                              \
    static inline ds_status name##_push(name *v, name##_elem value) {                              \
        return ds_vector_push(&v->base, &value);                                                   \
    }                                                                                              \
    static inline void name##_set(name *v, size_t index, name##_elem value) {                      \
        ds_vector_set(&v->base, index, &value);                                                    \
    }                                                                                              \
    static inline ds_status name##_insert(name *v, size_t index, name##_elem value) {              \
        return ds_vector_insert(&v->base, index, &value);                                          \
    }                                                                                              \
    static inline name##_elem name##_get(const name *v, size_t index) {                            \
        name##_elem value;                                                                         \
        ds_vector_get(&v->base, index, &value);                                                    \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_pop(name *v) {                                                \
        name##_elem value;                                                                         \
        ds_vector_pop(&v->base, &value);                                                           \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_remove(name *v, size_t index) {                               \
        name##_elem value;                                                                         \
        ds_vector_remove(&v->base, index, &value);                                                 \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem *name##_at(name *v, size_t index) {                                  \
        return (name##_elem *)ds_vector_at(&v->base, index);                                       \
    }                                                                                              \
    static inline const name##_elem *name##_cat(const name *v, size_t index) {                     \
        return (const name##_elem *)ds_vector_cat(&v->base, index);                                \
    }                                                                                              \
    static inline name##_elem *name##_data(name *v) {                                              \
        return (name##_elem *)ds_vector_data(&v->base);                                            \
    }                                                                                              \
    static inline const name##_elem *name##_cdata(const name *v) {                                 \
        return (const name##_elem *)ds_vector_cdata(&v->base);                                     \
    }                                                                                              \
    static inline name##_elem *name##_begin(name *v) {                                             \
        return name##_data(v);                                                                     \
    }                                                                                              \
    static inline const name##_elem *name##_cbegin(const name *v) {                                \
        return name##_cdata(v);                                                                    \
    }                                                                                              \
    static inline name##_elem *name##_end(name *v) {                                               \
        return (name##_elem *)ds_vector_end(&v->base);                                             \
    }                                                                                              \
    static inline const name##_elem *name##_cend(const name *v) {                                  \
        return (const name##_elem *)ds_vector_cend(&v->base);                                      \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_VECTOR_H */
