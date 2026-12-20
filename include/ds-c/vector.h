#ifndef DS_VECTOR_H
#define DS_VECTOR_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) dynamic array storage.
 *
 * These functions work on raw element pointers and are independent of the
 * element type. Most callers should use the DS_VECTOR_* macros below, which
 * are thin wrappers that supply sizeof(T) and value conversions.
 *
 * Elements are copied byte-for-byte and are never cleaned up. Element types
 * that own resources require explicit cleanup before overwrite, removal,
 * clear, or free. Zero-fill writes all-zero bytes, which is not a portable
 * representation of a null pointer.
 *
 * Value and output pointers passed to these functions must not overlap the
 * vector's own storage. The type-safe macros copy value arguments through
 * temporaries and therefore satisfy this restriction.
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

/* Ensures cap >= min_cap; status; v unchanged on failure. */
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
 * Thin type-safe wrappers.
 *
 * Only operations that need the element type or a value pointer are macros;
 * all allocation, growth, and memory movement live in the core functions.
 *
 * Conventions:
 *   - `type` is a complete element type without top-level qualifiers;
 *     function pointer types are supported directly.
 *   - `val` is a scalar, struct, union, or pointer expression. Array values
 *     are not supported because a compound literal cannot initialize an
 *     array-typed struct member; wrap arrays in a struct or use the runtime
 *     API with an explicit pointer instead.
 *   - Operations that allocate return ds_status and leave the vector
 *     unchanged on failure. Other operations assert bounds in the core.
 *   - `DS_VECTOR_GET`, `DS_VECTOR_POP`, and `DS_VECTOR_REMOVE` return the
 *     element by value.
 *
 * Example:
 *   ds_vector v;
 *   DS_VECTOR_INIT(&v, int);
 *   if (DS_VECTOR_PUSH(&v, 42) == DS_OK) {
 *       int x = DS_VECTOR_GET(&v, int, 0);
 *       (void)x;
 *   }
 *   DS_VECTOR_FREE(&v);
 */

/* Internal helper: returns type with top-level qualifiers removed. */
#define DS_VECTOR_TYPE(type) typeof_unqual((type){0})

/* Internal helper: casts a pointer to a pointer of type. */
#define DS_VECTOR_PTR(type, ptr) ((DS_VECTOR_TYPE(type) *)(ptr))

/* Internal helper: casts a pointer to a pointer to const type. */
#define DS_VECTOR_CPTR(type, ptr) ((const DS_VECTOR_TYPE(type) *)(ptr))

/* Internal helper: returns address of a temporary copy of val. */
#define DS_VECTOR_VALUE_PTR(val)                                                             \
    (&((struct { typeof_unqual((val)) ds_vector_tmp_value; }){.ds_vector_tmp_value = (val)}) \
          .ds_vector_tmp_value)

/* Inits v for type; uses default allocator; no allocation. */
#define DS_VECTOR_INIT(v, type) (ds_vector_init((v), sizeof(type), nullptr))

/* Inits v for type; copies alloc; nullptr = default; no allocation. */
#define DS_VECTOR_INIT_WITH(v, type, alloc) (ds_vector_init((v), sizeof(type), (alloc)))

/* Frees storage and zeroes v; idempotent; caller owns v. */
#define DS_VECTOR_FREE(v) (ds_vector_free((v)))

/* Sets len to 0 without freeing storage. */
#define DS_VECTOR_CLEAR(v) (ds_vector_clear((v)))

/* Returns the number of elements in v. */
#define DS_VECTOR_LEN(v) (ds_vector_len((v)))

/* Returns allocated capacity in elements. */
#define DS_VECTOR_CAP(v) (ds_vector_cap((v)))

/* Returns true when v contains no elements. */
#define DS_VECTOR_IS_EMPTY(v) (ds_vector_is_empty((v)))

/* Ensures cap >= min_cap; status; v unchanged on failure. */
#define DS_VECTOR_RESERVE(v, min_cap) (ds_vector_reserve((v), (min_cap)))

/* Shrinks cap to len; status; v unchanged on failure. */
#define DS_VECTOR_SHRINK_TO_FIT(v) (ds_vector_shrink_to_fit((v)))

/* Resizes to new_len, zero-filling added; unchanged on failure. */
#define DS_VECTOR_RESIZE(v, new_len) (ds_vector_resize((v), (new_len), nullptr))

/* Resizes to new_len, filling added with val; unchanged on failure. */
#define DS_VECTOR_RESIZE_FILL(v, new_len, val) \
    (ds_vector_resize((v), (new_len), DS_VECTOR_VALUE_PTR(val)))

/* Appends a copy of val; val borrowed; status; unchanged on failure. */
#define DS_VECTOR_PUSH(v, val) (ds_vector_push((v), DS_VECTOR_VALUE_PTR(val)))

/* Copies val into index < len; val borrowed; caller keeps ownership. */
#define DS_VECTOR_SET(v, index, val) (ds_vector_set((v), (index), DS_VECTOR_VALUE_PTR(val)))

/* Inserts copy of val at index <= len; status; unchanged on failure. */
#define DS_VECTOR_INSERT(v, index, val) (ds_vector_insert((v), (index), DS_VECTOR_VALUE_PTR(val)))

/* Returns copy of element at index < len; caller owns the copy. */
#define DS_VECTOR_GET(v, type, index) \
    (*(DS_VECTOR_PTR(type, ds_vector_get((v), (index), &(type){0}))))

/* Removes and returns last element by value; v must be non-empty. */
#define DS_VECTOR_POP(v, type) (*(DS_VECTOR_PTR(type, ds_vector_pop((v), &(type){0}))))

/* Removes and returns element at index < len; caller owns copy. */
#define DS_VECTOR_REMOVE(v, type, index) \
    (*(DS_VECTOR_PTR(type, ds_vector_remove((v), (index), &(type){0}))))

/* Yields writable lvalue for index < len; until realloc/free. */
#define DS_VECTOR_AT(v, type, index) (*(DS_VECTOR_PTR(type, ds_vector_at((v), (index)))))

/* Yields const lvalue for index < len; until mutation/free. */
#define DS_VECTOR_CAT(v, type, index) (*(DS_VECTOR_CPTR(type, ds_vector_cat((v), (index)))))

/* Returns borrowed writable storage or nullptr; until realloc/free. */
#define DS_VECTOR_DATA(v, type) (DS_VECTOR_PTR(type, ds_vector_data((v))))

/* Returns borrowed const storage or nullptr; until mutation/free. */
#define DS_VECTOR_CDATA(v, type) (DS_VECTOR_CPTR(type, ds_vector_cdata((v))))

/* Returns borrowed writable first-element pointer or nullptr. */
#define DS_VECTOR_BEGIN(v, type) (DS_VECTOR_DATA((v), type))

/* Returns borrowed writable end pointer or nullptr; until realloc/free. */
#define DS_VECTOR_END(v, type) (DS_VECTOR_PTR(type, ds_vector_end((v))))

/* Returns borrowed const first-element pointer or nullptr. */
#define DS_VECTOR_CBEGIN(v, type) (DS_VECTOR_CDATA((v), type))

/* Returns borrowed const end pointer or nullptr; until mutation/free. */
#define DS_VECTOR_CEND(v, type) (DS_VECTOR_CPTR(type, ds_vector_cend((v))))

#endif /* DS_VECTOR_H */
