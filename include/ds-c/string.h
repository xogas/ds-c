#ifndef DS_C_STRING_H
#define DS_C_STRING_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"

/*
 * Owned, binary-safe byte string.
 *
 * ds_string owns its storage and keeps an explicit length. It is a plain
 * byte buffer: no trailing NUL is maintained, embedded NUL bytes are
 * allowed, every operation is length-driven, and no character encoding
 * is interpreted. To hand the bytes to a NUL-terminated C interface,
 * copy them out and terminate at the call site.
 *
 * Empty representation: init and free leave data == nullptr with cap == 0;
 * operations that need storage allocate on first use. The data accessors
 * return nullptr for that state. clear keeps storage.
 *
 * Capacity is limited to min(SIZE_MAX, PTRDIFF_MAX). Requests beyond the
 * limit fail with DS_ERR_OVERFLOW. reserve may round capacity up: growth
 * starts at 8 bytes and doubles.
 *
 * Ownership: ds_string owns its storage; src pointers are borrowed and
 * never stored. src may be null only when the matching length is 0, and
 * value pointers passed to assign, append, and insert may not overlap the
 * string's own storage; copy to a temporary to append from the string
 * itself. Every mutating operation writes the length last; on failure the
 * string is unchanged and still valid.
 *
 * Complexity (excluding allocator callbacks): init, free, clear, len, cap,
 * is_empty, at, cat, data, cdata, and truncate are O(1); remove is
 * O(len - index); assign and append are O(src_len) plus reserve; insert is
 * O(src_len + (len - index)) plus reserve; reserve is O(cap) worst case.
 *
 * Thread safety: not thread-safe. Concurrent access to the same string
 * requires external synchronization. Separate strings may be used
 * concurrently only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_string {
    /* Owned byte storage; nullptr when cap == 0; holds len bytes. */
    char *data;
    /* Byte count; cap > 0 implies len <= cap. */
    size_t len;
    /* Allocated byte count; 0 while data is null. */
    size_t cap;
    ds_allocator alloc;
} ds_string;

/* Inits non-null s to an empty string; copies alloc; nullptr = default. */
void ds_string_init(ds_string *s, const ds_allocator *alloc);

/* Frees storage and resets s to an empty state; idempotent; caller owns s. */
void ds_string_free(ds_string *s);

/* Sets len to 0 without freeing storage. */
void ds_string_clear(ds_string *s);

/* Returns the byte count. */
size_t ds_string_len(const ds_string *s);

/* Returns allocated capacity in bytes. */
size_t ds_string_cap(const ds_string *s);

/* Returns true when s contains no bytes. */
bool ds_string_is_empty(const ds_string *s);

/* Ensures cap >= min_cap in bytes, rounding up; over-limit ->
 * DS_ERR_OVERFLOW; s unchanged on failure. */
ds_status ds_string_reserve(ds_string *s, size_t min_cap);

/* Replaces all bytes with src[0..src_len); borrowed; may not overlap
 * s's storage; fails unchanged. */
ds_status ds_string_assign(ds_string *s, const char *src, size_t src_len);

/* Appends src[0..src_len); borrowed; may not overlap s's storage;
 * fails unchanged. */
ds_status ds_string_append(ds_string *s, const char *src, size_t src_len);

/* Inserts src[0..src_len) at byte index <= len, shifting the tail;
 * borrowed; may not overlap s's storage; fails unchanged. */
ds_status ds_string_insert(ds_string *s, size_t index, const char *src, size_t src_len);

/* Removes count bytes starting at index; index + count <= len; shifts
 * the tail. */
void ds_string_remove(ds_string *s, size_t index, size_t count);

/* Sets len to len - tail; tail <= len; keeps capacity. */
void ds_string_truncate(ds_string *s, size_t tail);

/* Returns borrowed writable pointer to byte index < len; until
 * realloc/free. */
char *ds_string_at(ds_string *s, size_t index);

/* Returns borrowed const pointer to byte index < len; until mutation. */
const char *ds_string_cat(const ds_string *s, size_t index);

/* Returns borrowed writable storage, or nullptr when cap == 0; until
 * realloc/free. */
char *ds_string_data(ds_string *s);

/* Returns borrowed const storage, or nullptr when cap == 0; until
 * mutation. */
const char *ds_string_cdata(const ds_string *s);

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
 * dies on that string's mutation or free. Views are returned and passed
 * by value; nothing needs freeing.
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

#endif /* DS_C_STRING_H */
