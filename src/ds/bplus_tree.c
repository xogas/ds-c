#include "ds/bplus_tree.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "internal.h"

typedef struct ds_bplus_tree_node bp_node;

struct ds_bplus_tree_node {
    bp_node *parent;
    bp_node *next;
    bp_node *prev;
    size_t count;
    bool is_leaf;
    alignas(alignof(bp_node *)) unsigned char data[];
};

static_assert(
    offsetof(struct ds_bplus_tree_node, data) % alignof(bp_node *) == 0,
    "b+tree node child array must be pointer aligned"
);

enum {
    BP_MAX_CHAIN = 128,
};

static bp_node **bp_internal_children(bp_node *node) {
    return (bp_node **)node->data;
}

static bp_node *const *bp_internal_cchildren(const bp_node *node) {
    return (bp_node *const *)node->data;
}

static const void *bp_internal_ckey(const ds_bplus_tree *tree, const bp_node *node) {
    return (const unsigned char *)node + tree->internal_min_offset;
}

static void *bp_internal_key(const ds_bplus_tree *tree, bp_node *node) {
    return (unsigned char *)node + tree->internal_min_offset;
}

static const void *bp_leaf_ckey(const ds_bplus_tree *tree, const bp_node *node, size_t index) {
    return (const unsigned char *)node + tree->leaf_key_offset + index * tree->key_size;
}

static void *bp_leaf_key(const ds_bplus_tree *tree, bp_node *node, size_t index) {
    return (unsigned char *)node + tree->leaf_key_offset + index * tree->key_size;
}

static const void *bp_leaf_cvalue(const ds_bplus_tree *tree, const bp_node *node, size_t index) {
    return (const unsigned char *)node + tree->leaf_value_offset + index * tree->value_size;
}

static void *bp_leaf_value(const ds_bplus_tree *tree, bp_node *node, size_t index) {
    return (unsigned char *)node + tree->leaf_value_offset + index * tree->value_size;
}

static const void *bp_node_min_key(const ds_bplus_tree *tree, const bp_node *node) {
    if (node->is_leaf) {
        assert(node->count > 0);
        return bp_leaf_ckey(tree, node, 0);
    }
    return bp_internal_ckey(tree, node);
}

static bool bp_compute_layout(ds_bplus_tree *tree) {
    if (tree->key_size == 0 || tree->min_degree < 2) {
        return false;
    }

    size_t max_children = 0;
    if (ckd_mul(&max_children, tree->min_degree, 2)) {
        return false;
    }
    size_t max_keys = max_children - 1;
    size_t leaf_capacity = max_children;
    size_t internal_capacity = 0;
    if (ckd_add(&internal_capacity, max_children, 1)) {
        return false;
    }

    size_t leaf_keys_bytes = 0;
    if (ckd_mul(&leaf_keys_bytes, leaf_capacity, tree->key_size)) {
        return false;
    }
    size_t leaf_values_bytes = 0;
    if (ckd_mul(&leaf_values_bytes, leaf_capacity, tree->value_size)) {
        return false;
    }
    size_t leaf_cursor = offsetof(struct ds_bplus_tree_node, data);
    size_t leaf_key_offset = 0;
    if (!ds_internal_layout_reserve(&leaf_cursor, alignof(max_align_t), leaf_keys_bytes, &leaf_key_offset)) {
        return false;
    }
    size_t leaf_value_offset = 0;
    if (!ds_internal_layout_reserve(&leaf_cursor, alignof(max_align_t), leaf_values_bytes, &leaf_value_offset)) {
        return false;
    }

    size_t internal_children_bytes = 0;
    if (ckd_mul(&internal_children_bytes, internal_capacity, sizeof(bp_node *))) {
        return false;
    }
    size_t internal_cursor = offsetof(struct ds_bplus_tree_node, data);
    if (!ds_internal_layout_reserve(&internal_cursor, alignof(bp_node *), internal_children_bytes, nullptr)) {
        return false;
    }
    size_t internal_min_offset = 0;
    if (!ds_internal_layout_reserve(&internal_cursor, alignof(max_align_t), tree->key_size, &internal_min_offset)) {
        return false;
    }

    tree->max_keys = max_keys;
    tree->max_children = max_children;
    tree->leaf_capacity = leaf_capacity;
    tree->internal_capacity = internal_capacity;
    tree->leaf_key_offset = leaf_key_offset;
    tree->leaf_value_offset = leaf_value_offset;
    tree->internal_min_offset = internal_min_offset;
    tree->leaf_node_bytes = leaf_cursor;
    tree->internal_node_bytes = internal_cursor;
    return true;
}

