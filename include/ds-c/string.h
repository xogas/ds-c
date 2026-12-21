#ifndef DS_C_STRING_H
#define DS_C_STRING_H

#include <stddef.h>

#include "allocator.h"
#include "status.h"
#include "string_view.h"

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

#endif /* DS_C_STRING_H */
