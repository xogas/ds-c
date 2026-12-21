#include <assert.h>
#include <limits.h>
#include <stdbit.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "checked.h"
#include "ds-c/allocator.h"
#include "ds-c/bitset.h"
#include "ds-c/status.h"

typedef uint64_t bitset_word;

enum {
    BITSET_WORD_BITS = 64,
};

static_assert(sizeof(bitset_word) * CHAR_BIT == BITSET_WORD_BITS, "bitset word must be 64 bits");
static_assert(
    alignof(bitset_word) <= alignof(max_align_t), "bitset word alignment exceeds max_align_t"
);

static size_t bitset_words_for_bits(size_t bits) {
    return bits / BITSET_WORD_BITS + (bits % BITSET_WORD_BITS != 0 ? 1 : 0);
}

static size_t bitset_max_bits(void) {
    size_t max_bits = (size_t)PTRDIFF_MAX;
    return max_bits - max_bits % BITSET_WORD_BITS;
}

static void bitset_clear_range(ds_bitset *b, size_t first, size_t last) {
    while (first < last) {
        size_t word_index = first / BITSET_WORD_BITS;
        size_t offset = first % BITSET_WORD_BITS;
        size_t remaining = last - first;
        size_t take = BITSET_WORD_BITS - offset;
        if (take > remaining) {
            take = remaining;
        }
        bitset_word mask = take == BITSET_WORD_BITS ? ~(bitset_word)0
                                                    : (((bitset_word)1 << take) - 1);
        mask <<= offset;
        b->words[word_index] &= ~mask;
        first += take;
    }
}

static ds_status bitset_grow_words(ds_bitset *b, size_t needed_words) {
    size_t old_words = b->cap / BITSET_WORD_BITS;
    if (needed_words <= old_words) {
        return DS_OK;
    }

    size_t max_words = bitset_max_bits() / BITSET_WORD_BITS;
    if (needed_words > max_words) {
        return DS_ERR_OVERFLOW;
    }

    size_t new_words = old_words == 0 ? 1 : old_words;
    if (new_words > max_words) {
        new_words = max_words;
    }
    while (new_words < needed_words) {
        size_t doubled = 0;
        if (!ds_checked_size_mul(new_words, 2, &doubled) || doubled > max_words) {
            new_words = needed_words;
            break;
        }
        new_words = doubled;
    }

    size_t new_cap_bits = 0;
    size_t old_bytes = 0;
    size_t new_bytes = 0;
    if (!ds_checked_size_mul(new_words, BITSET_WORD_BITS, &new_cap_bits) ||
        !ds_checked_size_mul(old_words, sizeof(bitset_word), &old_bytes) ||
        !ds_checked_size_mul(new_words, sizeof(bitset_word), &new_bytes)) {
        return DS_ERR_OVERFLOW;
    }

    bitset_word *new_data = nullptr;
    bool fallback_alloc = false;
    if (b->words == nullptr) {
        new_data = b->alloc.alloc(b->alloc.ctx, new_bytes);
        if (new_data == nullptr) {
            return DS_ERR_NOMEM;
        }
    } else if (b->alloc.realloc != nullptr) {
        new_data = b->alloc.realloc(b->alloc.ctx, b->words, old_bytes, new_bytes);
        if (new_data == nullptr) {
            return DS_ERR_NOMEM;
        }
    } else {
        new_data = b->alloc.alloc(b->alloc.ctx, new_bytes);
        if (new_data == nullptr) {
            return DS_ERR_NOMEM;
        }
        memcpy(new_data, b->words, old_bytes);
        fallback_alloc = true;
    }

    for (size_t i = old_words; i < new_words; i++) {
        new_data[i] = 0;
    }
    if (fallback_alloc) {
        b->alloc.free(b->alloc.ctx, b->words, old_bytes);
    }
    b->words = new_data;
    b->cap = new_cap_bits;
    return DS_OK;
}

void ds_bitset_init(ds_bitset *b, const ds_allocator *alloc) {
    assert(b != nullptr);
    if (alloc == nullptr) {
        alloc = ds_allocator_default();
    }
    assert(alloc->alloc != nullptr);
    assert(alloc->free != nullptr);

    b->words = nullptr;
    b->len = 0;
    b->cap = 0;
    b->alloc = *alloc;
}

