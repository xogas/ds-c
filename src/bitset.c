#include "ds-c/bitset.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static constexpr size_t bitset_word_bits = 32;

enum ds_status ds_bitset_init(struct ds_bitset *bitset, size_t bit_count) {
    assert(bitset != nullptr);
    size_t rounded = 0;
    if (ckd_add(&rounded, bit_count, bitset_word_bits - 1)) {
        return DS_ERR_OVERFLOW;
    }
    size_t word_count = rounded / bitset_word_bits;
    size_t bytes = 0;
    if (ckd_mul(&bytes, word_count, sizeof(uint32_t))) {
        return DS_ERR_OVERFLOW;
    }
    if (bytes > (size_t)PTRDIFF_MAX) {
        return DS_ERR_OVERFLOW;
    }

    uint32_t *words = nullptr;
    if (word_count > 0) {
        words = malloc(bytes);
        if (words == nullptr) {
            return DS_ERR_NOMEM;
        }
        for (size_t i = 0; i < word_count; i++) {
            words[i] = 0;
        }
    }

    bitset->words = words;
    bitset->word_count = word_count;
    bitset->bit_count = bit_count;
    return DS_OK;
}

void ds_bitset_free(struct ds_bitset *bitset) {
    assert(bitset != nullptr);
    free(bitset->words);
    *bitset = (struct ds_bitset){ .words = nullptr, .word_count = 0, .bit_count = 0 };
}

void ds_bitset_set(struct ds_bitset *bitset, size_t index) {
    assert(bitset != nullptr);
    assert(index < bitset->bit_count);
    bitset->words[index / bitset_word_bits] |= UINT32_C(1) << (index % bitset_word_bits);
}

void ds_bitset_clear(struct ds_bitset *bitset, size_t index) {
    assert(bitset != nullptr);
    assert(index < bitset->bit_count);
    bitset->words[index / bitset_word_bits] &= ~(UINT32_C(1) << (index % bitset_word_bits));
}

void ds_bitset_flip(struct ds_bitset *bitset, size_t index) {
    assert(bitset != nullptr);
    assert(index < bitset->bit_count);
    bitset->words[index / bitset_word_bits] ^= UINT32_C(1) << (index % bitset_word_bits);
}

bool ds_bitset_test(const struct ds_bitset *bitset, size_t index) {
    assert(bitset != nullptr);
    assert(index < bitset->bit_count);
    return (bitset->words[index / bitset_word_bits] & (UINT32_C(1) << (index % bitset_word_bits))) != 0;
}

void ds_bitset_clear_all(struct ds_bitset *bitset) {
    assert(bitset != nullptr);
    for (size_t i = 0; i < bitset->word_count; i++) {
        bitset->words[i] = 0;
    }
}

void ds_bitset_set_all(struct ds_bitset *bitset) {
    assert(bitset != nullptr);
    for (size_t i = 0; i < bitset->word_count; i++) {
        bitset->words[i] = UINT32_MAX;
    }
    size_t remainder = bitset->bit_count % bitset_word_bits;
    if (remainder != 0) {
        bitset->words[bitset->word_count - 1] = (UINT32_C(1) << remainder) - 1;
    }
}

size_t ds_bitset_count(const struct ds_bitset *bitset) {
    assert(bitset != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < bitset->word_count; i++) {
        uint32_t word = bitset->words[i];
        while (word != 0) {
            word &= word - 1;
            count++;
        }
    }
    return count;
}
