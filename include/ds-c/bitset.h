#ifndef DS_C_BITSET_H
#define DS_C_BITSET_H

#include <stddef.h>
#include <stdint.h>

#include "allocator.h"
#include "status.h"

/*
 * Growable bitset.
 *
 * Length and capacity are in bits; capacity is a multiple of 64 bits. Bits in
 * [len, cap) are always zero. Capacity is limited to the largest multiple of
 * 64 bits not exceeding PTRDIFF_MAX bits. reserve may round capacity up;
 * resize adjusts len without shrinking capacity.
 *
 * The bitset owns its word storage; the caller owns ds_bitset itself. No
 * element cleanup applies. Storage moves on growth; the API returns no
 * borrowed pointers. Allocation failure leaves len, cap, contents, and
 * ownership unchanged. Direct writes through words must preserve bits
 * [len, cap) equal to zero.
 *
 * set, clear, toggle, and test require index < len. count and find_next scan
 * bits in [0, len). find_next reports "not found" with false and leaves out
 * unchanged. clear_all clears addressable bits and preserves len and cap.
 *
 * Complexity: init, free, set, clear, toggle, and test are O(1); count,
 * clear_all, and find_next are O(len / 64) worst case; resize and reserve
 * are O(cap / 64) worst case when storage changes.
 *
 * Thread safety: not thread-safe. Concurrent access to the same bitset
 * requires external synchronization. Separate bitsets may be used concurrently
 * only if allocator callbacks and shared contexts are safe.
 */
typedef struct ds_bitset {
    /* Owned word storage; nullptr when cap == 0. */
    uint64_t *words;
    size_t len;
    size_t cap;
    ds_allocator alloc;
} ds_bitset;

/* Inits non-null b to an empty bitset; copies alloc; nullptr = default. */
void ds_bitset_init(ds_bitset *b, const ds_allocator *alloc);

/* Frees storage and resets b to an empty state; idempotent; caller owns b. */
void ds_bitset_free(ds_bitset *b);

/* Returns the bit length. */
size_t ds_bitset_len(const ds_bitset *b);

/* Returns the allocated capacity in bits. */
size_t ds_bitset_cap(const ds_bitset *b);

/* Returns true when len is 0. */
bool ds_bitset_is_empty(const ds_bitset *b);

/* Ensures cap >= min_bits, rounding up; may allocate; over-limit ->
 * DS_ERR_OVERFLOW; b unchanged on failure. */
ds_status ds_bitset_reserve(ds_bitset *b, size_t min_bits);

/* Sets len to new_len; may allocate; new bits are zero and bits at or beyond
 * new_len are cleared; over-limit -> DS_ERR_OVERFLOW; b unchanged on
 * failure. */
ds_status ds_bitset_resize(ds_bitset *b, size_t new_len);

/* Clears all bits at indices < len; len and cap are unchanged. */
void ds_bitset_clear_all(ds_bitset *b);

/* Sets index < len to 1. */
void ds_bitset_set(ds_bitset *b, size_t index);

/* Sets index < len to 0. */
void ds_bitset_clear(ds_bitset *b, size_t index);

/* Flips index < len. */
void ds_bitset_toggle(ds_bitset *b, size_t index);

/* Returns true when index < len is set. */
bool ds_bitset_test(const ds_bitset *b, size_t index);

/* Returns the number of set bits in [0, len). */
size_t ds_bitset_count(const ds_bitset *b);

/* Finds the least set bit at index >= start and < len; stores it in non-null
 * out and returns true, or returns false with out unchanged. start >= len
 * returns false. */
bool ds_bitset_find_next(const ds_bitset *b, size_t start, size_t *out);

#endif /* DS_C_BITSET_H */