void ds_bitset_free(ds_bitset *b) {
    assert(b != nullptr);
    if (b->words != nullptr) {
        size_t bytes = (b->cap / BITSET_WORD_BITS) * sizeof(bitset_word);
        b->alloc.free(b->alloc.ctx, b->words, bytes);
    }
    *b = (ds_bitset){0};
}

size_t ds_bitset_len(const ds_bitset *b) {
    assert(b != nullptr);
    return b->len;
}

size_t ds_bitset_cap(const ds_bitset *b) {
    assert(b != nullptr);
    return b->cap;
}

bool ds_bitset_is_empty(const ds_bitset *b) {
    assert(b != nullptr);
    return b->len == 0;
}

ds_status ds_bitset_reserve(ds_bitset *b, size_t min_bits) {
    assert(b != nullptr);
    if (min_bits > bitset_max_bits()) {
        return DS_ERR_OVERFLOW;
    }
    return bitset_grow_words(b, bitset_words_for_bits(min_bits));
}

ds_status ds_bitset_resize(ds_bitset *b, size_t new_len) {
    assert(b != nullptr);
    if (new_len > bitset_max_bits()) {
        return DS_ERR_OVERFLOW;
    }

    size_t needed_words = bitset_words_for_bits(new_len);
    ds_status st = bitset_grow_words(b, needed_words);
    if (st != DS_OK) {
        return st;
    }
    if (new_len < b->len) {
        bitset_clear_range(b, new_len, b->len);
    }
    b->len = new_len;
    return DS_OK;
}

void ds_bitset_clear_all(ds_bitset *b) {
    assert(b != nullptr);
    size_t used_words = bitset_words_for_bits(b->len);
    for (size_t i = 0; i < used_words; i++) {
        b->words[i] = 0;
    }
}

void ds_bitset_set(ds_bitset *b, size_t index) {
    assert(b != nullptr);
    assert(index < b->len);
    b->words[index / BITSET_WORD_BITS] |= (bitset_word)1 << (index % BITSET_WORD_BITS);
}

void ds_bitset_clear(ds_bitset *b, size_t index) {
    assert(b != nullptr);
    assert(index < b->len);
    b->words[index / BITSET_WORD_BITS] &= ~((bitset_word)1 << (index % BITSET_WORD_BITS));
}

void ds_bitset_toggle(ds_bitset *b, size_t index) {
    assert(b != nullptr);
    assert(index < b->len);
    b->words[index / BITSET_WORD_BITS] ^= (bitset_word)1 << (index % BITSET_WORD_BITS);
}

bool ds_bitset_test(const ds_bitset *b, size_t index) {
    assert(b != nullptr);
    assert(index < b->len);
    bitset_word word = b->words[index / BITSET_WORD_BITS];
    return ((word >> (index % BITSET_WORD_BITS)) & (bitset_word)1) != 0;
}

size_t ds_bitset_count(const ds_bitset *b) {
    assert(b != nullptr);
    size_t used_words = bitset_words_for_bits(b->len);
    size_t count = 0;
    for (size_t i = 0; i < used_words; i++) {
        count += (size_t)stdc_count_ones(b->words[i]);
    }
    return count;
}

bool ds_bitset_find_next(const ds_bitset *b, size_t start, size_t *out) {
    assert(b != nullptr);
    assert(out != nullptr);
    if (start >= b->len) {
        return false;
    }

    size_t word_index = start / BITSET_WORD_BITS;
    size_t offset = start % BITSET_WORD_BITS;
    bitset_word word = b->words[word_index];
    if (offset != 0) {
        word &= ~(((bitset_word)1 << offset) - 1);
    }
    if (word != 0) {
        *out = word_index * BITSET_WORD_BITS + (size_t)stdc_trailing_zeros(word);
        return true;
    }

    size_t used_words = bitset_words_for_bits(b->len);
    for (size_t i = word_index + 1; i < used_words; i++) {
        word = b->words[i];
        if (word != 0) {
            *out = i * BITSET_WORD_BITS + (size_t)stdc_trailing_zeros(word);
            return true;
        }
    }
    return false;
}
