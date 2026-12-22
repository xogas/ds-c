#ifndef DS_C_STACK_H
#define DS_C_STACK_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"
#include "vector.h"

/*
 * Runtime (type-erased) LIFO stack adapter over ds_vector.
 *
 * The stack adds no storage of its own: base is a ds_vector, and
 * allocation, element alignment, ownership, pointer invalidation, and
 * failure behavior are inherited from vector.h. The adapter exposes only
 * LIFO operations; no index, borrowed pointer, insertion, or capacity
 * control is provided.
 *
 * Elements are copied byte-for-byte and are never cleaned up. push copies
 * value (borrowed) to the top and may allocate; failure returns
 * DS_ERR_NOMEM or DS_ERR_OVERFLOW and leaves the stack unchanged. pop and
 * peek require a non-empty stack and copy the top into non-null out; pop
 * removes it and peek leaves it. Value and output pointers must not overlap
 * the stack's storage; typed handles copy through local objects.
 *
 * clear removes all elements but keeps storage. free is idempotent and
 * resets the stack. The caller owns the ds_stack object and any resources
 * referenced by its elements.
 *
 * Complexity (excluding allocator callbacks; one copied element costs
 * O(elem_size) bytes): init, free, clear, queries, peek, and pop are O(1);
 * push is amortized O(1).
 *
 * Thread safety: not thread-safe. Concurrent access to the same stack
 * requires external synchronization. Separate stacks may be used concurrently
 * only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_stack {
    /* Owned vector storage; the stack adds no separate storage. */
    ds_vector base;
} ds_stack;

/* Inits non-null s for elem_size > 0; copies alloc; nullptr = default. */
void ds_stack_init(ds_stack *s, size_t elem_size, const ds_allocator *alloc);

/* Frees storage and resets s to zero; idempotent; caller owns s. */
void ds_stack_free(ds_stack *s);

/* Sets len to 0 without freeing storage. */
void ds_stack_clear(ds_stack *s);

/* Returns the number of elements. */
size_t ds_stack_len(const ds_stack *s);

/* Returns true when s contains no elements. */
bool ds_stack_is_empty(const ds_stack *s);

/* Copies value (borrowed) to the top; may allocate; unchanged on failure. */
ds_status ds_stack_push(ds_stack *s, const void *value);

/* Removes the top into non-null out; returns out; s must be non-empty. */
void *ds_stack_pop(ds_stack *s, void *out);

/* Copies the top into non-null out; returns out; s must be non-empty. */
void *ds_stack_peek(const ds_stack *s, void *out);

/*
 * Typed stack handles.
 *
 * DS_STACK_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name         - handle type wrapping ds_stack
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * push returns ds_status; pop and peek require a non-empty stack and return
 * the top element by copy. Value parameters are converted to the element
 * type at the function call. The generated functions are static inline,
 * have internal linkage, and inherit the runtime API's ownership, lifetime,
 * failure, invalidation, complexity, and thread-safety contracts.
 */
#define DS_STACK_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_stack base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *s) {                                                      \
        ds_stack_init(&s->base, sizeof(name##_elem), nullptr);                                     \
    }                                                                                              \
    static inline void name##_init_with(name *s, const ds_allocator *alloc) {                      \
        ds_stack_init(&s->base, sizeof(name##_elem), (alloc));                                     \
    }                                                                                              \
    static inline void name##_free(name *s) {                                                      \
        ds_stack_free(&s->base);                                                                   \
    }                                                                                              \
    static inline void name##_clear(name *s) {                                                     \
        ds_stack_clear(&s->base);                                                                  \
    }                                                                                              \
    static inline size_t name##_len(const name *s) {                                               \
        return ds_stack_len(&s->base);                                                             \
    }                                                                                              \
    static inline bool name##_is_empty(const name *s) {                                            \
        return ds_stack_is_empty(&s->base);                                                        \
    }                                                                                              \
    static inline ds_status name##_push(name *s, name##_elem value) {                              \
        return ds_stack_push(&s->base, &value);                                                    \
    }                                                                                              \
    static inline name##_elem name##_pop(name *s) {                                                \
        name##_elem value;                                                                         \
        ds_stack_pop(&s->base, &value);                                                            \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_peek(const name *s) {                                         \
        name##_elem value;                                                                         \
        ds_stack_peek(&s->base, &value);                                                           \
        return value;                                                                              \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_STACK_H */