static bp_node *bp_alloc_node(ds_bplus_tree *tree, bool is_leaf) {
    size_t bytes = is_leaf ? tree->leaf_node_bytes : tree->internal_node_bytes;
    if (bytes == 0) {
        return nullptr;
    }
    bp_node *node = malloc(bytes);
    if (node == nullptr) {
        return nullptr;
    }
    node->parent = nullptr;
    node->next = nullptr;
    node->prev = nullptr;
    node->count = 0;
    node->is_leaf = is_leaf;
    return node;
}

static size_t bp_child_index(const bp_node *parent, const bp_node *child) {
    bp_node *const *children = bp_internal_cchildren(parent);
    for (size_t i = 0; i < parent->count; i++) {
        if (children[i] == child) {
            return i;
        }
    }
    assert(false);
    return 0;
}

static size_t bp_internal_route(const ds_bplus_tree *tree, const bp_node *node, const void *key) {
    bp_node *const *children = bp_internal_cchildren(node);
    size_t lo = 0;
    size_t hi = node->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        const void *child_min = bp_node_min_key(tree, children[mid]);
        if (tree->compare(child_min, key, tree->ctx) <= 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo == 0 ? 0 : lo - 1;
}

static bp_node *bp_find_leaf(ds_bplus_tree *tree, const void *key) {
    bp_node *node = tree->root;
    while (node != nullptr && !node->is_leaf) {
        size_t index = bp_internal_route(tree, node, key);
        node = bp_internal_children(node)[index];
    }
    return node;
}

static const bp_node *bp_const_find_leaf(const ds_bplus_tree *tree, const void *key) {
    const bp_node *node = tree->root;
    while (node != nullptr && !node->is_leaf) {
        size_t index = bp_internal_route(tree, node, key);
        node = bp_internal_cchildren(node)[index];
    }
    return node;
}

static const bp_node *bp_leftmost_leaf(const ds_bplus_tree *tree) {
    const bp_node *node = tree->root;
    if (node == nullptr) {
        return nullptr;
    }
    while (!node->is_leaf) {
        node = bp_internal_cchildren(node)[0];
    }
    return node;
}

static size_t bp_leaf_lower_bound(const ds_bplus_tree *tree, const bp_node *leaf, const void *key, bool *found) {
    size_t lo = 0;
    size_t hi = leaf->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int order = tree->compare(bp_leaf_ckey(tree, leaf, mid), key, tree->ctx);
        if (order < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    *found = lo < leaf->count && tree->compare(bp_leaf_ckey(tree, leaf, lo), key, tree->ctx) == 0;
    return lo;
}

static void bp_update_min_up(ds_bplus_tree *tree, bp_node *node) {
    while (node->parent != nullptr) {
        bp_node *parent = node->parent;
        bp_node *const *children = bp_internal_cchildren(parent);
        if (children[0] != node) {
            break;
        }
        memcpy(bp_internal_key(tree, parent), bp_node_min_key(tree, node), tree->key_size);
        node = parent;
    }
}

static void bp_insert_child(bp_node *parent, size_t index, bp_node *child) {
    bp_node **children = bp_internal_children(parent);
    memmove(children + index + 1, children + index, (parent->count - index) * sizeof(bp_node *));
    children[index] = child;
    child->parent = parent;
    parent->count++;
}

static void bp_split_leaf(ds_bplus_tree *tree, bp_node *leaf, bp_node *right) {
    size_t left_count = tree->min_degree;
    size_t right_count = leaf->count - left_count;
    memcpy(bp_leaf_key(tree, right, 0), bp_leaf_ckey(tree, leaf, left_count), right_count * tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bp_leaf_value(tree, right, 0), bp_leaf_cvalue(tree, leaf, left_count), right_count * tree->value_size);
    }
    leaf->count = left_count;
    right->count = right_count;
    right->parent = leaf->parent;
    right->is_leaf = true;
    right->next = leaf->next;
    right->prev = leaf;
    if (leaf->next != nullptr) {
        leaf->next->prev = right;
    }
    leaf->next = right;
}

static void bp_split_internal(ds_bplus_tree *tree, bp_node *node, bp_node *right) {
    size_t left_count = tree->min_degree;
    size_t right_count = node->count - left_count;
    bp_node **node_children = bp_internal_children(node);
    bp_node **right_children = bp_internal_children(right);
    memcpy(right_children, node_children + left_count, right_count * sizeof(bp_node *));
    for (size_t i = 0; i < right_count; i++) {
        right_children[i]->parent = right;
    }
    node->count = left_count;
    right->count = right_count;
    right->parent = node->parent;
    right->is_leaf = false;
    memcpy(bp_internal_key(tree, right), bp_node_min_key(tree, right_children[0]), tree->key_size);
}

static void bp_make_root(ds_bplus_tree *tree, bp_node *left, bp_node *right, bp_node *root) {
    root->parent = nullptr;
    root->next = nullptr;
    root->prev = nullptr;
    root->count = 2;
    root->is_leaf = false;
    bp_node **children = bp_internal_children(root);
    children[0] = left;
    children[1] = right;
    left->parent = root;
    right->parent = root;
    memcpy(bp_internal_key(tree, root), bp_node_min_key(tree, left), tree->key_size);
    tree->root = root;
}

static void bp_leaf_borrow_left(ds_bplus_tree *tree, bp_node *leaf, bp_node *left) {
    size_t count = leaf->count;
    memmove(bp_leaf_key(tree, leaf, 1), bp_leaf_key(tree, leaf, 0), count * tree->key_size);
    if (tree->value_size > 0) {
        memmove(bp_leaf_value(tree, leaf, 1), bp_leaf_value(tree, leaf, 0), count * tree->value_size);
    }
    memcpy(bp_leaf_key(tree, leaf, 0), bp_leaf_ckey(tree, left, left->count - 1), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bp_leaf_value(tree, leaf, 0), bp_leaf_cvalue(tree, left, left->count - 1), tree->value_size);
    }
    left->count--;
    leaf->count = count + 1;
}

