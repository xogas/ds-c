#ifndef DS_VECTOR_H
#define DS_VECTOR_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) dynamic array storage.
 *
 * These functions work on raw element pointers and are independent of the
 * element type. Most callers should define a typed handle with
 * DS_VECTOR_DEFINE below and use its generated inline functions; the raw
 * functions remain available when the element type is chosen at runtime.
 *
 * Element type contract: a complete object type without top-level
 * qualifiers, with alignof(T) <= alignof(max_align_t). Array types are not
 * supported. The runtime functions cannot verify the element type; callers
 * must keep elem_size consistent with a supported type.
 *
 * Capacity is limited to min(SIZE_MAX / elem_size, PTRDIFF_MAX / elem_size)
 * elements, so allocation byte counts and pointer differences stay within
 * their limits. Requests beyond the limit fail with DS_ERR_OVERFLOW.
 * reserve may round capacity up: growth starts at 8 elements and doubles;
 * shrink_to_fit requests exactly len elements.
 *
 * Elements are copied byte-for-byte and are never cleaned up. Element types
 * that own resources require explicit cleanup before overwrite, removal,
 * clear, or free. ds_vector_resize with value == nullptr zero-fills raw bytes,
 * which is not a portable null pointer representation. Typed handles
 * initialize added elements with a typed zero value.
 *
 * Value and output pointers passed to these functions must not overlap the
 * vector's own storage. Typed handles copy through local objects and satisfy
 * this restriction.
 */
typedef struct ds_vector {
    /* Owned element storage; nullptr when cap == 0. */
    void *data;
    /* Number of initialized elements. */
    size_t len;
    /* Allocated capacity in elements. */
    size_t cap;
    /* Size of one element in bytes. */
    size_t elem_size;
    /* Copied allocator used for storage. */
    ds_allocator alloc;
} ds_vector;

/* Inits non-null v for elem_size > 0; copies alloc; nullptr = default. */
void ds_vector_init(ds_vector *v, size_t elem_size, const ds_allocator *alloc);

/* Frees storage and zeroes v; idempotent; caller owns v. */
void ds_vector_free(ds_vector *v);

/* Sets len to 0 without freeing storage. */
void ds_vector_clear(ds_vector *v);

/* Returns the number of elements in v. */
size_t ds_vector_len(const ds_vector *v);

/* Returns allocated capacity in elements. */
size_t ds_vector_cap(const ds_vector *v);

/* Returns true when v contains no elements. */
bool ds_vector_is_empty(const ds_vector *v);

/* Ensures cap >= min_cap, rounding up; over-limit -> DS_ERR_OVERFLOW;
 * v unchanged on failure. */
ds_status ds_vector_reserve(ds_vector *v, size_t min_cap);

/* Shrinks cap to len; status; v unchanged on failure. */
ds_status ds_vector_shrink_to_fit(ds_vector *v);

/* Resizes to new_len; fills added from value or zero bytes; fails unchanged. */
ds_status ds_vector_resize(ds_vector *v, size_t new_len, const void *value);

/* Appends a copy of value (borrowed); status; unchanged on failure. */
ds_status ds_vector_push(ds_vector *v, const void *value);

/* Inserts copy of value at index <= len; borrowed; unchanged on failure. */
ds_status ds_vector_insert(ds_vector *v, size_t index, const void *value);

/* Copies value into index < len; value borrowed; caller owns value. */
void ds_vector_set(ds_vector *v, size_t index, const void *value);

/* Copies index < len into non-null out; returns out; caller owns out. */
void *ds_vector_get(const ds_vector *v, size_t index, void *out);

/* Removes index < len into non-null out; returns out; caller owns out. */
void *ds_vector_remove(ds_vector *v, size_t index, void *out);

/* Removes last into non-null out; returns out; v must be non-empty. */
void *ds_vector_pop(ds_vector *v, void *out);

/* Returns borrowed writable pointer to index < len; until realloc/free. */
void *ds_vector_at(ds_vector *v, size_t index);

/* Returns borrowed const pointer to index < len; until mutation/free. */
const void *ds_vector_cat(const ds_vector *v, size_t index);

/* Returns borrowed writable storage or nullptr; until realloc/free. */
void *ds_vector_data(ds_vector *v);

/* Returns borrowed const storage or nullptr; until mutation/free. */
const void *ds_vector_cdata(const ds_vector *v);

/* Returns borrowed writable end pointer or nullptr; until realloc/free. */
void *ds_vector_end(ds_vector *v);

/* Returns borrowed const end pointer or nullptr; until mutation/free. */
const void *ds_vector_cend(const ds_vector *v);

