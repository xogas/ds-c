#ifndef DS_C_VECTOR_H
#define DS_C_VECTOR_H

#include <stddef.h>

#include "status.h"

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
 * (<= len); out must be non-null. Pointers returned by data and cdata are
 * invalidated by reallocation or free.
 *
 * Complexity: push amortized O(1); insert/remove O(len - index);
 * reserve/shrink_to_fit/growing resize O(cap); the rest O(1). Typed handle
 * resize zero-initializes added elements; runtime resize with value ==
 * nullptr zero-fills added bytes.
 */
struct ds_vector {
    /* Owned by vector; nullptr when cap == 0. */
    void *data;
    size_t len;
    size_t cap;
    size_t elem_size;
};

/* elem_size must be > 0. */
void ds_vector_init(struct ds_vector *v, size_t elem_size);

/* Idempotent; zeroes v. */
void ds_vector_free(struct ds_vector *v);

size_t ds_vector_len(const struct ds_vector *v);

size_t ds_vector_cap(const struct ds_vector *v);

/* Rounds capacity up. */
enum ds_status ds_vector_reserve(struct ds_vector *v, size_t min_cap);

enum ds_status ds_vector_shrink_to_fit(struct ds_vector *v);

enum ds_status ds_vector_resize(struct ds_vector *v, size_t new_len, const void *value);

enum ds_status ds_vector_push(struct ds_vector *v, const void *value);

enum ds_status ds_vector_insert(struct ds_vector *v, size_t index, const void *value);

void ds_vector_set(struct ds_vector *v, size_t index, const void *value);

void *ds_vector_get(const struct ds_vector *v, size_t index, void *out);

void *ds_vector_remove(struct ds_vector *v, size_t index, void *out);

void *ds_vector_data(struct ds_vector *v);

const void *ds_vector_cdata(const struct ds_vector *v);

/*
 * Defines struct name (handle), name##_elem (element type), and static inline
 * typed wrappers mirroring the runtime API plus resize_fill. Use at file scope
 * with a trailing semicolon. Value parameters use the element type; resize
 * zero-initializes added elements. Wrappers inherit the runtime contract.
 */
#define DS_VECTOR_DEFINE(name, type)                                                                     \
    typedef typeof_unqual(type) name##_elem;                                                             \
    struct name {                                                                                        \
        struct ds_vector base;                                                                           \
    };                                                                                                   \
    static inline void name##_init(struct name *v) {                                                     \
        ds_vector_init(&v->base, sizeof(name##_elem));                                                   \
    }                                                                                                    \
    static inline void name##_free(struct name *v) {                                                     \
        ds_vector_free(&v->base);                                                                        \
    }                                                                                                    \
    static inline size_t name##_len(const struct name *v) {                                              \
        return ds_vector_len(&v->base);                                                                  \
    }                                                                                                    \
    static inline size_t name##_cap(const struct name *v) {                                              \
        return ds_vector_cap(&v->base);                                                                  \
    }                                                                                                    \
    static inline enum ds_status name##_reserve(struct name *v, size_t min_cap) {                        \
        return ds_vector_reserve(&v->base, min_cap);                                                     \
    }                                                                                                    \
    static inline enum ds_status name##_shrink_to_fit(struct name *v) {                                  \
        return ds_vector_shrink_to_fit(&v->base);                                                        \
    }                                                                                                    \
    static inline enum ds_status name##_resize(struct name *v, size_t new_len) {                         \
        name##_elem zero = { 0 };                                                                        \
        return ds_vector_resize(&v->base, new_len, &zero);                                               \
    }                                                                                                    \
    static inline enum ds_status name##_resize_fill(struct name *v, size_t new_len, name##_elem value) { \
        return ds_vector_resize(&v->base, new_len, &value);                                              \
    }                                                                                                    \
    static inline enum ds_status name##_push(struct name *v, name##_elem value) {                        \
        return ds_vector_push(&v->base, &value);                                                         \
    }                                                                                                    \
    static inline void name##_set(struct name *v, size_t index, name##_elem value) {                     \
        ds_vector_set(&v->base, index, &value);                                                          \
    }                                                                                                    \
    static inline enum ds_status name##_insert(struct name *v, size_t index, name##_elem value) {        \
        return ds_vector_insert(&v->base, index, &value);                                                \
    }                                                                                                    \
    static inline name##_elem name##_get(const struct name *v, size_t index) {                           \
        name##_elem value;                                                                               \
        ds_vector_get(&v->base, index, &value);                                                          \
        return value;                                                                                    \
    }                                                                                                    \
    static inline name##_elem name##_remove(struct name *v, size_t index) {                              \
        name##_elem value;                                                                               \
        ds_vector_remove(&v->base, index, &value);                                                       \
        return value;                                                                                    \
    }                                                                                                    \
    static inline name##_elem *name##_data(struct name *v) {                                             \
        return (name##_elem *)ds_vector_data(&v->base);                                                  \
    }                                                                                                    \
    static inline const name##_elem *name##_cdata(const struct name *v) {                                \
        return (const name##_elem *)ds_vector_cdata(&v->base);                                           \
    }                                                                                                    \
    static_assert(alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t")

#endif /* DS_C_VECTOR_H */