static void bp_leaf_borrow_right(ds_bplus_tree *tree, bp_node *leaf, bp_node *right) {
    memcpy(bp_leaf_key(tree, leaf, leaf->count), bp_leaf_ckey(tree, right, 0), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bp_leaf_value(tree, leaf, leaf->count), bp_leaf_cvalue(tree, right, 0), tree->value_size);
    }
    leaf->count++;
    size_t right_count = right->count;
    memmove(bp_leaf_key(tree, right, 0), bp_leaf_key(tree, right, 1), (right_count - 1) * tree->key_size);
    if (tree->value_size > 0) {
        memmove(bp_leaf_value(tree, right, 0), bp_leaf_value(tree, right, 1), (right_count - 1) * tree->value_size);
    }
    right->count = right_count - 1;
}

static void bp_leaf_merge_into_left(ds_bplus_tree *tree, bp_node *left, bp_node *right) {
    size_t left_count = left->count;
    memcpy(bp_leaf_key(tree, left, left_count), bp_leaf_ckey(tree, right, 0), right->count * tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bp_leaf_value(tree, left, left_count), bp_leaf_cvalue(tree, right, 0), right->count * tree->value_size);
    }
    left->count = left_count + right->count;
    left->next = right->next;
    if (right->next != nullptr) {
        right->next->prev = left;
    }
}

static void bp_rebalance_internal_up(ds_bplus_tree *tree, bp_node *node);

static void bp_rebalance_leaf(ds_bplus_tree *tree, bp_node *leaf) {
    bp_node *parent = leaf->parent;
    assert(parent != nullptr);
    size_t index = bp_child_index(parent, leaf);
    bp_node **children = bp_internal_children(parent);
    bp_node *left = index > 0 ? children[index - 1] : nullptr;
    bp_node *right = index + 1 < parent->count ? children[index + 1] : nullptr;
    size_t min_keys = tree->min_degree - 1;

    if (left != nullptr && left->count > min_keys) {
        bp_leaf_borrow_left(tree, leaf, left);
        bp_update_min_up(tree, leaf);
        return;
    }
    if (right != nullptr && right->count > min_keys) {
        bp_leaf_borrow_right(tree, leaf, right);
        bp_update_min_up(tree, leaf);
        return;
    }
    if (left != nullptr) {
        bp_leaf_merge_into_left(tree, left, leaf);
        for (size_t i = index; i + 1 < parent->count; i++) {
            children[i] = children[i + 1];
        }
        parent->count--;
        free(leaf);
        bp_rebalance_internal_up(tree, parent);
        return;
    }

    assert(right != nullptr);
    bp_leaf_merge_into_left(tree, leaf, right);
    size_t right_index = index + 1;
    for (size_t i = right_index; i + 1 < parent->count; i++) {
        children[i] = children[i + 1];
    }
    parent->count--;
    free(right);
    bp_update_min_up(tree, leaf);
    bp_rebalance_internal_up(tree, parent);
}

