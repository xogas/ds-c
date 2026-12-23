#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "ds/b_tree.h"

typedef struct ds_b_tree_node bt_node;

struct ds_b_tree_node {
    bt_node *parent;
    size_t count;
    bool is_leaf;
    max_align_t alignment;
    unsigned char data[];
};

static_assert(
    offsetof(struct ds_b_tree_node, data) % alignof(bt_node *) == 0,
    "b-tree node data must be pointer aligned"
);

enum {
    BT_MAX_CHAIN = 128,
};

static bt_node **bt_children(bt_node *node) {
    return (bt_node **)node->data;
}

static bt_node *const *bt_cchildren(const bt_node *node) {
    return (bt_node *const *)node->data;
}

static unsigned char *bt_key(const ds_b_tree *tree, bt_node *node, size_t index) {
    return node->data + tree->key_offset + index * tree->key_size;
}

static const unsigned char *bt_ckey(const ds_b_tree *tree, const bt_node *node, size_t index) {
    return node->data + tree->key_offset + index * tree->key_size;
}

static unsigned char *bt_value(const ds_b_tree *tree, bt_node *node, size_t index) {
    return node->data + tree->value_offset + index * tree->value_size;
}

static const unsigned char *bt_cvalue(const ds_b_tree *tree, const bt_node *node, size_t index) {
    return node->data + tree->value_offset + index * tree->value_size;
}

static bt_node *bt_alloc_node(const ds_b_tree *tree, bool is_leaf) {
    if (tree->node_bytes == 0) {
        return nullptr;
    }
    bt_node *node = malloc(tree->node_bytes);
    if (node == nullptr) {
        return nullptr;
    }
    node->parent = nullptr;
    node->count = 0;
    node->is_leaf = is_leaf;
    return node;
}

static size_t bt_child_index(const bt_node *parent, const bt_node *child) {
    bt_node *const *children = bt_cchildren(parent);
    for (size_t i = 0; i <= parent->count; i++) {
        if (children[i] == child) {
            return i;
        }
    }
    assert(false);
    return 0;
}

static size_t bt_node_lower_bound(
    const ds_b_tree *tree, const bt_node *node, const void *key, bool *found
) {
    size_t lo = 0;
    size_t hi = node->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int order = tree->compare(bt_ckey(tree, node, mid), key, tree->ctx);
        if (order < 0) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    *found = lo < node->count
        && tree->compare(bt_ckey(tree, node, lo), key, tree->ctx) == 0;
    return lo;
}

static bt_node *bt_find_node(const ds_b_tree *tree, const void *key, size_t *out_index) {
    bt_node *node = tree->root;
    while (node != nullptr) {
        bool found = false;
        size_t index = bt_node_lower_bound(tree, node, key, &found);
        if (found) {
            if (out_index != nullptr) {
                *out_index = index;
            }
            return node;
        }
        if (node->is_leaf) {
            return nullptr;
        }
        node = bt_children(node)[index];
    }
    return nullptr;
}

static void bt_split_root(ds_b_tree *tree, bt_node *node, bt_node *new_root, bt_node *right) {
    size_t mid = tree->min_keys;
    size_t right_count = tree->max_keys - mid - 1;

    memcpy(bt_key(tree, new_root, 0), bt_ckey(tree, node, mid), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, new_root, 0), bt_cvalue(tree, node, mid), tree->value_size);
    }

    memcpy(bt_key(tree, right, 0), bt_ckey(tree, node, mid + 1), right_count * tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, right, 0),
            bt_cvalue(tree, node, mid + 1),
            right_count * tree->value_size
        );
    }
    if (!node->is_leaf) {
        bt_node **node_children = bt_children(node);
        bt_node **right_children = bt_children(right);
        size_t children_count = tree->max_children - (mid + 1);
        memcpy(right_children, node_children + mid + 1, children_count * sizeof(bt_node *));
        for (size_t i = 0; i < children_count; i++) {
            right_children[i]->parent = right;
        }
    }

    node->count = mid;
    right->count = right_count;
    right->is_leaf = node->is_leaf;
    right->parent = new_root;
    node->parent = new_root;

    new_root->parent = nullptr;
    new_root->count = 1;
    new_root->is_leaf = false;
    bt_node **root_children = bt_children(new_root);
    root_children[0] = node;
    root_children[1] = right;
    tree->root = new_root;
}

