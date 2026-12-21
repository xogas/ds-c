#ifndef DS_C_LIST_H
#define DS_C_LIST_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) owned doubly linked list.
 *
 * Elements are copied into separately allocated nodes; each insertion
 * allocates one node through the list allocator. The list owns its nodes and
 * copies; element types that own resources require caller cleanup. The caller
 * owns the ds_list object.
 *
 * Element type contract: a complete object type without top-level qualifiers,
 * with alignof(T) <= alignof(max_align_t). Array types are not supported.
 * Runtime functions cannot verify the element type; callers must keep
 * elem_size consistent with a supported type.
 *
 * head is the first element iterator and tail is the last. ds_list_end
 * returns the end sentinel (nullptr). An empty list has head == tail == end.
 * next(end) is end; prev(end) is tail; prev(head) is end. Iterators must
 * belong to list and remain valid until their node is erased or the list is
 * cleared or freed.
 *
 * Invalidation: push_front/back and insert_before/after do not move existing
 * nodes, so existing element iterators and end stay valid. erase invalidates
 * only the erased iterator and returns the following iterator (or end).
 * clear invalidates all element iterators and frees all nodes. free
 * invalidates all iterators and resets the list. No API returns a borrowed
 * element pointer; get and pop copy into caller-owned out.
 *
 * push_front/back and insert_before/after may allocate one node. They return
 * DS_ERR_NOMEM on allocation failure and DS_ERR_OVERFLOW on length or
 * node-size overflow; the list is unchanged on failure. Value and output
 * pointers must not overlap list element storage; typed handles copy through
 * local objects. insert_before accepts end as a position (append);
 * insert_after requires a non-end position. An insertion out parameter is
 * optional and is unchanged on failure.
 *
 * Complexity (excluding allocator callbacks): init, head, tail, end, next,
 * prev, len, is_empty, push, pop, insert, erase, get, and set are O(1);
 * clear and free are O(len).
 *
 * Thread safety: not thread-safe. Concurrent access to the same list requires
 * external synchronization. Separate lists may be used concurrently only if
 * allocator callbacks and shared contexts are safe.
 */
typedef struct ds_list_node ds_list_node;
typedef ds_list_node *ds_list_iter;

typedef struct ds_list {
    ds_list_node *head;
    ds_list_node *tail;
    size_t len;
    size_t elem_size;
    ds_allocator alloc;
} ds_list;

/* Inits non-null list for elem_size > 0; copies alloc; nullptr = default. */
void ds_list_init(ds_list *list, size_t elem_size, const ds_allocator *alloc);

/* Frees all nodes and resets list; idempotent; caller owns list. */
void ds_list_free(ds_list *list);

/* Frees all nodes and leaves the list empty; element iterators are invalid. */
void ds_list_clear(ds_list *list);

/* Returns the number of elements. */
size_t ds_list_len(const ds_list *list);

/* Returns true when list contains no elements. */
bool ds_list_is_empty(const ds_list *list);

/* Returns the first element iterator, or end when empty. */
ds_list_iter ds_list_head(const ds_list *list);

/* Returns the last element iterator, or end when empty. */
ds_list_iter ds_list_tail(const ds_list *list);

/* Returns the end sentinel. */
ds_list_iter ds_list_end(const ds_list *list);

/* Returns the next iterator; next(end) is end. */
ds_list_iter ds_list_next(const ds_list *list, ds_list_iter iter);

/* Returns the previous iterator; prev(end) is tail and prev(head) is end. */
ds_list_iter ds_list_prev(const ds_list *list, ds_list_iter iter);

/* Inserts a copy at the front; allocates a node; list unchanged on failure. */
ds_status ds_list_push_front(ds_list *list, const void *value);

/* Inserts a copy at the back; allocates a node; list unchanged on failure. */
ds_status ds_list_push_back(ds_list *list, const void *value);

/* Removes the first element into non-null out; returns out; non-empty list. */
void *ds_list_pop_front(ds_list *list, void *out);

/* Removes the last element into non-null out; returns out; non-empty list. */
void *ds_list_pop_back(ds_list *list, void *out);

/* Inserts a copy before pos; pos may be end (append); out may be null and
 * receives the new iterator; allocates a node; list and out unchanged on
 * failure. */
ds_status ds_list_insert_before(
    ds_list *list, ds_list_iter pos, const void *value, ds_list_iter *out
);

/* Inserts a copy after non-end pos; out may be null and receives the new
 * iterator; allocates a node; list and out unchanged on failure. */
ds_status ds_list_insert_after(
    ds_list *list, ds_list_iter pos, const void *value, ds_list_iter *out
);