static void bp_rebalance_internal_up(ds_bplus_tree *tree, bp_node *node) {
    size_t min_children = tree->min_degree;
    while (node != nullptr && node != tree->root && node->count < min_children) {
        bp_node *parent = node->parent;
        size_t index = bp_child_index(parent, node);
        bp_node **children = bp_internal_children(parent);
        bp_node *left = index > 0 ? children[index - 1] : nullptr;
        bp_node *right = index + 1 < parent->count ? children[index + 1] : nullptr;

        if (left != nullptr && left->count > min_children) {
            bp_node **node_children = bp_internal_children(node);
            memmove(node_children + 1, node_children, node->count * sizeof(bp_node *));
            bp_node **left_children = bp_internal_children(left);
            bp_node *moved = left_children[left->count - 1];
            node_children[0] = moved;
            moved->parent = node;
            left->count--;
            node->count++;
            memcpy(bp_internal_key(tree, node), bp_node_min_key(tree, moved), tree->key_size);
            return;
        }
        if (right != nullptr && right->count > min_children) {
            bp_node **node_children = bp_internal_children(node);
            bp_node **right_children = bp_internal_children(right);
            bp_node *moved = right_children[0];
            node_children[node->count] = moved;
            moved->parent = node;
            node->count++;
            memmove(right_children, right_children + 1, (right->count - 1) * sizeof(bp_node *));
            right->count--;
            memcpy(bp_internal_key(tree, right), bp_node_min_key(tree, right_children[0]), tree->key_size);
            return;
        }

        if (left != nullptr) {
            bp_node **left_children = bp_internal_children(left);
            bp_node **node_children = bp_internal_children(node);
            memcpy(left_children + left->count, node_children, node->count * sizeof(bp_node *));
            for (size_t i = 0; i < node->count; i++) {
                left_children[left->count + i]->parent = left;
            }
            left->count += node->count;
            for (size_t i = index; i + 1 < parent->count; i++) {
                children[i] = children[i + 1];
            }
            parent->count--;
            free(node);
        } else {
            assert(right != nullptr);
            bp_node **node_children = bp_internal_children(node);
            bp_node **right_children = bp_internal_children(right);
            memcpy(node_children + node->count, right_children, right->count * sizeof(bp_node *));
            for (size_t i = 0; i < right->count; i++) {
                node_children[node->count + i]->parent = node;
            }
            node->count += right->count;
            size_t right_index = index + 1;
            for (size_t i = right_index; i + 1 < parent->count; i++) {
                children[i] = children[i + 1];
            }
            parent->count--;
            free(right);
        }
        node = parent;
    }
}

static void bp_collapse_root(ds_bplus_tree *tree) {
    while (tree->root != nullptr) {
        bp_node *root = tree->root;
        if (root->is_leaf) {
            if (root->count == 0) {
                free(root);
                tree->root = nullptr;
            }
            return;
        }
        if (root->count == 1) {
            bp_node *child = bp_internal_cchildren(root)[0];
            child->parent = nullptr;
            tree->root = child;
            free(root);
            continue;
        }
        return;
    }
}

static void bp_free_node(bp_node *node) {
    if (!node->is_leaf) {
        bp_node **children = bp_internal_children(node);
        for (size_t i = 0; i < node->count; i++) {
            bp_free_node(children[i]);
        }
    }
    free(node);
}

void ds_bplus_tree_init(
    ds_bplus_tree *tree,
    size_t key_size,
    size_t value_size,
    size_t min_degree,
    ds_bplus_tree_compare_fn compare,
    void *ctx
) {
    assert(tree != nullptr);
    assert(key_size > 0);
    assert(min_degree >= 2);
    assert(compare != nullptr);

    tree->root = nullptr;
    tree->len = 0;
    tree->key_size = key_size;
    tree->value_size = value_size;
    tree->min_degree = min_degree;
    tree->max_keys = 0;
    tree->max_children = 0;
    tree->leaf_capacity = 0;
    tree->internal_capacity = 0;
    tree->leaf_key_offset = 0;
    tree->leaf_value_offset = 0;
    tree->internal_min_offset = 0;
    tree->leaf_node_bytes = 0;
    tree->internal_node_bytes = 0;
    tree->compare = compare;
    tree->ctx = ctx;
    bp_compute_layout(tree);
}

