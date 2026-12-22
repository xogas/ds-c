#ifndef DS_C_SLIST_H
#define DS_C_SLIST_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Runtime (type-erased) owned singly linked list.
 *
 * Elements are copied into separately allocated nodes; each insertion
 * allocates one node through the list allocator. The list owns its nodes and
 * copies; element types that own resources require caller cleanup. The caller
 * owns the ds_slist object.
 *
 * Element type contract: a complete object type without top-level qualifiers,
 * with alignof(T) <= alignof(max_align_t). Array types are not supported.
 * Runtime functions cannot verify the element type; callers must keep
 * elem_size consistent with a supported type.
 *
 * head is the first element iterator and tail is the last. ds_slist_end
 * returns the end sentinel (nullptr). An empty list has head == tail == end.
 * next(end) is end. Iterators move forward only; there is no reverse
 * traversal.
 *
 * Invalidation: push_front, push_back, and insert_after do not move existing
 * nodes, so existing element iterators and end stay valid. pop_front
 * invalidates only the removed head iterator; erase_after invalidates only
 * the removed successor iterator and returns the following iterator or end.
 * clear invalidates all element iterators and frees all nodes. free
 * invalidates all iterators and resets the list. No API returns a borrowed
 * element pointer; get and pop_front copy into caller-owned out.
 *
 * push_front, push_back, and insert_after may allocate one node. They return
 * DS_ERR_NOMEM on allocation failure and DS_ERR_OVERFLOW on length or
 * node-size overflow; the list is unchanged on failure. insert_after requires
 * a non-end pos and accepts an optional out iterator, which is unchanged on
 * failure. pop_front requires a non-empty list. erase_after requires a non-end
 * pos with a successor and frees only that successor. Value and output
 * pointers must not overlap list element storage; typed handles copy through
 * local objects.
 *
 * Complexity (excluding allocator callbacks): init, head, tail, end, next,
 * len, is_empty, push_front, push_back, pop_front, insert_after, erase_after,
 * get, and set are O(1); clear and free are O(len).
 *
 * Thread safety: not thread-safe. Concurrent access to the same list requires
 * external synchronization. Separate lists may be used concurrently only if
 * allocator callbacks and shared contexts are safe.
 */
typedef struct ds_slist_node ds_slist_node;
typedef ds_slist_node *ds_slist_iter;

typedef struct ds_slist {
    ds_slist_node *head;
    ds_slist_node *tail;
    size_t len;
    size_t elem_size;
    ds_allocator alloc;
} ds_slist;

/* Inits non-null list for elem_size > 0; copies alloc; nullptr = default. */
void ds_slist_init(ds_slist *list, size_t elem_size, const ds_allocator *alloc);

/* Frees all nodes and resets list; idempotent; caller owns list. */
void ds_slist_free(ds_slist *list);

/* Frees all nodes and leaves the list empty; element iterators are invalid. */
void ds_slist_clear(ds_slist *list);

/* Returns the number of elements. */
size_t ds_slist_len(const ds_slist *list);

/* Returns true when list contains no elements. */
bool ds_slist_is_empty(const ds_slist *list);

/* Returns the first element iterator, or end when empty. */
ds_slist_iter ds_slist_head(const ds_slist *list);

/* Returns the last element iterator, or end when empty. */
ds_slist_iter ds_slist_tail(const ds_slist *list);

/* Returns the end sentinel. */
ds_slist_iter ds_slist_end(const ds_slist *list);

/* Returns the next iterator; next(end) is end. */
ds_slist_iter ds_slist_next(const ds_slist *list, ds_slist_iter iter);

/* Inserts a copy at the front; allocates a node; list unchanged on failure. */
ds_status ds_slist_push_front(ds_slist *list, const void *value);

/* Inserts a copy at the back; allocates a node; list unchanged on failure. */
ds_status ds_slist_push_back(ds_slist *list, const void *value);

/* Removes the first element into non-null out; returns out; non-empty list. */
void *ds_slist_pop_front(ds_slist *list, void *out);

/* Inserts a copy after non-end pos; out may be null and receives the new
 * iterator; allocates a node; list and out unchanged on failure. */
ds_status ds_slist_insert_after(
    ds_slist *list, ds_slist_iter pos, const void *value, ds_slist_iter *out
);

/* Removes the successor of pos and frees its node; returns the following
 * iterator or end; pos must be non-end and have a successor. */