static void bt_split_child(
    ds_b_tree *tree, bt_node *parent, size_t index, bt_node *child, bt_node *right
) {
    size_t mid = tree->min_keys;
    size_t right_count = tree->max_keys - mid - 1;
    size_t parent_count = parent->count;
    bt_node **parent_children = bt_children(parent);

    memmove(
        bt_key(tree, parent, index + 1),
        bt_key(tree, parent, index),
        (parent_count - index) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, parent, index + 1),
            bt_value(tree, parent, index),
            (parent_count - index) * tree->value_size
        );
    }
    memcpy(bt_key(tree, parent, index), bt_ckey(tree, child, mid), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, parent, index), bt_cvalue(tree, child, mid), tree->value_size);
    }

    memcpy(bt_key(tree, right, 0), bt_ckey(tree, child, mid + 1), right_count * tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, right, 0),
            bt_cvalue(tree, child, mid + 1),
            right_count * tree->value_size
        );
    }
    if (!child->is_leaf) {
        bt_node **child_children = bt_children(child);
        bt_node **right_children = bt_children(right);
        size_t children_count = tree->max_children - (mid + 1);
        memcpy(right_children, child_children + mid + 1, children_count * sizeof(bt_node *));
        for (size_t i = 0; i < children_count; i++) {
            right_children[i]->parent = right;
        }
    }

    child->count = mid;
    right->count = right_count;
    right->is_leaf = child->is_leaf;
    right->parent = parent;

    memmove(
        parent_children + index + 2,
        parent_children + index + 1,
        (parent_count - index) * sizeof(bt_node *)
    );
    parent_children[index + 1] = right;
    parent->count = parent_count + 1;
}

void ds_b_tree_init(
    ds_b_tree *tree,
    size_t key_size,
    size_t value_size,
    size_t min_degree,
    ds_b_tree_compare_fn compare,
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
    tree->min_keys = 0;
    tree->key_offset = 0;
    tree->value_offset = 0;
    tree->node_bytes = 0;
    tree->compare = compare;
    tree->ctx = ctx;

    size_t max_children = 0;
    if (ckd_mul(&max_children, min_degree, 2)) {
        return;
    }
    size_t max_keys = max_children - 1;
    size_t children_bytes = 0;
    if (ckd_mul(&children_bytes, max_children, sizeof(bt_node *))) {
        return;
    }
    size_t key_bytes = 0;
    if (ckd_mul(&key_bytes, max_keys, key_size)) {
        return;
    }
    size_t value_bytes = 0;
    if (ckd_mul(&value_bytes, max_keys, value_size)) {
        return;
    }
    size_t value_offset = 0;
    if (ckd_add(&value_offset, children_bytes, key_bytes)) {
        return;
    }
    size_t node_bytes = 0;
    if (ckd_add(&node_bytes, offsetof(bt_node, data), value_offset)) {
        return;
    }
    if (ckd_add(&node_bytes, node_bytes, value_bytes)) {
        return;
    }

    tree->max_keys = max_keys;
    tree->max_children = max_children;
    tree->min_keys = min_degree - 1;
    tree->key_offset = children_bytes;
    tree->value_offset = value_offset;
    tree->node_bytes = node_bytes;
}

