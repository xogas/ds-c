#ifndef DS_C_SKIP_LIST_H
#define DS_C_SKIP_LIST_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

typedef int (*ds_skip_list_compare_fn)(const void *lhs, const void *rhs, void *ctx);
typedef bool (*ds_skip_list_visit_fn)(const void *key, const void *value, void *ctx);

enum {
    DS_SKIP_LIST_MAX_LEVEL = 32,
};

struct ds_skip_list_node;

/*
 * Runtime byte-oriented ordered map implemented as a skip list.
 *
 * Caller owns *list; the list owns one node allocation per entry. Keys and
 * values are copied inline. Resources referenced by those bytes remain
 * caller-owned. No borrowed pointers or iterators are exposed.
 *
 * key_size must be > 0; value_size may be 0. Key and value types must have
 * alignof(T) <= alignof(max_align_t); runtime calls cannot verify sizes. When
 * value_size is 0, value and out_value pointers may be null.
 *
 * compare must be non-null and receive the same ctx passed to init. It returns
 * negative, zero, or positive as lhs orders below, equal to, or above rhs.
 * Equal keys produce zero; insert replaces the value of an equal key. ctx must
 * outlive the list and remain stable. compare must not modify the list or
 * retain key pointers.
 *
 * Levels use an internal fixed-seed pseudo-random source, have a geometric
 * distribution, and are capped at DS_SKIP_LIST_MAX_LEVEL. insert adds or
 * replaces an entry; inserted may be null. find copies the value and returns
 * true, or returns false without changing out_value when absent. erase removes
 * a key and frees its node.
 *
 * for_each calls visit for each record in ascending key order.
 * for_each_range visits records with lower <= key < upper; lower and upper are
 * optional and null means unbounded. visit returns true to continue or false to
 * stop. Both traversal functions return true when traversal completed and
 * false when visit stopped it. key and value pointers are valid only during the
 * callback; visit must not modify the list or retain pointers. value is null
 * when value_size is 0.
 *
 * insert allocates one node. Storage uses malloc and free directly. insert
 * returns DS_ERR_OVERFLOW when the key count or node layout would overflow, and
 * DS_ERR_NOMEM when allocation fails; failures leave list and inserted
 * unchanged. init computes node layout; if layout arithmetic overflows, insert
 * returns DS_ERR_OVERFLOW. clear frees all nodes and keeps configuration. free
 * is idempotent.
 *
 * Complexity excluding compare and visit calls: expected O(log len) for find,
 * insert, and erase, with O(len) worst case; traversal is O(visited + log len);
 * init, len, and is_empty are O(1); clear and free are O(len). The list is not
 * thread-safe.
 */
typedef struct ds_skip_list {
    struct ds_skip_list_node *head[DS_SKIP_LIST_MAX_LEVEL];
    size_t len;
    size_t key_size;
    size_t value_size;
    size_t key_offset;
    size_t value_offset;
    size_t forward_offset;
    ds_skip_list_compare_fn compare;
    void *ctx;
    uint64_t rng_state;
} ds_skip_list;

/* Init for key_size > 0, value_size >= 0, and a non-null compare callback. */
void ds_skip_list_init(
    ds_skip_list *list, size_t key_size, size_t value_size, ds_skip_list_compare_fn compare, void *ctx
);

/* Frees all nodes and zeroes list; idempotent. */
void ds_skip_list_free(ds_skip_list *list);

/* Frees all nodes, retaining key_size, value_size, compare, and ctx. */
void ds_skip_list_clear(ds_skip_list *list);

size_t ds_skip_list_len(const ds_skip_list *list);

bool ds_skip_list_is_empty(const ds_skip_list *list);

ds_status ds_skip_list_insert(ds_skip_list *list, const void *key, const void *value, bool *inserted);

bool ds_skip_list_find(const ds_skip_list *list, const void *key, void *out_value);

bool ds_skip_list_erase(ds_skip_list *list, const void *key);

bool ds_skip_list_for_each(const ds_skip_list *list, ds_skip_list_visit_fn visit, void *ctx);

bool ds_skip_list_for_each_range(
    const ds_skip_list *list, const void *lower, const void *upper, ds_skip_list_visit_fn visit, void *ctx
);

#endif /* DS_C_SKIP_LIST_H */
