#ifndef DS_C_BITSET_H
#define DS_C_BITSET_H

#include <stddef.h>
#include <stdint.h>

#include "datastruct/status.h"

/*
 * Dynamic bitset backed by 64-bit words. Caller owns *bs; bs owns its word
 * storage. len is the number of addressable bits and word_count is
 * ceil(len / 64).
 *
 * init creates an empty bitset. resize sets len, preserves lower bits, and
 * zeroes new bits; shrinking discards high bits but keeps them zero if the
 * bitset grows again. resize may move word storage. resize returns
 * DS_ERR_OVERFLOW when the word count or byte count would overflow and
 * DS_ERR_NOMEM when allocation fails; failures leave bs unchanged. Resizing
 * to 0 frees the word storage.
 *
 * set, clear, flip, and test require index < len. clear_all keeps len and
 * storage but zeroes every bit. Bits at indices >= len are always zero.
 * count returns the number of set bits. free is idempotent and zeroes bs.
 *
 * Complexity: init, len, free, set, clear, flip, and test are O(1); resize is
 * O(new_word_count) worst case because new words are zeroed; clear_all and
 * count are O(word_count).
 *
 * The bitset is not thread-safe.
 */
typedef struct ds_bitset {
    /* Owned word storage; nullptr when word_count == 0. */
    uint64_t *words;
    size_t len;
    size_t word_count;
} ds_bitset;

void ds_bitset_init(ds_bitset *bs);

void ds_bitset_free(ds_bitset *bs);

ds_status ds_bitset_resize(ds_bitset *bs, size_t bit_count);

size_t ds_bitset_len(const ds_bitset *bs);

void ds_bitset_clear_all(ds_bitset *bs);

void ds_bitset_set(ds_bitset *bs, size_t index);

void ds_bitset_clear(ds_bitset *bs, size_t index);

void ds_bitset_flip(ds_bitset *bs, size_t index);

bool ds_bitset_test(const ds_bitset *bs, size_t index);

size_t ds_bitset_count(const ds_bitset *bs);

#endif /* DS_C_BITSET_H */
