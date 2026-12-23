#ifndef DS_C_STACK_H
#define DS_C_STACK_H

#include <stddef.h>

#include "ds/vector.h"
#include "status.h"

/*
 * LIFO stack over ds_vector. Caller owns *s; s owns its backing storage.
 * Elements are copied bytewise and never cleaned up.
 *
 * Element type must be a complete, unqualified, non-array object type with
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify elem_size.
 * Allocation failure returns DS_ERR_NOMEM; over-limit pushes return
 * DS_ERR_OVERFLOW; push failures leave s unchanged. Pop and peek return false
 * on an empty stack without changing s or out. Calls are not thread-safe.
 *
 * Value and out pointers must be non-null; out receives a bytewise copy.
 * Push may invalidate pointers previously obtained from the underlying vector.
 *
 * Complexity: push amortized O(1); pop, peek, len, clear, and free O(1).
 */
typedef struct ds_stack {
    ds_vector base;
} ds_stack;

/* elem_size must be > 0. */
void ds_stack_init(ds_stack *s, size_t elem_size);

/* Idempotent; zeroes s. */
void ds_stack_free(ds_stack *s);

size_t ds_stack_len(const ds_stack *s);

ds_status ds_stack_push(ds_stack *s, const void *value);

/* Removes the top element into out; returns false when empty. */
bool ds_stack_pop(ds_stack *s, void *out);

/* Copies the top element into out without removing it; returns false when empty. */
bool ds_stack_peek(const ds_stack *s, void *out);

/* Removes all elements; capacity is retained. */
void ds_stack_clear(ds_stack *s);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API.
 * Use at file scope with a trailing semicolon. push takes the element type;
 * pop and peek write through an out pointer of the element type and return
 * false when empty. Wrappers inherit the runtime contract.
 */
#define DS_STACK_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_stack base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *s) {                                                      \
        ds_stack_init(&s->base, sizeof(name##_elem));                                              \
    }                                                                                              \
    static inline void name##_free(name *s) {                                                      \
        ds_stack_free(&s->base);                                                                   \
    }                                                                                              \
    static inline size_t name##_len(const name *s) {                                               \
        return ds_stack_len(&s->base);                                                             \
    }                                                                                              \
    static inline ds_status name##_push(name *s, name##_elem value) {                              \
        return ds_stack_push(&s->base, &value);                                                    \
    }                                                                                              \
    static inline bool name##_pop(name *s, name##_elem *out) {                                     \
        return ds_stack_pop(&s->base, out);                                                        \
    }                                                                                              \
    static inline bool name##_peek(const name *s, name##_elem *out) {                              \
        return ds_stack_peek(&s->base, out);                                                       \
    }                                                                                              \
    static inline void name##_clear(name *s) {                                                     \
        ds_stack_clear(&s->base);                                                                  \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_STACK_H */
