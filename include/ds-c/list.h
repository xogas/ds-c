#ifndef DS_C_LIST_H
#define DS_C_LIST_H

#include <stddef.h>

#include "intrusive_list.h"
#include "status.h"

/*
 * Type-erased non-intrusive doubly linked list. Caller owns the list; the list
 * owns copies of its elements. Elements are never cleaned up.
 *
 * elem_size must be > 0. Element type must be a complete, unqualified,
 * non-array object type with alignof(T) <= alignof(max_align_t).
 *
 * push_front and push_back copy value into the list and return DS_OK,
 * DS_ERR_NOMEM, or DS_ERR_OVERFLOW; failures leave the list unchanged.
 * pop_front, pop_back, peek_front, and peek_back return false on an empty
 * list without changing the list or out. clear removes all elements and keeps
 * the list initialized and reusable. free removes all elements and zeroes the
 * list; it is idempotent, and init must be called again before reuse.
 * value and out must be non-null. Calls are not thread-safe.
 *
 * All operations except clear and free are O(1); clear and free are O(len).
 */
struct ds_list {
    struct ds_intrusive_list base;
    size_t elem_size;
    size_t payload_offset;
    size_t node_bytes;
};

void ds_list_init(struct ds_list *list, size_t elem_size);

void ds_list_free(struct ds_list *list);

size_t ds_list_len(const struct ds_list *list);

enum ds_status ds_list_push_front(struct ds_list *list, const void *value);

enum ds_status ds_list_push_back(struct ds_list *list, const void *value);

bool ds_list_pop_front(struct ds_list *list, void *out);

bool ds_list_pop_back(struct ds_list *list, void *out);

bool ds_list_peek_front(const struct ds_list *list, void *out);

bool ds_list_peek_back(const struct ds_list *list, void *out);

void ds_list_clear(struct ds_list *list);

/*
 * Defines struct name and name##_elem with inline typed wrappers mirroring the
 * runtime API. Use at file scope with a trailing semicolon.
 */
#define DS_LIST_DEFINE(name, type)                                                         \
    typedef typeof_unqual(type) name##_elem;                                               \
    struct name {                                                                          \
        struct ds_list base;                                                               \
    };                                                                                     \
    static inline void name##_init(struct name *list) {                                    \
        ds_list_init(&list->base, sizeof(name##_elem));                                    \
    }                                                                                      \
    static inline void name##_free(struct name *list) {                                    \
        ds_list_free(&list->base);                                                         \
    }                                                                                      \
    static inline size_t name##_len(const struct name *list) {                             \
        return ds_list_len(&list->base);                                                   \
    }                                                                                      \
    static inline enum ds_status name##_push_front(struct name *list, name##_elem value) { \
        return ds_list_push_front(&list->base, &value);                                    \
    }                                                                                      \
    static inline enum ds_status name##_push_back(struct name *list, name##_elem value) {  \
        return ds_list_push_back(&list->base, &value);                                     \
    }                                                                                      \
    static inline bool name##_pop_front(struct name *list, name##_elem *out) {             \
        return ds_list_pop_front(&list->base, out);                                        \
    }                                                                                      \
    static inline bool name##_pop_back(struct name *list, name##_elem *out) {              \
        return ds_list_pop_back(&list->base, out);                                         \
    }                                                                                      \
    static inline bool name##_peek_front(const struct name *list, name##_elem *out) {      \
        return ds_list_peek_front(&list->base, out);                                       \
    }                                                                                      \
    static inline bool name##_peek_back(const struct name *list, name##_elem *out) {       \
        return ds_list_peek_back(&list->base, out);                                        \
    }                                                                                      \
    static inline void name##_clear(struct name *list) {                                   \
        ds_list_clear(&list->base);                                                        \
    }                                                                                      \
    static_assert(alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t")

#endif /* DS_C_LIST_H */
