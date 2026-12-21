#include <assert.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/string.h"

/* True when [src, src_len) intersects s's storage; null src with zero
 * length never overlaps. */
static bool string_overlaps(const ds_string *s, const char *src, size_t src_len) {
    if (src == nullptr || s->data == nullptr || src_len == 0) {
        return false;
    }
    const char *src_end = src + src_len;
    const char *store_end = s->data + s->cap;
    return src < store_end && s->data < src_end;
}

/* Grows storage to at least min_cap bytes; preserves len bytes; strong
 * guarantee. */
static ds_status string_reserve_storage(ds_string *s, size_t min_cap) {
    if (min_cap <= s->cap) {
        return DS_OK;
    }

    size_t max_cap = ds_capacity_limit(1);
    if (min_cap > max_cap) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_cap = s->cap == 0 ? 8 : s->cap;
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

    void *new_data = nullptr;
    if (s->data == nullptr) {
        new_data = s->alloc.alloc(s->alloc.ctx, new_cap);
    } else if (s->alloc.realloc != nullptr) {
        new_data = s->alloc.realloc(s->alloc.ctx, s->data, s->cap, new_cap);
    } else {
        new_data = s->alloc.alloc(s->alloc.ctx, new_cap);
        if (new_data != nullptr) {
            memcpy(new_data, s->data, s->len);
            s->alloc.free(s->alloc.ctx, s->data, s->cap);
        }
    }

    if (new_data == nullptr) {
        return DS_ERR_NOMEM;
    }
    s->data = new_data;
    s->cap = new_cap;
    return DS_OK;
}

void ds_string_init(ds_string *s, const ds_allocator *alloc) {
    assert(s != nullptr);

    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    s->data = nullptr;
    s->len = 0;
    s->cap = 0;
    s->alloc = *alloc;
}

void ds_string_free(ds_string *s) {
    assert(s != nullptr);
    if (s->data != nullptr) {
        s->alloc.free(s->alloc.ctx, s->data, s->cap);
    }
    memset(s, 0, sizeof(*s));
}

void ds_string_clear(ds_string *s) {
    assert(s != nullptr);
    s->len = 0;
}

size_t ds_string_len(const ds_string *s) {
    assert(s != nullptr);
    return s->len;
}

size_t ds_string_cap(const ds_string *s) {
    assert(s != nullptr);
    return s->cap;
}

bool ds_string_is_empty(const ds_string *s) {
    assert(s != nullptr);
    return s->len == 0;
}

ds_status ds_string_reserve(ds_string *s, size_t min_cap) {
    assert(s != nullptr);
    return string_reserve_storage(s, min_cap);
}

ds_status ds_string_assign(ds_string *s, const char *src, size_t src_len) {
    assert(s != nullptr);
    assert(src != nullptr || src_len == 0);
    assert(!string_overlaps(s, src, src_len));

    ds_status st = string_reserve_storage(s, src_len);
    if (st != DS_OK) {
        return st;
    }
    if (src_len > 0) {
        memcpy(s->data, src, src_len);
    }
    s->len = src_len;
    return DS_OK;
}

ds_status ds_string_append(ds_string *s, const char *src, size_t src_len) {
    assert(s != nullptr);
    assert(src != nullptr || src_len == 0);
    assert(!string_overlaps(s, src, src_len));

    if (src_len > ds_capacity_limit(1) - s->len) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = string_reserve_storage(s, s->len + src_len);
    if (st != DS_OK) {
        return st;
    }
    if (src_len > 0) {
        memcpy(s->data + s->len, src, src_len);
    }
    s->len += src_len;
    return DS_OK;
}

ds_status ds_string_insert(ds_string *s, size_t index, const char *src, size_t src_len) {
    assert(s != nullptr);
    assert(src != nullptr || src_len == 0);
    assert(index <= s->len);
    assert(!string_overlaps(s, src, src_len));

    if (src_len > ds_capacity_limit(1) - s->len) {
        return DS_ERR_OVERFLOW;
    }
    ds_status st = string_reserve_storage(s, s->len + src_len);
    if (st != DS_OK) {
        return st;
    }

    if (s->len > index) {
        memmove(s->data + index + src_len, s->data + index, s->len - index);
    }
    if (src_len > 0) {
        memcpy(s->data + index, src, src_len);
    }
    s->len += src_len;
    return DS_OK;
}

void ds_string_remove(ds_string *s, size_t index, size_t count) {
    assert(s != nullptr);
    assert(index <= s->len);
    assert(count <= s->len - index);
    if (count == 0) {
        return;
    }
    assert(s->data != nullptr);

    memmove(s->data + index, s->data + index + count, s->len - index - count);
    s->len -= count;
}

void ds_string_truncate(ds_string *s, size_t tail) {
    assert(s != nullptr);
    assert(tail <= s->len);
    s->len -= tail;
}

char *ds_string_at(ds_string *s, size_t index) {
    assert(s != nullptr);
    assert(s->data != nullptr);
    assert(index < s->len);
    return s->data + index;
}

const char *ds_string_cat(const ds_string *s, size_t index) {
    assert(s != nullptr);
    assert(s->data != nullptr);
    assert(index < s->len);
    return s->data + index;
}

char *ds_string_data(ds_string *s) {
    assert(s != nullptr);
    return s->data;
}

const char *ds_string_cdata(const ds_string *s) {
    assert(s != nullptr);
    return s->data;
}
