#ifndef DS_C_LIST_H
#define DS_C_LIST_H

#include <stddef.h>

#include "ds/intrusive_list.h"
#include "status.h"

/*
 * Type-erased non-intrusive doubly linked list implemented over ds_intrusive_list.
 * Caller owns *list; list owns every node and copies elements bytewise.
 * Elements are never cleaned up.
 *
 * elem_size must be > 0. Element type must be a complete, unqualified,
 * non-array object type with alignof(T) <= alignof(max_align_t); runtime calls
 * cannot verify elem_size.
 *
 * push_front and push_back allocate a node and copy value into it. Allocation
 * failure returns DS_ERR_NOMEM; node-size overflow returns DS_ERR_OVERFLOW;
 * failures leave list unchanged. pop_front, pop_back, peek_front, and
 * peek_back return false on an empty list without changing list or out.
 * clear frees all nodes and keeps elem_size and the initialized list state.
 * free is idempotent and zeroes list; init must be called again before reuse.
 *
 * value and out pointers must be non-null. Calls are not thread-safe.
 *
 * Complexity: init, len, push_front, push_back, pop_front, pop_back,
 * peek_front, and peek_back are O(1); clear and free are O(len).
 */
typedef struct ds_list {
    ds_intrusive_list base;
    size_t elem_size;
    size_t node_bytes;
} ds_list;

/* elem_size must be > 0. */
void ds_list_init(ds_list *list, size_t elem_size);

/* Frees all nodes and zeroes list; idempotent. */
void ds_list_free(ds_list *list);

size_t ds_list_len(const ds_list *list);

/* Adds a new front node holding a copy of value; grows only by allocation. */
ds_status ds_list_push_front(ds_list *list, const void *value);

/* Adds a new back node holding a copy of value; grows only by allocation. */
ds_status ds_list_push_back(ds_list *list, const void *value);

/* Copies the front element to out and frees its node; returns false when empty. */
bool ds_list_pop_front(ds_list *list, void *out);

/* Copies the back element to out and frees its node; returns false when empty. */
bool ds_list_pop_back(ds_list *list, void *out);

/* Copies the front element to out without removing it; returns false when empty. */
bool ds_list_peek_front(const ds_list *list, void *out);

/* Copies the back element to out without removing it; returns false when empty. */
bool ds_list_peek_back(const ds_list *list, void *out);

/* Frees all nodes; elem_size and the initialized list state are retained. */
void ds_list_clear(ds_list *list);

/*
 * Defines name (handle), name##_elem (element type), and static inline typed
 * wrappers mirroring the runtime API.
 * Use at file scope with a trailing semicolon. push functions take the element
 * type; pop and peek functions write through an out pointer of the element
 * type and return false when empty. Wrappers inherit the runtime contract.
 */
#define DS_LIST_DEFINE(name, type)                                                                 \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef struct name {                                                                          \
        ds_list base;                                                                              \
    } name;                                                                                        \
    static inline void name##_init(name *list) {                                                   \
        ds_list_init(&list->base, sizeof(name##_elem));                                            \
    }                                                                                              \
    static inline void name##_free(name *list) {                                                   \
        ds_list_free(&list->base);                                                                 \
    }                                                                                              \
    static inline size_t name##_len(const name *list) {                                            \
        return ds_list_len(&list->base);                                                           \
    }                                                                                              \
    static inline ds_status name##_push_front(name *list, name##_elem value) {                     \
        return ds_list_push_front(&list->base, &value);                                            \
    }                                                                                              \
    static inline ds_status name##_push_back(name *list, name##_elem value) {                      \
        return ds_list_push_back(&list->base, &value);                                             \
    }                                                                                              \
    static inline bool name##_pop_front(name *list, name##_elem *out) {                            \
        return ds_list_pop_front(&list->base, out);                                                \
    }                                                                                              \
    static inline bool name##_pop_back(name *list, name##_elem *out) {                             \
        return ds_list_pop_back(&list->base, out);                                                 \
    }                                                                                              \
    static inline bool name##_peek_front(const name *list, name##_elem *out) {                     \
        return ds_list_peek_front(&list->base, out);                                               \
    }                                                                                              \
    static inline bool name##_peek_back(const name *list, name##_elem *out) {                      \
        return ds_list_peek_back(&list->base, out);                                                \
    }                                                                                              \
    static inline void name##_clear(name *list) {                                                  \
        ds_list_clear(&list->base);                                                                \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_LIST_H */
