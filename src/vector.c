#include "ds-c/vector.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ds-c/status.h"

static constexpr size_t vector_initial_capacity = 8;

/* Keep capacity within both size_t byte sizes and PTRDIFF_MAX pointer differences. */
static size_t vector_capacity_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static enum ds_status vector_set_capacity(struct ds_vector *v, size_t new_cap) {
    if (new_cap == v->cap) {
        return DS_OK;
    }
    if (new_cap > vector_capacity_limit()) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_bytes = 0;
    if (ckd_mul(&new_bytes, new_cap, sizeof(int32_t))) {
        return DS_ERR_OVERFLOW;
    }
    if (new_cap == 0) {
        free(v->data);
        v->data = nullptr;
        v->cap = 0;
        return DS_OK;
    }

    int32_t *new_data = nullptr;
    if (v->data == nullptr) {
        new_data = malloc(new_bytes);
    } else {
        new_data = realloc(v->data, new_bytes);
    }
    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    v->data = new_data;
    v->cap = new_cap;
    return DS_OK;
}

void ds_vector_init(struct ds_vector *v) {
    assert(v != nullptr);

    v->data = nullptr;
    v->len = 0;
    v->cap = 0;
}

void ds_vector_free(struct ds_vector *v) {
    assert(v != nullptr);

    free(v->data);
    *v = (struct ds_vector){ .data = nullptr, .len = 0, .cap = 0 };
}

enum ds_status ds_vector_reserve(struct ds_vector *v, size_t min_cap) {
    assert(v != nullptr);
    if (min_cap <= v->cap) {
        return DS_OK;
    }

    size_t max_cap = vector_capacity_limit();
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = v->cap == 0 ? vector_initial_capacity : v->cap;
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    while (new_cap < min_cap) {
        if (new_cap > max_cap / 2) {
            new_cap = min_cap;
            break;
        }
        new_cap *= 2;
    }
    return vector_set_capacity(v, new_cap);
}

enum ds_status ds_vector_shrink_to_fit(struct ds_vector *v) {
    assert(v != nullptr);
    if (v->len == v->cap) {
        return DS_OK;
    }
    return vector_set_capacity(v, v->len);
}

enum ds_status ds_vector_resize(struct ds_vector *v, size_t new_len, int32_t value) {
    assert(v != nullptr);
    if (new_len <= v->len) {
        v->len = new_len;
        return DS_OK;
    }

    enum ds_status st = ds_vector_reserve(v, new_len);
    if (st != DS_OK) {
        return st;
    }
    for (size_t i = v->len; i < new_len; i++) {
        v->data[i] = value;
    }
    v->len = new_len;
    return DS_OK;
}

enum ds_status ds_vector_insert(struct ds_vector *v, size_t index, int32_t value) {
    assert(v != nullptr);
    assert(index <= v->len);

    size_t new_len = 0;
    if (ckd_add(&new_len, v->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    enum ds_status st = ds_vector_reserve(v, new_len);
    if (st != DS_OK) {
        return st;
    }

    if (index < v->len) {
        memmove(v->data + index + 1, v->data + index, (v->len - index) * sizeof(int32_t));
    }
    v->data[index] = value;
    v->len = new_len;
    return DS_OK;
}

enum ds_status ds_vector_push(struct ds_vector *v, int32_t value) {
    assert(v != nullptr);
    return ds_vector_insert(v, v->len, value);
}

void ds_vector_set(struct ds_vector *v, size_t index, int32_t value) {
    assert(v != nullptr);
    assert(index < v->len);
    v->data[index] = value;
}

int32_t ds_vector_get(const struct ds_vector *v, size_t index) {
    assert(v != nullptr);
    assert(index < v->len);
    return v->data[index];
}

int32_t ds_vector_remove(struct ds_vector *v, size_t index) {
    assert(v != nullptr);
    assert(index < v->len);

    int32_t removed = v->data[index];
    size_t tail = v->len - index - 1;
    if (tail > 0) {
        memmove(v->data + index, v->data + index + 1, tail * sizeof(int32_t));
    }
    v->len--;
    return removed;
}
