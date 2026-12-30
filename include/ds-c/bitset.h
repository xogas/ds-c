#ifndef DS_C_BITSET_H
#define DS_C_BITSET_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   word_count == (bit_count + 31) / 32.
 *   words points to word_count uint32_t words, or is nullptr when
 *   word_count == 0.
 *   Bits at indices >= bit_count are zero, including the unused high bits of
 *   the last word.
 *   Bit i lives in words[i / 32] at bit offset i % 32.
 */
struct ds_bitset {
    uint32_t *words;
    size_t word_count;
    size_t bit_count;
};

enum ds_status ds_bitset_init(struct ds_bitset *bitset, size_t bit_count);

void ds_bitset_free(struct ds_bitset *bitset);

void ds_bitset_set(struct ds_bitset *bitset, size_t index);

void ds_bitset_clear(struct ds_bitset *bitset, size_t index);

void ds_bitset_flip(struct ds_bitset *bitset, size_t index);

bool ds_bitset_test(const struct ds_bitset *bitset, size_t index);

void ds_bitset_clear_all(struct ds_bitset *bitset);

void ds_bitset_set_all(struct ds_bitset *bitset);

size_t ds_bitset_count(const struct ds_bitset *bitset);

#endif /* DS_C_BITSET_H */
