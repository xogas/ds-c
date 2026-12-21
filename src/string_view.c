#include <assert.h>
#include <string.h>

#include "ds-c/status.h"
#include "ds-c/string.h"
#include "ds-c/string_view.h"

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
