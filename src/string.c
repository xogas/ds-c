#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/string.h"

/* True when [src, src_len) intersects s's storage; null src with zero
 * length never overlaps. Uses integer addresses so the comparison is
 * defined even for unrelated objects, and compares distances so a huge
 * src_len cannot wrap the endpoint. */
static bool string_overlaps(const ds_string *s, const char *src, size_t src_len) {
    if (src == nullptr || s->data == nullptr || src_len == 0) {
        return false;
    }
    uintptr_t src_start = (uintptr_t)src;
    uintptr_t store_start = (uintptr_t)s->data;
    uintptr_t store_end = store_start + s->cap;
    if (src_start >= store_end) {
        return false;
    }
    if (src_start >= store_start) {
        return true;
    }
    return (uintptr_t)src_len > store_start - src_start;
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
    *s = (ds_string){0};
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

ds_string_view ds_string_view_of(const ds_string *s) {
    assert(s != nullptr);
    /* Binary-safe: use the stored length, never strlen. */
    ds_string_view view = {.data = ds_string_cdata(s), .len = ds_string_len(s)};
    return view;
}

ds_string_view ds_string_view_from_cstr(const char *src) {
    assert(src != nullptr);
    ds_string_view view = {.data = src, .len = strlen(src)};
    return view;
}

ds_string_view ds_string_view_from_parts(const char *src, size_t src_len) {
    assert(src != nullptr || src_len == 0);
    ds_string_view view = {.data = src, .len = src_len};
    return view;
}

ds_string_view ds_string_view_slice(ds_string_view view, size_t index, size_t count) {
    assert(index <= view.len);
    assert(count <= view.len - index);
    const char *data = view.data;
    if (data != nullptr) {
        data += index;
    }
    ds_string_view sub = {.data = data, .len = count};
    return sub;
}

size_t ds_string_view_len(ds_string_view view) {
    return view.len;
}

bool ds_string_view_is_empty(ds_string_view view) {
    return view.len == 0;
}

const char *ds_string_view_at(ds_string_view view, size_t index) {
    assert(index < view.len);
    return view.data + index;
}

bool ds_string_view_equal(ds_string_view a, ds_string_view b) {
    if (a.len != b.len) {
        return false;
    }
    if (a.len == 0) {
        return true;
    }
    return memcmp(a.data, b.data, a.len) == 0;
}

int ds_string_view_compare(ds_string_view a, ds_string_view b) {
    size_t min_len = a.len < b.len ? a.len : b.len;
    if (min_len > 0) {
        int rc = memcmp(a.data, b.data, min_len);
        if (rc != 0) {
            return rc;
        }
    }
    if (a.len == b.len) {
        return 0;
    }
    return a.len < b.len ? -1 : 1;
}

bool ds_string_view_starts_with(ds_string_view view, ds_string_view prefix) {
    if (prefix.len > view.len) {
        return false;
    }
    if (prefix.len == 0) {
        return true;
    }
    return memcmp(view.data, prefix.data, prefix.len) == 0;
}

bool ds_string_view_ends_with(ds_string_view view, ds_string_view suffix) {
    if (suffix.len > view.len) {
        return false;
    }
    if (suffix.len == 0) {
        return true;
    }
    return memcmp(view.data + view.len - suffix.len, suffix.data, suffix.len) == 0;
}

static bool view_starts_at(ds_string_view view, ds_string_view target, size_t index) {
    return memcmp(view.data + index, target.data, target.len) == 0;
}

bool ds_string_view_index(ds_string_view view, ds_string_view target, size_t *out) {
    assert(out != nullptr);
    if (target.len == 0) {
        *out = 0;
        return true;
    }
    if (target.len > view.len) {
        return false;
    }
    for (size_t i = 0; i <= view.len - target.len; i++) {
        if (view_starts_at(view, target, i)) {
            *out = i;
            return true;
        }
    }
    return false;
}

bool ds_string_view_contains(ds_string_view view, ds_string_view target) {
    size_t index = 0;
    return ds_string_view_index(view, target, &index);
}

size_t ds_string_view_count(ds_string_view view, ds_string_view target) {
    if (target.len == 0) {
        return view.len + 1;
    }
    if (target.len > view.len) {
        return 0;
    }
    size_t count = 0;
    size_t i = 0;
    while (i <= view.len - target.len) {
        if (view_starts_at(view, target, i)) {
            count++;
            i += target.len;
        } else {
            i++;
        }
    }
    return count;
}

static bool view_byte_in(const ds_string_view cutset, unsigned char c) {
    for (size_t i = 0; i < cutset.len; i++) {
        if ((unsigned char)cutset.data[i] == c) {
            return true;
        }
    }
    return false;
}

ds_string_view ds_string_view_trim_left(ds_string_view view, ds_string_view cutset) {
    size_t start = 0;
    while (start < view.len && view_byte_in(cutset, (unsigned char)view.data[start])) {
        start++;
    }
    return ds_string_view_slice(view, start, view.len - start);
}

ds_string_view ds_string_view_trim_right(ds_string_view view, ds_string_view cutset) {
    size_t end = view.len;
    while (end > 0 && view_byte_in(cutset, (unsigned char)view.data[end - 1])) {
        end--;
    }
    return ds_string_view_slice(view, 0, end);
}

ds_string_view ds_string_view_trim(ds_string_view view, ds_string_view cutset) {
    return ds_string_view_trim_right(ds_string_view_trim_left(view, cutset), cutset);
}
