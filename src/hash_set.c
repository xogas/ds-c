#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/hash_set.h"
#include "ds-c/status.h"

enum {
    HASH_SET_INITIAL_BUCKETS = 8,
};

struct ds_hash_set_node {
    struct ds_hash_set_node *next;
    size_t hash;
    /* Forces the following key to a max_align_t boundary. */
    max_align_t alignment;
};

static_assert(
    sizeof(struct ds_hash_set_node) % alignof(max_align_t) == 0,
    "hash set node key must be max_align_t aligned"
);

static unsigned char *hash_set_node_key(struct ds_hash_set_node *node) {
    return (unsigned char *)node + sizeof(*node);
}

static const unsigned char *hash_set_node_ckey(const struct ds_hash_set_node *node) {
    return (const unsigned char *)node + sizeof(*node);
}

static ds_status hash_set_next_buckets(const ds_hash_set *set, size_t needed, size_t *out) {
    size_t max_buckets = ds_capacity_limit(sizeof(*set->buckets));
    if (needed > max_buckets) {
        return DS_ERR_OVERFLOW;
    }

    size_t count = set->bucket_count == 0 ? HASH_SET_INITIAL_BUCKETS : set->bucket_count;
    if (count > max_buckets) {
        count = max_buckets;
    }
    while (count < needed) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(count, 2, &doubled) || doubled > max_buckets) {
            count = needed;
            break;
        }
        count = doubled;
    }
    *out = count;
    return DS_OK;
}

static ds_status hash_set_rehash_to(ds_hash_set *set, size_t bucket_count) {
    assert(bucket_count > 0);
    if (bucket_count > ds_capacity_limit(sizeof(*set->buckets))) {
        return DS_ERR_OVERFLOW;
    }

    size_t bytes = 0;
    if (!ds_checked_size_mul(bucket_count, sizeof(*set->buckets), &bytes)) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_hash_set_node **new_buckets = set->alloc.alloc(set->alloc.ctx, bytes);
    if (new_buckets == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < bucket_count; i++) {
        new_buckets[i] = nullptr;
    }

    for (size_t i = 0; i < set->bucket_count; i++) {
        struct ds_hash_set_node *node = set->buckets[i];
        while (node != nullptr) {
            struct ds_hash_set_node *next = node->next;
            size_t index = node->hash % bucket_count;
            node->next = new_buckets[index];
            new_buckets[index] = node;
            node = next;
        }
    }

    if (set->buckets != nullptr) {
        size_t old_bytes = set->bucket_count * sizeof(*set->buckets);
        set->alloc.free(set->alloc.ctx, set->buckets, old_bytes);
    }
    set->buckets = new_buckets;
    set->bucket_count = bucket_count;
    return DS_OK;
}

static struct ds_hash_set_node *hash_set_lookup(
    const ds_hash_set *set, const void *key, size_t hash
) {
    if (set->bucket_count == 0) {
        return nullptr;
    }
    struct ds_hash_set_node *node = set->buckets[hash % set->bucket_count];
    while (node != nullptr) {
        if (node->hash == hash && set->equal(hash_set_node_ckey(node), key, set->ctx)) {
            return node;
        }
        node = node->next;
    }
    return nullptr;
}

static ds_status hash_set_new_node(
    ds_hash_set *set, const void *key, size_t hash, struct ds_hash_set_node **out
) {
    if (set->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_hash_set_node *node = set->alloc.alloc(set->alloc.ctx, set->node_bytes);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }
    node->next = nullptr;
    node->hash = hash;
    memcpy(hash_set_node_key(node), key, set->key_size);
    *out = node;
    return DS_OK;
}

static void hash_set_free_node(ds_hash_set *set, struct ds_hash_set_node *node) {
    set->alloc.free(set->alloc.ctx, node, set->node_bytes);
}

void ds_hash_set_init(
    ds_hash_set *set,
    size_t key_size,
    ds_hash_set_hash_fn hash,
    ds_hash_set_equal_fn equal,
    void *ctx,
    const ds_allocator *alloc
) {
    assert(set != nullptr);
    assert(key_size > 0);
    assert(hash != nullptr);
    assert(equal != nullptr);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    size_t node_bytes = 0;
    if (!ds_checked_size_add(sizeof(struct ds_hash_set_node), key_size, &node_bytes)) {
        node_bytes = 0;
    }

    set->buckets = nullptr;
    set->len = 0;
    set->bucket_count = 0;
    set->key_size = key_size;
    set->node_bytes = node_bytes;
    set->hash = hash;
    set->equal = equal;
    set->ctx = ctx;
    set->alloc = *alloc;
}

