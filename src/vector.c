#include <assert.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/vector.h"

static ds_status vector_set_capacity(ds_vector *v, size_t new_cap) {
    if (new_cap == v->cap) {
        return DS_OK;
    }
    if (new_cap > ds_capacity_limit(v->elem_size)) {
        return DS_ERR_OVERFLOW;
    }

    size_t old_bytes = 0;
    size_t new_bytes = 0;
    if (!ds_checked_size_mul(v->cap, v->elem_size, &old_bytes) ||
        !ds_checked_size_mul(new_cap, v->elem_size, &new_bytes)) {
        return DS_ERR_OVERFLOW;
    }
    if (new_cap == 0) {
        if (v->data != nullptr) {
            v->alloc.free(v->alloc.ctx, v->data, old_bytes);
        }
        v->data = nullptr;
        v->cap = 0;
        return DS_OK;
    }

    void *new_data = nullptr;

    if (v->data == nullptr) {
        new_data = v->alloc.alloc(v->alloc.ctx, new_bytes);
    } else if (v->alloc.realloc != nullptr) {
        new_data = v->alloc.realloc(v->alloc.ctx, v->data, old_bytes, new_bytes);
    } else {
        new_data = v->alloc.alloc(v->alloc.ctx, new_bytes);
        if (new_data != nullptr) {
            memcpy(new_data, v->data, v->len * v->elem_size);
            v->alloc.free(v->alloc.ctx, v->data, old_bytes);
        }
    }

    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    v->data = new_data;
    v->cap = new_cap;
    return DS_OK;
}

void ds_vector_init(ds_vector *v, size_t elem_size, const ds_allocator *alloc) {
    assert(v != nullptr);
    assert(elem_size > 0);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    v->data = nullptr;
    v->len = 0;
    v->cap = 0;
    v->elem_size = elem_size;
    v->alloc = *alloc;
}

void ds_vector_free(ds_vector *v) {
    assert(v != nullptr);
    if (v->data != nullptr) {
        v->alloc.free(v->alloc.ctx, v->data, v->cap * v->elem_size);
    }
    memset(v, 0, sizeof(*v));
}

void ds_vector_clear(ds_vector *v) {
    assert(v != nullptr);
    v->len = 0;
}

size_t ds_vector_len(const ds_vector *v) {
    assert(v != nullptr);
    return v->len;
}

size_t ds_vector_cap(const ds_vector *v) {
    assert(v != nullptr);
    return v->cap;
}

bool ds_vector_is_empty(const ds_vector *v) {
    assert(v != nullptr);
    return v->len == 0;
}

ds_status ds_vector_reserve(ds_vector *v, size_t min_cap) {
    assert(v != nullptr);
    if (min_cap <= v->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_capacity_limit(v->elem_size);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = v->cap == 0 ? 8 : v->cap;
    if (new_cap > max_cap) {
        new_cap = max_cap;
    }
    while (new_cap < min_cap) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(new_cap, 2, &doubled) || doubled > max_cap) {
            new_cap = min_cap;
            break;
        }
        new_cap = doubled;
    }

    return vector_set_capacity(v, new_cap);
}

ds_status ds_vector_shrink_to_fit(ds_vector *v) {
    assert(v != nullptr);
    if (v->len == v->cap) {
        return DS_OK;
    }
    return vector_set_capacity(v, v->len);
}

ds_status ds_vector_resize(ds_vector *v, size_t new_len, const void *value) {
    assert(v != nullptr);
    if (new_len <= v->len) {
        v->len = new_len;
        return DS_OK;
    }

    ds_status st = ds_vector_reserve(v, new_len);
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

ds_status ds_vector_insert(ds_vector *v, size_t index, const void *value) {
    assert(v != nullptr);
    assert(value != nullptr);
    assert(index <= v->len);

    size_t new_len = 0;
    if (!ds_checked_size_add(v->len, 1, &new_len)) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = ds_vector_reserve(v, new_len);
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

ds_status ds_vector_push(ds_vector *v, const void *value) {
    assert(v != nullptr);
    return ds_vector_insert(v, v->len, value);
}

void ds_vector_set(ds_vector *v, size_t index, const void *value) {
    assert(v != nullptr);
    assert(value != nullptr);
    assert(index < v->len);
    memcpy((char *)v->data + index * v->elem_size, value, v->elem_size);
}

void *ds_vector_get(const ds_vector *v, size_t index, void *out) {
    assert(v != nullptr);
    assert(out != nullptr);
    assert(index < v->len);
    memcpy(out, (const char *)v->data + index * v->elem_size, v->elem_size);
    return out;
}

void *ds_vector_remove(ds_vector *v, size_t index, void *out) {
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

void *ds_vector_pop(ds_vector *v, void *out) {
    assert(v != nullptr);
    assert(v->len > 0);
    return ds_vector_remove(v, v->len - 1, out);
}

void *ds_vector_at(ds_vector *v, size_t index) {
    assert(v != nullptr);
    assert(index < v->len);
    return (char *)v->data + index * v->elem_size;
}

const void *ds_vector_cat(const ds_vector *v, size_t index) {
    assert(v != nullptr);
    assert(index < v->len);
    return (const char *)v->data + index * v->elem_size;
}

void *ds_vector_data(ds_vector *v) {
    assert(v != nullptr);
    return v->data;
}

const void *ds_vector_cdata(const ds_vector *v) {
    assert(v != nullptr);
    return v->data;
}

void *ds_vector_end(ds_vector *v) {
    assert(v != nullptr);
    if (v->data == nullptr) {
        return nullptr;
    }
    return (char *)v->data + v->len * v->elem_size;
}

const void *ds_vector_cend(const ds_vector *v) {
    assert(v != nullptr);
    if (v->data == nullptr) {
        return nullptr;
    }
    return (const char *)v->data + v->len * v->elem_size;
}