/* Removes non-end pos and frees its node; returns the following iterator or
 * end; pos is invalid after the call. */
ds_list_iter ds_list_erase(ds_list *list, ds_list_iter pos);

/* Copies the element at pos into non-null out; returns out. */
void *ds_list_get(const ds_list *list, ds_list_iter pos, void *out);

/* Copies value into the element at pos; value is borrowed. */
void ds_list_set(ds_list *list, ds_list_iter pos, const void *value);

/*
 * Typed list handles.
 *
 * DS_LIST_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name##_iter  - iterator alias for ds_list_iter
 *   name         - handle type wrapping ds_list
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * Value parameters are converted to the element type at the function call.
 * The generated functions are static inline, have internal linkage, and
 * inherit the runtime API's ownership, iterator invalidation, failure,
 * complexity, and thread-safety contracts.
 */
#define DS_LIST_DEFINE(name, type)                                                                 \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef ds_list_iter name##_iter;                                                              \
    typedef struct name {                                                                          \
        ds_list base;                                                                              \
    } name;                                                                                        \
    static inline void name##_init(name *list) {                                                   \
        ds_list_init(&list->base, sizeof(name##_elem), nullptr);                                   \
    }                                                                                              \
    static inline void name##_init_with(name *list, const ds_allocator *alloc) {                   \
        ds_list_init(&list->base, sizeof(name##_elem), (alloc));                                   \
    }                                                                                              \
    static inline void name##_free(name *list) {                                                   \
        ds_list_free(&list->base);                                                                 \
    }                                                                                              \
    static inline void name##_clear(name *list) {                                                  \
        ds_list_clear(&list->base);                                                                \
    }                                                                                              \
    static inline size_t name##_len(const name *list) {                                            \
        return ds_list_len(&list->base);                                                           \
    }                                                                                              \
    static inline bool name##_is_empty(const name *list) {                                         \
        return ds_list_is_empty(&list->base);                                                      \
    }                                                                                              \
    static inline name##_iter name##_head(const name *list) {                                      \
        return ds_list_head(&list->base);                                                          \
    }                                                                                              \
    static inline name##_iter name##_tail(const name *list) {                                      \
        return ds_list_tail(&list->base);                                                          \
    }                                                                                              \
    static inline name##_iter name##_end(const name *list) {                                       \
        return ds_list_end(&list->base);                                                           \
    }                                                                                              \
    static inline name##_iter name##_next(const name *list, name##_iter iter) {                    \
        return ds_list_next(&list->base, iter);                                                    \
    }                                                                                              \
    static inline name##_iter name##_prev(const name *list, name##_iter iter) {                    \
        return ds_list_prev(&list->base, iter);                                                    \
    }                                                                                              \
    static inline ds_status name##_push_front(name *list, name##_elem value) {                     \
        return ds_list_push_front(&list->base, &value);                                            \
    }                                                                                              \
    static inline ds_status name##_push_back(name *list, name##_elem value) {                      \
        return ds_list_push_back(&list->base, &value);                                             \
    }                                                                                              \
    static inline name##_elem name##_pop_front(name *list) {                                       \
        name##_elem value;                                                                         \
        ds_list_pop_front(&list->base, &value);                                                    \
        return value;                                                                              \
    }                                                                                              \
    static inline name##_elem name##_pop_back(name *list) {                                        \
        name##_elem value;                                                                         \
        ds_list_pop_back(&list->base, &value);                                                     \
        return value;                                                                              \
    }                                                                                              \
    static inline ds_status name##_insert_before(                                                  \
        name *list, name##_iter pos, name##_elem value, name##_iter *out                           \
    ) {                                                                                            \
        return ds_list_insert_before(&list->base, pos, &value, out);                               \
    }                                                                                              \
    static inline ds_status name##_insert_after(                                                   \
        name *list, name##_iter pos, name##_elem value, name##_iter *out                           \
    ) {                                                                                            \
        return ds_list_insert_after(&list->base, pos, &value, out);                                \
    }                                                                                              \
    static inline name##_iter name##_erase(name *list, name##_iter pos) {                          \
        return ds_list_erase(&list->base, pos);                                                    \
    }                                                                                              \
    static inline name##_elem name##_get(const name *list, name##_iter pos) {                      \
        name##_elem value;                                                                         \
        ds_list_get(&list->base, pos, &value);                                                     \
        return value;                                                                              \
    }                                                                                              \
    static inline void name##_set(name *list, name##_iter pos, name##_elem value) {                \
        ds_list_set(&list->base, pos, &value);                                                     \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_LIST_H */