void ds_bplus_tree_clear(ds_bplus_tree *tree) {
    assert(tree != nullptr);
    if (tree->root != nullptr) {
        bp_free_node(tree->root);
    }
    tree->root = nullptr;
    tree->len = 0;
}

void ds_bplus_tree_free(ds_bplus_tree *tree) {
    assert(tree != nullptr);
    ds_bplus_tree_clear(tree);
    *tree = (ds_bplus_tree){ 0 };
}

size_t ds_bplus_tree_len(const ds_bplus_tree *tree) {
    assert(tree != nullptr);
    return tree->len;
}

bool ds_bplus_tree_is_empty(const ds_bplus_tree *tree) {
    assert(tree != nullptr);
    return tree->len == 0;
}

ds_status ds_bplus_tree_insert(ds_bplus_tree *tree, const void *key, const void *value, bool *inserted) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || tree->value_size == 0);
    if (tree->leaf_node_bytes == 0 || tree->internal_node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    if (tree->root == nullptr) {
        size_t new_len = 0;
        if (ckd_add(&new_len, tree->len, 1)) {
            return DS_ERR_OVERFLOW;
        }
        bp_node *leaf = bp_alloc_node(tree, true);
        if (leaf == nullptr) {
            return DS_ERR_NOMEM;
        }
        leaf->count = 1;
        memcpy(bp_leaf_key(tree, leaf, 0), key, tree->key_size);
        if (tree->value_size > 0) {
            memcpy(bp_leaf_value(tree, leaf, 0), value, tree->value_size);
        }
        tree->root = leaf;
        tree->len = new_len;
        if (inserted != nullptr) {
            *inserted = true;
        }
        return DS_OK;
    }

    bp_node *leaf = bp_find_leaf(tree, key);
    bool found = false;
    size_t position = bp_leaf_lower_bound(tree, leaf, key, &found);
    if (found) {
        if (tree->value_size > 0) {
            memcpy(bp_leaf_value(tree, leaf, position), value, tree->value_size);
        }
        if (inserted != nullptr) {
            *inserted = false;
        }
        return DS_OK;
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, tree->len, 1)) {
        return DS_ERR_OVERFLOW;
    }

    bool leaf_full = leaf->count == tree->max_keys;
    bool leaf_is_root = leaf->parent == nullptr;
    size_t internal_count = 0;
    bool root_will_split = false;
    if (leaf_full) {
        bp_node *parent = leaf->parent;
        while (parent != nullptr && parent->count == tree->max_children) {
            if (internal_count >= BP_MAX_CHAIN) {
                return DS_ERR_OVERFLOW;
            }
            internal_count++;
            if (parent == tree->root) {
                root_will_split = true;
            }
            parent = parent->parent;
        }
    }

    bp_node *new_leaf = nullptr;
    bp_node *new_internals[BP_MAX_CHAIN];
    bp_node *new_root = nullptr;
    if (leaf_full) {
        new_leaf = bp_alloc_node(tree, true);
        if (new_leaf == nullptr) {
            return DS_ERR_NOMEM;
        }
        for (size_t i = 0; i < internal_count; i++) {
            new_internals[i] = bp_alloc_node(tree, false);
            if (new_internals[i] == nullptr) {
                for (size_t j = 0; j < i; j++) {
                    free(new_internals[j]);
                }
                free(new_leaf);
                return DS_ERR_NOMEM;
            }
        }
        if (leaf_is_root || root_will_split) {
            new_root = bp_alloc_node(tree, false);
            if (new_root == nullptr) {
                for (size_t i = 0; i < internal_count; i++) {
                    free(new_internals[i]);
                }
                free(new_leaf);
                return DS_ERR_NOMEM;
            }
        }
    }

    memmove(
        bp_leaf_key(tree, leaf, position + 1),
        bp_leaf_key(tree, leaf, position),
        (leaf->count - position) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bp_leaf_value(tree, leaf, position + 1),
            bp_leaf_value(tree, leaf, position),
            (leaf->count - position) * tree->value_size
        );
    }
    memcpy(bp_leaf_key(tree, leaf, position), key, tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bp_leaf_value(tree, leaf, position), value, tree->value_size);
    }
    leaf->count++;
    tree->len = new_len;
    if (position == 0) {
        bp_update_min_up(tree, leaf);
    }

    if (!leaf_full) {
        if (inserted != nullptr) {
            *inserted = true;
        }
        return DS_OK;
    }

    bp_split_leaf(tree, leaf, new_leaf);
    bp_node *left = leaf;
    bp_node *right = new_leaf;
    size_t internal_used = 0;
    while (left->parent != nullptr) {
        bp_node *parent = left->parent;
        size_t index = bp_child_index(parent, left);
        bp_insert_child(parent, index + 1, right);
        if (parent->count <= tree->max_children) {
            if (inserted != nullptr) {
                *inserted = true;
            }
            return DS_OK;
        }
        bp_node *new_right = new_internals[internal_used++];
        bp_split_internal(tree, parent, new_right);
        left = parent;
        right = new_right;
    }

    bp_make_root(tree, left, right, new_root);
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_bplus_tree_find(const ds_bplus_tree *tree, const void *key, void *out_value) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || tree->value_size == 0);

    const bp_node *leaf = bp_const_find_leaf(tree, key);
    if (leaf == nullptr) {
        return false;
    }
    bool found = false;
    size_t index = bp_leaf_lower_bound(tree, leaf, key, &found);
    if (!found) {
        return false;
    }
    if (tree->value_size > 0) {
        memcpy(out_value, bp_leaf_cvalue(tree, leaf, index), tree->value_size);
    }
    return true;
}