ds_status ds_b_tree_insert(
    ds_b_tree *tree, const void *key, const void *value, bool *inserted
) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(value != nullptr || tree->value_size == 0);
    if (tree->node_bytes == 0) {
        return DS_ERR_OVERFLOW;
    }

    if (tree->root == nullptr) {
        size_t new_len = 0;
        if (ckd_add(&new_len, tree->len, 1)) {
            return DS_ERR_OVERFLOW;
        }
        bt_node *leaf = bt_alloc_node(tree, true);
        if (leaf == nullptr) {
            return DS_ERR_NOMEM;
        }
        leaf->count = 1;
        memcpy(bt_key(tree, leaf, 0), key, tree->key_size);
        if (tree->value_size > 0) {
            memcpy(bt_value(tree, leaf, 0), value, tree->value_size);
        }
        tree->root = leaf;
        tree->len = new_len;
        if (inserted != nullptr) {
            *inserted = true;
        }
        return DS_OK;
    }

    size_t full_nodes = 0;
    bool root_full = tree->root->count == tree->max_keys;
    bt_node *node = tree->root;
    while (true) {
        if (node->count == tree->max_keys) {
            full_nodes++;
        }
        bool found = false;
        size_t index = bt_node_lower_bound(tree, node, key, &found);
        if (found) {
            if (tree->value_size > 0) {
                memcpy(bt_value(tree, node, index), value, tree->value_size);
            }
            if (inserted != nullptr) {
                *inserted = false;
            }
            return DS_OK;
        }
        if (node->is_leaf) {
            break;
        }
        node = bt_children(node)[index];
    }

    size_t new_len = 0;
    if (ckd_add(&new_len, tree->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    if (full_nodes > BT_MAX_CHAIN) {
        return DS_ERR_OVERFLOW;
    }

    bt_node *split_nodes[BT_MAX_CHAIN];
    bt_node *new_root = nullptr;
    for (size_t i = 0; i < full_nodes; i++) {
        split_nodes[i] = bt_alloc_node(tree, false);
        if (split_nodes[i] == nullptr) {
            for (size_t j = 0; j < i; j++) {
                free(split_nodes[j]);
            }
            return DS_ERR_NOMEM;
        }
    }
    if (root_full) {
        new_root = bt_alloc_node(tree, false);
        if (new_root == nullptr) {
            for (size_t i = 0; i < full_nodes; i++) {
                free(split_nodes[i]);
            }
            return DS_ERR_NOMEM;
        }
    }

    size_t used = 0;
    node = tree->root;
    if (root_full) {
        assert(used < full_nodes);
        bt_split_root(tree, node, new_root, split_nodes[used++]);
        node = tree->root;
    }
    while (!node->is_leaf) {
        bool found = false;
        size_t index = bt_node_lower_bound(tree, node, key, &found);
        bt_node *child = bt_children(node)[index];
        if (child->count == tree->max_keys) {
            assert(used < full_nodes);
            bt_node *right = split_nodes[used++];
            bt_split_child(tree, node, index, child, right);
            int order = tree->compare(key, bt_ckey(tree, node, index), tree->ctx);
            child = order < 0 ? child : right;
        }
        node = child;
    }

    bool found = false;
    size_t position = bt_node_lower_bound(tree, node, key, &found);
    assert(!found);
    memmove(
        bt_key(tree, node, position + 1),
        bt_key(tree, node, position),
        (node->count - position) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, node, position + 1),
            bt_value(tree, node, position),
            (node->count - position) * tree->value_size
        );
    }
    memcpy(bt_key(tree, node, position), key, tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, node, position), value, tree->value_size);
    }
    node->count++;
    tree->len = new_len;
    assert(used == full_nodes);
    if (inserted != nullptr) {
        *inserted = true;
    }
    return DS_OK;
}

bool ds_b_tree_find(const ds_b_tree *tree, const void *key, void *out_value) {
    assert(tree != nullptr);
    assert(key != nullptr);
    assert(out_value != nullptr || tree->value_size == 0);

    size_t index = 0;
    bt_node *node = bt_find_node(tree, key, &index);
    if (node == nullptr) {
        return false;
    }
    if (tree->value_size > 0) {
        memcpy(out_value, bt_cvalue(tree, node, index), tree->value_size);
    }
    return true;
}

static void bt_remove_key(ds_b_tree *tree, bt_node *node, size_t index) {
    size_t count = node->count;
    memmove(
        bt_key(tree, node, index),
        bt_ckey(tree, node, index + 1),
        (count - index - 1) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, node, index),
            bt_cvalue(tree, node, index + 1),
            (count - index - 1) * tree->value_size
        );
    }
    node->count = count - 1;
}

