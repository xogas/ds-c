#include <assert.h>
#include <stdckdint.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "datastruct/bitset.h"
#include "datastruct/status.h"

static bool bitset_word_count(size_t bit_count, size_t *out) {
    size_t rounded = 0;
    if (ckd_add(&rounded, bit_count, 63)) {
        return false;
    }
    *out = rounded / 64;
    return true;
}

static uint64_t bitset_last_mask(size_t bit_count) {
    size_t remainder = bit_count % 64;
    if (remainder == 0) {
        return UINT64_MAX;
    }
    return (UINT64_C(1) << remainder) - 1;
}

void ds_bitset_init(ds_bitset *bs) {
    assert(bs != nullptr);
    bs->words = nullptr;
    bs->len = 0;
    bs->word_count = 0;
}

void ds_bitset_free(ds_bitset *bs) {
    assert(bs != nullptr);
    free(bs->words);
    *bs = (ds_bitset){0};
}

ds_status ds_bitset_resize(ds_bitset *bs, size_t bit_count) {
    assert(bs != nullptr);

    size_t new_word_count = 0;
    if (!bitset_word_count(bit_count, &new_word_count)) {
        return DS_ERR_OVERFLOW;
    }
    if (new_word_count == 0) {
        free(bs->words);
        bs->words = nullptr;
        bs->len = 0;
        bs->word_count = 0;
        return DS_OK;
    }

    if (new_word_count != bs->word_count) {
        size_t bytes = 0;
        if (ckd_mul(&bytes, new_word_count, sizeof(uint64_t))) {
            return DS_ERR_OVERFLOW;
        }
        uint64_t *new_words = realloc(bs->words, bytes);
        if (new_words == nullptr) {
            return DS_ERR_NOMEM;
        }
        if (new_word_count > bs->word_count) {
            memset(
                new_words + bs->word_count, 0, (new_word_count - bs->word_count) * sizeof(uint64_t)
            );
        }
        bs->words = new_words;
        bs->word_count = new_word_count;
    }

    bs->len = bit_count;
    bs->words[bs->word_count - 1] &= bitset_last_mask(bit_count);
    return DS_OK;
}

size_t ds_bitset_len(const ds_bitset *bs) {
    assert(bs != nullptr);
    return bs->len;
}

void ds_bitset_clear_all(ds_bitset *bs) {
    assert(bs != nullptr);
    if (bs->word_count > 0) {
        memset(bs->words, 0, bs->word_count * sizeof(uint64_t));
    }
}

void ds_bitset_set(ds_bitset *bs, size_t index) {
    assert(bs != nullptr);
    assert(index < bs->len);
    bs->words[index / 64] |= UINT64_C(1) << (index % 64);
}

void ds_bitset_clear(ds_bitset *bs, size_t index) {
    assert(bs != nullptr);
    assert(index < bs->len);
    bs->words[index / 64] &= ~(UINT64_C(1) << (index % 64));
}

void ds_bitset_flip(ds_bitset *bs, size_t index) {
    assert(bs != nullptr);
    assert(index < bs->len);
    bs->words[index / 64] ^= UINT64_C(1) << (index % 64);
}

bool ds_bitset_test(const ds_bitset *bs, size_t index) {
    assert(bs != nullptr);
    assert(index < bs->len);
    return (bs->words[index / 64] & (UINT64_C(1) << (index % 64))) != 0;
}

size_t ds_bitset_count(const ds_bitset *bs) {
    assert(bs != nullptr);
    size_t count = 0;
    for (size_t i = 0; i < bs->word_count; i++) {
        uint64_t word = bs->words[i];
        while (word != 0) {
            word &= word - 1;
            count++;
        }
    }
    return count;
}