bool ds_bplus_tree_erase(ds_bplus_tree *tree, const void *key) {
    assert(tree != nullptr);
    assert(key != nullptr);

    bp_node *leaf = bp_find_leaf(tree, key);
    if (leaf == nullptr) {
        return false;
    }
    bool found = false;
    size_t position = bp_leaf_lower_bound(tree, leaf, key, &found);
    if (!found) {
        return false;
    }

    size_t count = leaf->count;
    memmove(
        bp_leaf_key(tree, leaf, position),
        bp_leaf_ckey(tree, leaf, position + 1),
        (count - position - 1) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bp_leaf_value(tree, leaf, position),
            bp_leaf_cvalue(tree, leaf, position + 1),
            (count - position - 1) * tree->value_size
        );
    }
    leaf->count = count - 1;
    tree->len--;

    if (leaf->parent == nullptr) {
        bp_collapse_root(tree);
        return true;
    }

    bool min_changed = position == 0;
    if (leaf->count >= tree->min_degree - 1) {
        if (min_changed) {
            bp_update_min_up(tree, leaf);
        }
        return true;
    }

    bp_rebalance_leaf(tree, leaf);
    bp_collapse_root(tree);
    return true;
}

bool ds_bplus_tree_for_each_range(
    const ds_bplus_tree *tree, const void *lower, const void *upper, ds_bplus_tree_visit_fn visit, void *ctx
) {
    assert(tree != nullptr);
    assert(visit != nullptr);

    if (tree->root == nullptr) {
        return true;
    }

    const bp_node *leaf = nullptr;
    size_t index = 0;
    if (lower == nullptr) {
        leaf = bp_leftmost_leaf(tree);
    } else {
        leaf = bp_const_find_leaf(tree, lower);
        bool found = false;
        index = bp_leaf_lower_bound(tree, leaf, lower, &found);
        if (index == leaf->count) {
            leaf = leaf->next;
            index = 0;
        }
    }

    while (leaf != nullptr) {
        for (; index < leaf->count; index++) {
            const void *key = bp_leaf_ckey(tree, leaf, index);
            if (upper != nullptr && tree->compare(key, upper, tree->ctx) >= 0) {
                return true;
            }
            const void *value = tree->value_size > 0 ? bp_leaf_cvalue(tree, leaf, index) : nullptr;
            if (!visit(key, value, ctx)) {
                return false;
            }
        }
        leaf = leaf->next;
        index = 0;
    }
    return true;
}

bool ds_bplus_tree_for_each(const ds_bplus_tree *tree, ds_bplus_tree_visit_fn visit, void *ctx) {
    return ds_bplus_tree_for_each_range(tree, nullptr, nullptr, visit, ctx);
}