static void bt_borrow_left(
    ds_b_tree *tree, bt_node *parent, size_t index, bt_node *node, bt_node *left
) {
    size_t count = node->count;
    memmove(bt_key(tree, node, 1), bt_key(tree, node, 0), count * tree->key_size);
    if (tree->value_size > 0) {
        memmove(bt_value(tree, node, 1), bt_value(tree, node, 0), count * tree->value_size);
    }
    if (!node->is_leaf) {
        bt_node **node_children = bt_children(node);
        memmove(node_children + 1, node_children, (count + 1) * sizeof(bt_node *));
    }
    memcpy(bt_key(tree, node, 0), bt_ckey(tree, parent, index - 1), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, node, 0), bt_cvalue(tree, parent, index - 1), tree->value_size);
    }
    if (!node->is_leaf) {
        bt_node **left_children = bt_children(left);
        bt_node **node_children = bt_children(node);
        node_children[0] = left_children[left->count];
        node_children[0]->parent = node;
    }
    memcpy(bt_key(tree, parent, index - 1), bt_ckey(tree, left, left->count - 1), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, parent, index - 1),
            bt_cvalue(tree, left, left->count - 1),
            tree->value_size
        );
    }
    left->count--;
    node->count = count + 1;
}

static void bt_borrow_right(
    ds_b_tree *tree, bt_node *parent, size_t index, bt_node *node, bt_node *right
) {
    size_t count = node->count;
    memcpy(bt_key(tree, node, count), bt_ckey(tree, parent, index), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, node, count), bt_cvalue(tree, parent, index), tree->value_size);
    }
    if (!node->is_leaf) {
        bt_node **node_children = bt_children(node);
        bt_node **right_children = bt_children(right);
        node_children[count + 1] = right_children[0];
        node_children[count + 1]->parent = node;
    }
    memcpy(bt_key(tree, parent, index), bt_ckey(tree, right, 0), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(bt_value(tree, parent, index), bt_cvalue(tree, right, 0), tree->value_size);
    }
    memmove(bt_key(tree, right, 0), bt_ckey(tree, right, 1), (right->count - 1) * tree->key_size);
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, right, 0),
            bt_cvalue(tree, right, 1),
            (right->count - 1) * tree->value_size
        );
    }
    if (!right->is_leaf) {
        bt_node **right_children = bt_children(right);
        memmove(right_children, right_children + 1, right->count * sizeof(bt_node *));
    }
    right->count--;
    node->count = count + 1;
}

static void bt_merge_left(
    ds_b_tree *tree, bt_node *parent, size_t index, bt_node *left, bt_node *node
) {
    size_t left_count = left->count;
    size_t node_count = node->count;
    size_t parent_count = parent->count;

    memcpy(bt_key(tree, left, left_count), bt_ckey(tree, parent, index - 1), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, left, left_count),
            bt_cvalue(tree, parent, index - 1),
            tree->value_size
        );
    }
    memcpy(
        bt_key(tree, left, left_count + 1),
        bt_ckey(tree, node, 0),
        node_count * tree->key_size
    );
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, left, left_count + 1),
            bt_cvalue(tree, node, 0),
            node_count * tree->value_size
        );
    }
    if (!left->is_leaf) {
        bt_node **left_children = bt_children(left);
        bt_node **node_children = bt_children(node);
        memcpy(
            left_children + left_count + 1,
            node_children,
            (node_count + 1) * sizeof(bt_node *)
        );
        for (size_t i = 0; i < node_count + 1; i++) {
            left_children[left_count + 1 + i]->parent = left;
        }
    }
    left->count = left_count + 1 + node_count;

    memmove(
        bt_key(tree, parent, index - 1),
        bt_key(tree, parent, index),
        (parent_count - index) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, parent, index - 1),
            bt_value(tree, parent, index),
            (parent_count - index) * tree->value_size
        );
    }
    memmove(
        bt_children(parent) + index,
        bt_children(parent) + index + 1,
        (parent_count - index) * sizeof(bt_node *)
    );
    parent->count = parent_count - 1;
    free(node);
}