ds_slist_iter ds_slist_erase_after(ds_slist *list, ds_slist_iter pos);

/* Copies the element at pos into non-null out; returns out. */
void *ds_slist_get(const ds_slist *list, ds_slist_iter pos, void *out);

/* Copies value into the element at pos; value is borrowed. */
void ds_slist_set(ds_slist *list, ds_slist_iter pos, const void *value);

/*
 * Typed slist handles.
 *
 * DS_SLIST_DEFINE(name, type) must appear at file scope and be followed by
 * a semicolon. It defines:
 *
 *   name##_elem  - element type with top-level qualifiers removed
 *   name##_iter  - iterator alias for ds_slist_iter
 *   name         - handle type wrapping ds_slist
 *   name##_*     - static inline typed operations
 *
 * Generated operations mirror the runtime API names and add init_with.
 * Value parameters are converted to the element type at the function call.
 * The generated functions are static inline, have internal linkage, and
 * inherit the runtime API's ownership, iterator invalidation, failure,
 * complexity, and thread-safety contracts.
 */
#define DS_SLIST_DEFINE(name, type)                                                                \
    typedef typeof_unqual(type) name##_elem;                                                       \
    typedef ds_slist_iter name##_iter;                                                             \
    typedef struct name {                                                                          \
        ds_slist base;                                                                             \
    } name;                                                                                        \
    static inline void name##_init(name *list) {                                                   \
        ds_slist_init(&list->base, sizeof(name##_elem), nullptr);                                  \
    }                                                                                              \
    static inline void name##_init_with(name *list, const ds_allocator *alloc) {                   \
        ds_slist_init(&list->base, sizeof(name##_elem), (alloc));                                  \
    }                                                                                              \
    static inline void name##_free(name *list) {                                                   \
        ds_slist_free(&list->base);                                                                \
    }                                                                                              \
    static inline void name##_clear(name *list) {                                                  \
        ds_slist_clear(&list->base);                                                               \
    }                                                                                              \
    static inline size_t name##_len(const name *list) {                                            \
        return ds_slist_len(&list->base);                                                          \
    }                                                                                              \
    static inline bool name##_is_empty(const name *list) {                                         \
        return ds_slist_is_empty(&list->base);                                                     \
    }                                                                                              \
    static inline name##_iter name##_head(const name *list) {                                      \
        return ds_slist_head(&list->base);                                                         \
    }                                                                                              \
    static inline name##_iter name##_tail(const name *list) {                                      \
        return ds_slist_tail(&list->base);                                                         \
    }                                                                                              \
    static inline name##_iter name##_end(const name *list) {                                       \
        return ds_slist_end(&list->base);                                                          \
    }                                                                                              \
    static inline name##_iter name##_next(const name *list, name##_iter iter) {                    \
        return ds_slist_next(&list->base, iter);                                                   \
    }                                                                                              \
    static inline ds_status name##_push_front(name *list, name##_elem value) {                     \
        return ds_slist_push_front(&list->base, &value);                                           \
    }                                                                                              \
    static inline ds_status name##_push_back(name *list, name##_elem value) {                      \
        return ds_slist_push_back(&list->base, &value);                                            \
    }                                                                                              \
    static inline name##_elem name##_pop_front(name *list) {                                       \
        name##_elem value;                                                                         \
        ds_slist_pop_front(&list->base, &value);                                                   \
        return value;                                                                              \
    }                                                                                              \
    static inline ds_status name##_insert_after(                                                   \
        name *list, name##_iter pos, name##_elem value, name##_iter *out                           \
    ) {                                                                                            \
        return ds_slist_insert_after(&list->base, pos, &value, out);                               \
    }                                                                                              \
    static inline name##_iter name##_erase_after(name *list, name##_iter pos) {                    \
        return ds_slist_erase_after(&list->base, pos);                                             \
    }                                                                                              \
    static inline name##_elem name##_get(const name *list, name##_iter pos) {                      \
        name##_elem value;                                                                         \
        ds_slist_get(&list->base, pos, &value);                                                    \
        return value;                                                                              \
    }                                                                                              \
    static inline void name##_set(name *list, name##_iter pos, name##_elem value) {                \
        ds_slist_set(&list->base, pos, &value);                                                    \
    }                                                                                              \
    static_assert(                                                                                 \
        alignof(name##_elem) <= alignof(max_align_t), "element type alignment exceeds max_align_t" \
    )

#endif /* DS_C_SLIST_H */
