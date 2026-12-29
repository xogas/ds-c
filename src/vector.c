#include "ds-c/vector.h"

#include <assert.h>
#include <stdckdint.h>
#include <stdlib.h>
#include <string.h>

#include "ds-c/status.h"
#include "internal.h"

static enum ds_status vector_set_capacity(struct ds_vector *v, size_t new_cap) {
    if (new_cap == v->cap) {
        return DS_OK;
    }
    if (new_cap > ds_internal_capacity_limit(v->elem_size)) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_bytes = 0;
    if (ckd_mul(&new_bytes, new_cap, v->elem_size)) {
        return DS_ERR_OVERFLOW;
    }
    if (new_cap == 0) {
        free(v->data);
        v->data = nullptr;
        v->cap = 0;
        return DS_OK;
    }

    void *new_data = nullptr;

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

void ds_vector_init(struct ds_vector *v, size_t elem_size) {
    assert(v != nullptr);
    assert(elem_size > 0);

    v->data = nullptr;
    v->len = 0;
    v->cap = 0;
    v->elem_size = elem_size;
}

void ds_vector_free(struct ds_vector *v) {
    assert(v != nullptr);
    free(v->data);
    memset(v, 0, sizeof(*v));
}

size_t ds_vector_len(const struct ds_vector *v) {
    assert(v != nullptr);
    return v->len;
}

size_t ds_vector_cap(const struct ds_vector *v) {
    assert(v != nullptr);
    return v->cap;
}

enum ds_status ds_vector_reserve(struct ds_vector *v, size_t min_cap) {
    assert(v != nullptr);
    if (min_cap <= v->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_internal_capacity_limit(v->elem_size);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = ds_internal_grow_capacity(v->cap, 8, min_cap, max_cap);

    return vector_set_capacity(v, new_cap);
}

enum ds_status ds_vector_shrink_to_fit(struct ds_vector *v) {
    assert(v != nullptr);
    if (v->len == v->cap) {
        return DS_OK;
    }
    return vector_set_capacity(v, v->len);
}

enum ds_status ds_vector_resize(struct ds_vector *v, size_t new_len, const void *value) {
    assert(v != nullptr);
    if (new_len <= v->len) {
        v->len = new_len;
        return DS_OK;
    }

    enum ds_status st = ds_vector_reserve(v, new_len);
    if (st != DS_OK) {
        return st;
    }

    char *dst = (char *)v->data + v->len * v->elem_size;
    size_t count = new_len - v->len;
    if (value == nullptr) {
        memset(dst, 0, count * v->elem_size);
    } else {
        for (size_t i = 0; i < count; i++) {
            memcpy(dst + i * v->elem_size, value, v->elem_size);
        }
    }
    v->len = new_len;
    return DS_OK;
}

enum ds_status ds_vector_insert(struct ds_vector *v, size_t index, const void *value) {
    assert(v != nullptr);
    assert(value != nullptr);
    assert(index <= v->len);

    size_t new_len = 0;
    if (ckd_add(&new_len, v->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    enum ds_status st = ds_vector_reserve(v, new_len);
    if (st != DS_OK) {
        return st;
    }

    char *base = (char *)v->data;
    size_t es = v->elem_size;
    memmove(base + (index + 1) * es, base + index * es, (v->len - index) * es);
    memcpy(base + index * es, value, es);
    v->len++;
    return DS_OK;
}

enum ds_status ds_vector_push(struct ds_vector *v, const void *value) {
    assert(v != nullptr);
    return ds_vector_insert(v, v->len, value);
}

void ds_vector_set(struct ds_vector *v, size_t index, const void *value) {
    assert(v != nullptr);
    assert(value != nullptr);
    assert(index < v->len);
    memcpy((char *)v->data + index * v->elem_size, value, v->elem_size);
}

void *ds_vector_get(const struct ds_vector *v, size_t index, void *out) {
    assert(v != nullptr);
    assert(out != nullptr);
    assert(index < v->len);
    memcpy(out, (const char *)v->data + index * v->elem_size, v->elem_size);
    return out;
}

void *ds_vector_remove(struct ds_vector *v, size_t index, void *out) {
    assert(v != nullptr);
    assert(out != nullptr);
    assert(index < v->len);

    char *base = (char *)v->data;
    size_t es = v->elem_size;
    memcpy(out, base + index * es, es);
    memmove(base + index * es, base + (index + 1) * es, (v->len - index - 1) * es);
    v->len--;
    return out;
}

void *ds_vector_data(struct ds_vector *v) {
    assert(v != nullptr);
    return v->data;
}

const void *ds_vector_cdata(const struct ds_vector *v) {
    assert(v != nullptr);
    return v->data;
}
