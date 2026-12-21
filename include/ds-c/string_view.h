#ifndef DS_C_STRING_VIEW_H
#define DS_C_STRING_VIEW_H

#include <stddef.h>

#include "status.h"

/* Borrowed view of a ds_string's storage; the type is defined in
 * ds-c/string.h, which includes this header. */
typedef struct ds_string ds_string;

/*
 * Non-owning, read-only byte string view.
 *
 * ds_string_view is a borrowed (ptr, len) pair: it never allocates, never
 * frees, and never mutates the bytes it points to. It is binary-safe:
 * embedded NUL bytes are allowed and len is authoritative. Views are
 * value objects; passing them by value copies the pair, not the bytes.
 *
 * Lifetime: a view is a snapshot of the bytes it was created from; it is
 * valid only while those bytes exist. A view of a ds_string's storage
 * dies on that string's mutation or free (see ds-c/string.h). Views are
 * returned and passed by value; nothing needs freeing.
 *
 * Null rule: data may be null only when len == 0. Constructors assert
 * this contract like other library precondition violations; they never
 * allocate and never fail.
 *
 * Search: finding nothing is an expected outcome, not an error; index
 * reports it through bool and an output parameter, and count returns 0.
 *
 * Complexity: from_cstr is O(n) in the C-string length; from_parts, of,
 * len, is_empty, at, and slice are O(1). equal, compare, starts_with, and
 * ends_with are O(bytes examined). index, contains, count, and the trim
 * functions are O(n*m) worst case, where n is view.len and m is target.len
 * or cutset.len.
 *
 * Thread safety: views themselves are immutable value objects and safe
 * to share across threads; the safety of concurrent reads follows the
 * safety of reading the underlying bytes.
 */
typedef struct ds_string_view {
    /* Borrowed bytes; null only when len == 0. */
    const char *data;
    /* Byte count starting at data; may be 0. */
    size_t len;
} ds_string_view;

/* Creates a view of a ds_string's bytes with its stored length;
 * binary-safe; borrowed; s must be non-null. */
ds_string_view ds_string_view_of(const ds_string *s);

/* Creates a view of strlen(src); borrowed; src must be non-null. */
ds_string_view ds_string_view_from_cstr(const char *src);

/* Creates a view of src[0..src_len); borrowed; src may be null only
 * when src_len == 0. */
ds_string_view ds_string_view_from_parts(const char *src, size_t src_len);

/* Creates a view of view[index..index + count); index <= view.len and
 * count <= view.len - index must hold. */
ds_string_view ds_string_view_slice(ds_string_view view, size_t index, size_t count);

/* Returns the byte count of view. */
size_t ds_string_view_len(ds_string_view view);

/* Returns true when view contains no bytes. */
bool ds_string_view_is_empty(ds_string_view view);

/* Returns borrowed pointer to byte index < view.len. */
const char *ds_string_view_at(ds_string_view view, size_t index);

/* Returns true when both views hold identical bytes; empty views are
 * equal regardless of their pointers. */
bool ds_string_view_equal(ds_string_view a, ds_string_view b);

/* Three-way byte-wise comparison: negative when a < b, zero when equal,
 * positive when a > b; a shorter prefix orders first. */
int ds_string_view_compare(ds_string_view a, ds_string_view b);

/* Returns true when view starts with prefix. */
bool ds_string_view_starts_with(ds_string_view view, ds_string_view prefix);

/* Returns true when view ends with suffix. */
bool ds_string_view_ends_with(ds_string_view view, ds_string_view suffix);

/* Reports through found whether target occurs in view and through out
 * the byte index of its first occurrence; out is written only when
 * found; out must be non-null. */
bool ds_string_view_index(ds_string_view view, ds_string_view target, size_t *out);

/* Returns true when target occurs as a substring of view. */
bool ds_string_view_contains(ds_string_view view, ds_string_view target);

/* Returns the number of non-overlapping occurrences of target in view;
 * an empty target counts view.len + 1. */
size_t ds_string_view_count(ds_string_view view, ds_string_view target);

/* Returns a view with all leading and trailing bytes in cutset removed;
 * cutset may be empty, returning view unchanged. */
ds_string_view ds_string_view_trim(ds_string_view view, ds_string_view cutset);

/* Returns a view with all leading bytes in cutset removed. */
ds_string_view ds_string_view_trim_left(ds_string_view view, ds_string_view cutset);

/* Returns a view with all trailing bytes in cutset removed. */
ds_string_view ds_string_view_trim_right(ds_string_view view, ds_string_view cutset);

#endif /* DS_C_STRING_VIEW_H */