void ds_hash_set_free(ds_hash_set *set) {
    assert(set != nullptr);
    ds_hash_set_clear(set);
    if (set->buckets != nullptr) {
        size_t bytes = set->bucket_count * sizeof(*set->buckets);
        set->alloc.free(set->alloc.ctx, set->buckets, bytes);
    }
    *set = (ds_hash_set){0};
}

void ds_hash_set_clear(ds_hash_set *set) {
    assert(set != nullptr);
    for (size_t i = 0; i < set->bucket_count; i++) {
        struct ds_hash_set_node *node = set->buckets[i];
        while (node != nullptr) {
            struct ds_hash_set_node *next = node->next;
            hash_set_free_node(set, node);
            node = next;
        }
        set->buckets[i] = nullptr;
    }
    set->len = 0;
}

size_t ds_hash_set_len(const ds_hash_set *set) {
    assert(set != nullptr);
    return set->len;
}

bool ds_hash_set_is_empty(const ds_hash_set *set) {
    assert(set != nullptr);
    return set->len == 0;
}

size_t ds_hash_set_bucket_count(const ds_hash_set *set) {
    assert(set != nullptr);
    return set->bucket_count;
}

ds_status ds_hash_set_insert(ds_hash_set *set, const void *key, bool *inserted) {
    assert(set != nullptr);
    assert(key != nullptr);
    if (set->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    size_t hash = set->hash(key, set->ctx);
    if (hash_set_lookup(set, key, hash) != nullptr) {
        if (inserted != nullptr) {
            *inserted = false;
        }
        return DS_OK;
    }

    size_t new_len = 0;
    if (!ds_checked_size_add(set->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    bool grow = set->bucket_count == 0 || new_len > set->bucket_count;
    size_t new_bucket_count = set->bucket_count;
    if (grow) {
        ds_status st = hash_set_next_buckets(set, new_len, &new_bucket_count);
        if (st != DS_OK) {
            return st;
        }
    }

    struct ds_hash_set_node *node = nullptr;
    ds_status st = hash_set_new_node(set, key, hash, &node);
    if (st != DS_OK) {
        return st;
    }
    if (grow) {
        st = hash_set_rehash_to(set, new_bucket_count);
        if (st != DS_OK) {
            hash_set_free_node(set, node);
            return st;
        }
    }

    size_t index = node->hash % set->bucket_count;
    node->next = set->buckets[index];
    set->buckets[index] = node;
    set->len = new_len;
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_hash_set_find(const ds_hash_set *set, const void *key) {
    assert(set != nullptr);
    assert(key != nullptr);
    if (set->len == 0) {
        return false;
    }

    size_t hash = set->hash(key, set->ctx);
    return hash_set_lookup(set, key, hash) != nullptr;
}

bool ds_hash_set_erase(ds_hash_set *set, const void *key) {
    assert(set != nullptr);
    assert(key != nullptr);
    if (set->len == 0) {
        return false;
    }

    size_t hash = set->hash(key, set->ctx);
    size_t index = hash % set->bucket_count;
    struct ds_hash_set_node **link = &set->buckets[index];
    while (*link != nullptr) {
        struct ds_hash_set_node *node = *link;
        if (node->hash == hash && set->equal(hash_set_node_ckey(node), key, set->ctx)) {
            *link = node->next;
            hash_set_free_node(set, node);
            set->len--;
            return true;
        }
        link = &node->next;
    }
    return false;
}

ds_status ds_hash_set_resize(ds_hash_set *set, size_t bucket_count) {
    assert(set != nullptr);
    if (bucket_count == 0) {
        ds_hash_set_clear(set);
        if (set->buckets != nullptr) {
            size_t bytes = set->bucket_count * sizeof(*set->buckets);
            set->alloc.free(set->alloc.ctx, set->buckets, bytes);
            set->buckets = nullptr;
        }
        set->bucket_count = 0;
        return DS_OK;
    }
    if (bucket_count > ds_capacity_limit(sizeof(*set->buckets))) {
        return DS_ERR_OVERFLOW;
    }
    if (bucket_count == set->bucket_count) {
        return DS_OK;
    }
    return hash_set_rehash_to(set, bucket_count);
}
