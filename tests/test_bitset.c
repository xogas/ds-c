#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/bitset.h"
#include "ds-c/status.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_bitset bitset = { .words = nullptr, .word_count = 0, .bit_count = 0 };
    TEST_ASSERT(ds_bitset_init(&bitset, SIZE_MAX) == DS_ERR_OVERFLOW);
    TEST_ASSERT(bitset.words == nullptr);
    TEST_ASSERT(bitset.word_count == 0);
    TEST_ASSERT(bitset.bit_count == 0);

    TEST_ASSERT(ds_bitset_init(&bitset, 0) == DS_OK);
    TEST_ASSERT(bitset.words == nullptr);
    TEST_ASSERT(bitset.word_count == 0);
    TEST_ASSERT(bitset.bit_count == 0);
    TEST_ASSERT(ds_bitset_count(&bitset) == 0);
    ds_bitset_set_all(&bitset);
    ds_bitset_clear_all(&bitset);
    TEST_ASSERT(ds_bitset_count(&bitset) == 0);
    ds_bitset_free(&bitset);
    ds_bitset_free(&bitset);

    TEST_ASSERT(ds_bitset_init(&bitset, 5) == DS_OK);
    TEST_ASSERT(bitset.words != nullptr);
    TEST_ASSERT(bitset.word_count == 1);
    TEST_ASSERT(bitset.bit_count == 5);
    TEST_ASSERT(ds_bitset_count(&bitset) == 0);
    for (size_t i = 0; i < 5; i++) {
        TEST_ASSERT(!ds_bitset_test(&bitset, i));
    }
    ds_bitset_free(&bitset);
    TEST_ASSERT(bitset.words == nullptr);
    TEST_ASSERT(bitset.word_count == 0);
    TEST_ASSERT(bitset.bit_count == 0);
}

TEST(test_set_clear_flip_test) {
    struct ds_bitset bitset;
    TEST_ASSERT(ds_bitset_init(&bitset, 70) == DS_OK);
    TEST_ASSERT(bitset.word_count == 3);

    ds_bitset_set(&bitset, 0);
    ds_bitset_set(&bitset, 1);
    ds_bitset_set(&bitset, 31);
    ds_bitset_set(&bitset, 32);
    ds_bitset_set(&bitset, 69);
    TEST_ASSERT(ds_bitset_count(&bitset) == 5);
    TEST_ASSERT(ds_bitset_test(&bitset, 0));
    TEST_ASSERT(ds_bitset_test(&bitset, 1));
    TEST_ASSERT(!ds_bitset_test(&bitset, 2));
    TEST_ASSERT(ds_bitset_test(&bitset, 31));
    TEST_ASSERT(ds_bitset_test(&bitset, 32));
    TEST_ASSERT(!ds_bitset_test(&bitset, 65));
    TEST_ASSERT(ds_bitset_test(&bitset, 69));

    ds_bitset_clear(&bitset, 1);
    ds_bitset_clear(&bitset, 32);
    TEST_ASSERT(ds_bitset_count(&bitset) == 3);
    TEST_ASSERT(!ds_bitset_test(&bitset, 1));
    TEST_ASSERT(!ds_bitset_test(&bitset, 32));

    ds_bitset_flip(&bitset, 0);
    ds_bitset_flip(&bitset, 1);
    ds_bitset_flip(&bitset, 69);
    TEST_ASSERT(ds_bitset_count(&bitset) == 2);
    TEST_ASSERT(!ds_bitset_test(&bitset, 0));
    TEST_ASSERT(ds_bitset_test(&bitset, 1));
    TEST_ASSERT(!ds_bitset_test(&bitset, 69));

    const struct ds_bitset *const_bitset = &bitset;
    TEST_ASSERT(ds_bitset_test(const_bitset, 31));
    TEST_ASSERT(ds_bitset_count(const_bitset) == 2);

    ds_bitset_clear_all(&bitset);
    TEST_ASSERT(ds_bitset_count(&bitset) == 0);
    ds_bitset_free(&bitset);
}

TEST(test_set_all_and_edges) {
    struct ds_bitset bitset;
    TEST_ASSERT(ds_bitset_init(&bitset, 1) == DS_OK);
    ds_bitset_set_all(&bitset);
    TEST_ASSERT(bitset.words[0] == UINT32_C(1));
    TEST_ASSERT(ds_bitset_count(&bitset) == 1);
    ds_bitset_clear(&bitset, 0);
    TEST_ASSERT(bitset.words[0] == 0);
    ds_bitset_free(&bitset);

    TEST_ASSERT(ds_bitset_init(&bitset, 32) == DS_OK);
    ds_bitset_set_all(&bitset);
    TEST_ASSERT(bitset.words[0] == UINT32_MAX);
    TEST_ASSERT(ds_bitset_count(&bitset) == 32);
    ds_bitset_free(&bitset);

    TEST_ASSERT(ds_bitset_init(&bitset, 33) == DS_OK);
    ds_bitset_set_all(&bitset);
    TEST_ASSERT(bitset.words[0] == UINT32_MAX);
    TEST_ASSERT(bitset.words[1] == UINT32_C(1));
    TEST_ASSERT(ds_bitset_count(&bitset) == 33);
    ds_bitset_clear_all(&bitset);
    TEST_ASSERT(bitset.words[0] == 0);
    TEST_ASSERT(bitset.words[1] == 0);
    ds_bitset_free(&bitset);

    TEST_ASSERT(ds_bitset_init(&bitset, 31) == DS_OK);
    ds_bitset_set_all(&bitset);
    TEST_ASSERT(bitset.words[0] == (UINT32_C(1) << 31) - 1);
    TEST_ASSERT(ds_bitset_count(&bitset) == 31);
    ds_bitset_free(&bitset);
}

int main(void) {
    struct test_state state = { 0 };
    printf("bitset tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_clear_flip_test);
    RUN_TEST(&state, test_set_all_and_edges);
    TEST_SUMMARY(&state);
}