/*
 * Typed vector handles.
 *
 * DS_VECTOR_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - the element type with top-level qualifiers removed
 *   name         - a handle type wrapping ds_vector
 *   name##_*     - static inline typed operations
 *
 * Generated operations:
 *   name##_init, name##_init_with, name##_free, name##_clear,
 *   name##_len, name##_cap, name##_is_empty, name##_reserve,
 *   name##_shrink_to_fit, name##_resize, name##_resize_fill,
 *   name##_push, name##_set, name##_insert, name##_get, name##_pop,
 *   name##_remove, name##_at, name##_cat, name##_data, name##_cdata,
 *   name##_begin, name##_end, name##_cbegin, name##_cend.
 *
 * name##_resize initializes added elements with a zero value of the element
 * type. Value parameters are converted to the element type at the function
 * call, so normal implicit conversions are supported. The generated
 * functions are static inline and have internal linkage.
 *
 * Example:
 *   DS_VECTOR_DEFINE(ds_int_vec, int);
 *   ds_int_vec v;
 *   ds_int_vec_init(&v);
 *   if (ds_int_vec_push(&v, 42) == DS_OK) {
 *       int x = ds_int_vec_get(&v, 0);
 *       (void)x;
 *   }
 *   ds_int_vec_free(&v);
 */
#define DS_VECTOR_DEFINE(name, type)                                                               \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_vector base;                                                                            \
    } name;                                                                                        \
    [[maybe_unused]] static inline void name##_init(name *v) {                                     \
        ds_vector_init(&v->base, sizeof(name##_elem), nullptr);                                    \
    }                                                                                              \
    [[maybe_unused]] static inline void name##_init_with(name *v, const ds_allocator *alloc) {     \
        ds_vector_init(&v->base, sizeof(name##_elem), (alloc));                                    \
    }                                                                                              \
    [[maybe_unused]] static inline void name##_free(name *v) {                                     \
        ds_vector_free(&v->base);                                                                  \
    }                                                                                              \
    [[maybe_unused]] static inline void name##_clear(name *v) {                                    \
        ds_vector_clear(&v->base);                                                                 \
    }                                                                                              \
    [[maybe_unused]] static inline size_t name##_len(const name *v) {                              \
        return ds_vector_len(&v->base);                                                            \
    }                                                                                              \
    [[maybe_unused]] static inline size_t name##_cap(const name *v) {                              \
        return ds_vector_cap(&v->base);                                                            \
    }                                                                                              \
    [[maybe_unused]] static inline bool name##_is_empty(const name *v) {                           \
        return ds_vector_is_empty(&v->base);                                                       \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_reserve(name *v, size_t min_cap) {             \
        return ds_vector_reserve(&v->base, min_cap);                                               \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_shrink_to_fit(name *v) {                       \
        return ds_vector_shrink_to_fit(&v->base);                                                  \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_resize(name *v, size_t new_len) {              \
        name##_elem zero = {0};                                                                    \
        return ds_vector_resize(&v->base, new_len, &zero);                                         \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_resize_fill(                                   \
        name *v, size_t new_len, name##_elem value                                                 \
    ) {                                                                                            \
        return ds_vector_resize(&v->base, new_len, &value);                                        \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_push(name *v, name##_elem value) {             \
        return ds_vector_push(&v->base, &value);                                                   \
    }                                                                                              \
    [[maybe_unused]] static inline void name##_set(name *v, size_t index, name##_elem value) {     \
        ds_vector_set(&v->base, index, &value);                                                    \
    }                                                                                              \
    [[maybe_unused]] static inline ds_status name##_insert(                                        \
        name *v, size_t index, name##_elem value                                                   \
    ) {                                                                                            \
        return ds_vector_insert(&v->base, index, &value);                                          \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem name##_get(const name *v, size_t index) {           \
        name##_elem value;                                                                         \
        ds_vector_get(&v->base, index, &value);                                                    \
        return value;                                                                              \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem name##_pop(name *v) {                               \
        name##_elem value;                                                                         \
        ds_vector_pop(&v->base, &value);                                                           \
        return value;                                                                              \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem name##_remove(name *v, size_t index) {              \
        name##_elem value;                                                                         \
        ds_vector_remove(&v->base, index, &value);                                                 \
        return value;                                                                              \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem *name##_at(name *v, size_t index) {                 \
        return (name##_elem *)ds_vector_at(&v->base, index);                                       \
    }                                                                                              \
    [[maybe_unused]] static inline const name##_elem *name##_cat(const name *v, size_t index) {    \
        return (const name##_elem *)ds_vector_cat(&v->base, index);                                \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem *name##_data(name *v) {                             \
        return (name##_elem *)ds_vector_data(&v->base);                                            \
    }                                                                                              \
    [[maybe_unused]] static inline const name##_elem *name##_cdata(const name *v) {                \
        return (const name##_elem *)ds_vector_cdata(&v->base);                                     \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem *name##_begin(name *v) {                            \
        return name##_data(v);                                                                     \
    }                                                                                              \
    [[maybe_unused]] static inline const name##_elem *name##_cbegin(const name *v) {               \
        return name##_cdata(v);                                                                    \
    }                                                                                              \
    [[maybe_unused]] static inline name##_elem *name##_end(name *v) {                              \
        return (name##_elem *)ds_vector_end(&v->base);                                             \
    }                                                                                              \
    [[maybe_unused]] static inline const name##_elem *name##_cend(const name *v) {                 \
        return (const name##_elem *)ds_vector_cend(&v->base);                                      \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_VECTOR_H */