static void bt_merge_right(
    ds_b_tree *tree, bt_node *parent, size_t index, bt_node *node, bt_node *right
) {
    size_t node_count = node->count;
    size_t right_count = right->count;
    size_t parent_count = parent->count;

    memcpy(bt_key(tree, node, node_count), bt_ckey(tree, parent, index), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, node, node_count),
            bt_cvalue(tree, parent, index),
            tree->value_size
        );
    }
    memcpy(
        bt_key(tree, node, node_count + 1),
        bt_ckey(tree, right, 0),
        right_count * tree->key_size
    );
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, node, node_count + 1),
            bt_cvalue(tree, right, 0),
            right_count * tree->value_size
        );
    }
    if (!node->is_leaf) {
        bt_node **node_children = bt_children(node);
        bt_node **right_children = bt_children(right);
        memcpy(
            node_children + node_count + 1,
            right_children,
            (right_count + 1) * sizeof(bt_node *)
        );
        for (size_t i = 0; i < right_count + 1; i++) {
            node_children[node_count + 1 + i]->parent = node;
        }
    }
    node->count = node_count + 1 + right_count;

    memmove(
        bt_key(tree, parent, index),
        bt_ckey(tree, parent, index + 1),
        (parent_count - index - 1) * tree->key_size
    );
    if (tree->value_size > 0) {
        memmove(
            bt_value(tree, parent, index),
            bt_value(tree, parent, index + 1),
            (parent_count - index - 1) * tree->value_size
        );
    }
    memmove(
        bt_children(parent) + index + 1,
        bt_children(parent) + index + 2,
        (parent_count - index - 1) * sizeof(bt_node *)
    );
    parent->count = parent_count - 1;
    free(right);
}

static void bt_rebalance_after_delete(ds_b_tree *tree, bt_node *node) {
    while (node != tree->root && node->count < tree->min_keys) {
        bt_node *parent = node->parent;
        size_t index = bt_child_index(parent, node);
        bt_node **children = bt_children(parent);
        size_t children_count = parent->count + 1;
        bt_node *left = index > 0 ? children[index - 1] : nullptr;
        bt_node *right = index + 1 < children_count ? children[index + 1] : nullptr;

        if (left != nullptr && left->count > tree->min_keys) {
            bt_borrow_left(tree, parent, index, node, left);
            return;
        }
        if (right != nullptr && right->count > tree->min_keys) {
            bt_borrow_right(tree, parent, index, node, right);
            return;
        }
        if (left != nullptr) {
            bt_merge_left(tree, parent, index, left, node);
            node = parent;
        } else {
            bt_merge_right(tree, parent, index, node, right);
            node = parent;
        }
    }
}

static void bt_collapse_root(ds_b_tree *tree) {
    while (tree->root != nullptr) {
        bt_node *root = tree->root;
        if (root->is_leaf) {
            if (root->count == 0) {
                free(root);
                tree->root = nullptr;
            }
            return;
        }
        if (root->count == 0) {
            bt_node *child = bt_children(root)[0];
            child->parent = nullptr;
            tree->root = child;
            free(root);
            continue;
        }
        return;
    }
}

static void bt_delete_leaf_entry(ds_b_tree *tree, bt_node *leaf, size_t index) {
    bt_remove_key(tree, leaf, index);
    tree->len--;
    if (leaf->parent != nullptr && leaf->count < tree->min_keys) {
        bt_rebalance_after_delete(tree, leaf);
    }
    bt_collapse_root(tree);
}

bool ds_b_tree_erase(ds_b_tree *tree, const void *key) {
    assert(tree != nullptr);
    assert(key != nullptr);

    size_t index = 0;
    bt_node *node = bt_find_node(tree, key, &index);
    if (node == nullptr) {
        return false;
    }
    if (node->is_leaf) {
        bt_delete_leaf_entry(tree, node, index);
        return true;
    }

    bt_node *predecessor = bt_children(node)[index];
    while (!predecessor->is_leaf) {
        predecessor = bt_children(predecessor)[predecessor->count];
    }
    size_t predecessor_index = predecessor->count - 1;
    memcpy(bt_key(tree, node, index), bt_ckey(tree, predecessor, predecessor_index), tree->key_size);
    if (tree->value_size > 0) {
        memcpy(
            bt_value(tree, node, index),
            bt_cvalue(tree, predecessor, predecessor_index),
            tree->value_size
        );
    }
    bt_delete_leaf_entry(tree, predecessor, predecessor_index);
    return true;
}

static bool bt_visit_range(
    const ds_b_tree *tree,
    const bt_node *node,
    const void *lower,
    const void *upper,
    ds_b_tree_visit_fn visit,
    void *ctx
) {
    size_t count = node->count;
    if (node->is_leaf) {
        for (size_t i = 0; i < count; i++) {
            const void *key = bt_ckey(tree, node, i);
            if (lower != nullptr && tree->compare(key, lower, tree->ctx) < 0) {
                continue;
            }
            if (upper != nullptr && tree->compare(key, upper, tree->ctx) >= 0) {
                return true;
            }
            const void *value = tree->value_size > 0 ? bt_cvalue(tree, node, i) : nullptr;
            if (!visit(key, value, ctx)) {
                return false;
            }
        }
        return true;
    }

    bt_node *const *children = bt_cchildren(node);
    for (size_t i = 0; i <= count; i++) {
        bool child_may_intersect = true;
        if (lower != nullptr && i < count) {
            int order = tree->compare(bt_ckey(tree, node, i), lower, tree->ctx);
            if (order <= 0) {
                child_may_intersect = false;
            }
        }
        if (upper != nullptr && i > 0) {
            int order = tree->compare(bt_ckey(tree, node, i - 1), upper, tree->ctx);
            if (order >= 0) {
                child_may_intersect = false;
            }
        }
        if (child_may_intersect
            && !bt_visit_range(tree, children[i], lower, upper, visit, ctx)) {
            return false;
        }
        if (i < count) {
            const void *key = bt_ckey(tree, node, i);
            if (lower != nullptr && tree->compare(key, lower, tree->ctx) < 0) {
                continue;
            }
            if (upper != nullptr && tree->compare(key, upper, tree->ctx) >= 0) {
                return true;
            }
            const void *value = tree->value_size > 0 ? bt_cvalue(tree, node, i) : nullptr;
            if (!visit(key, value, ctx)) {
                return false;
            }
        }
    }
    return true;
}

bool ds_b_tree_for_each_range(
    const ds_b_tree *tree,
    const void *lower,
    const void *upper,
    ds_b_tree_visit_fn visit,
    void *ctx
) {
    assert(tree != nullptr);
    assert(visit != nullptr);
    if (tree->root == nullptr) {
        return true;
    }
    return bt_visit_range(tree, tree->root, lower, upper, visit, ctx);
}

bool ds_b_tree_for_each(
    const ds_b_tree *tree, ds_b_tree_visit_fn visit, void *ctx
) {
    return ds_b_tree_for_each_range(tree, nullptr, nullptr, visit, ctx);
}

static void bt_free_node(bt_node *node) {
    if (!node->is_leaf) {
        bt_node **children = bt_children(node);
        for (size_t i = 0; i <= node->count; i++) {
            bt_free_node(children[i]);
        }
    }
    free(node);
}

void ds_b_tree_clear(ds_b_tree *tree) {
    assert(tree != nullptr);
    if (tree->root != nullptr) {
        bt_free_node(tree->root);
    }
    tree->root = nullptr;
    tree->len = 0;
}

void ds_b_tree_free(ds_b_tree *tree) {
    assert(tree != nullptr);
    ds_b_tree_clear(tree);
    *tree = (ds_b_tree){0};
}

size_t ds_b_tree_len(const ds_b_tree *tree) {
    assert(tree != nullptr);
    return tree->len;
}

bool ds_b_tree_is_empty(const ds_b_tree *tree) {
    assert(tree != nullptr);
    return tree->len == 0;
}
