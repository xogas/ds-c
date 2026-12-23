#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "datastruct/bitset.h"
#include "datastruct/status.h"
#include "test_common.h"

TEST(test_init_and_empty) {
    ds_bitset bs;
    ds_bitset_init(&bs);
    CHECK(bs.words == nullptr);
    CHECK(ds_bitset_len(&bs) == 0);
    CHECK(bs.word_count == 0);
    CHECK(ds_bitset_count(&bs) == 0);

    CHECK(ds_bitset_resize(&bs, 0) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 0);
    CHECK(bs.word_count == 0);
    ds_bitset_clear_all(&bs);
    CHECK(ds_bitset_len(&bs) == 0);

    ds_bitset_free(&bs);
    CHECK(bs.words == nullptr);
    CHECK(ds_bitset_len(&bs) == 0);
    CHECK(bs.word_count == 0);
    ds_bitset_free(&bs);
}

TEST(test_set_clear_flip_test) {
    ds_bitset bs;
    ds_bitset_init(&bs);
    CHECK(ds_bitset_resize(&bs, 10) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 10);
    CHECK(bs.word_count == 1);

    ds_bitset_set(&bs, 0);
    ds_bitset_set(&bs, 3);
    ds_bitset_set(&bs, 9);
    CHECK(ds_bitset_test(&bs, 0));
    CHECK(ds_bitset_test(&bs, 3));
    CHECK(!ds_bitset_test(&bs, 4));
    CHECK(ds_bitset_test(&bs, 9));
    CHECK(ds_bitset_count(&bs) == 3);

    ds_bitset_clear(&bs, 3);
    CHECK(!ds_bitset_test(&bs, 3));
    CHECK(ds_bitset_count(&bs) == 2);

    ds_bitset_flip(&bs, 9);
    CHECK(!ds_bitset_test(&bs, 9));
    ds_bitset_flip(&bs, 9);
    CHECK(ds_bitset_test(&bs, 9));
    ds_bitset_flip(&bs, 1);
    CHECK(ds_bitset_test(&bs, 1));
    CHECK(ds_bitset_count(&bs) == 3);

    ds_bitset_clear_all(&bs);
    CHECK(ds_bitset_count(&bs) == 0);
    CHECK(ds_bitset_len(&bs) == 10);
    CHECK(!ds_bitset_test(&bs, 0));
    CHECK(!ds_bitset_test(&bs, 9));
    ds_bitset_free(&bs);
}

TEST(test_resize_and_bit_bounds) {
    ds_bitset bs;
    ds_bitset_init(&bs);
    CHECK(ds_bitset_resize(&bs, 130) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 130);
    CHECK(bs.word_count == 3);

    ds_bitset_set(&bs, 0);
    ds_bitset_set(&bs, 63);
    ds_bitset_set(&bs, 64);
    ds_bitset_set(&bs, 129);
    CHECK(ds_bitset_count(&bs) == 4);

    CHECK(ds_bitset_resize(&bs, 64) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 64);
    CHECK(bs.word_count == 1);
    CHECK(ds_bitset_count(&bs) == 2);
    CHECK(ds_bitset_test(&bs, 0));
    CHECK(ds_bitset_test(&bs, 63));

    CHECK(ds_bitset_resize(&bs, 130) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 130);
    CHECK(ds_bitset_count(&bs) == 2);
    CHECK(!ds_bitset_test(&bs, 64));
    CHECK(!ds_bitset_test(&bs, 129));

    ds_bitset_set(&bs, 64);
    ds_bitset_set(&bs, 129);
    CHECK(ds_bitset_count(&bs) == 4);
    CHECK(ds_bitset_resize(&bs, 63) == DS_OK);
    CHECK(ds_bitset_len(&bs) == 63);
    CHECK(bs.word_count == 1);
    CHECK(ds_bitset_count(&bs) == 1);
    CHECK(ds_bitset_test(&bs, 0));

    CHECK(ds_bitset_resize(&bs, 130) == DS_OK);
    CHECK(ds_bitset_count(&bs) == 1);
    CHECK(!ds_bitset_test(&bs, 63));
    CHECK(!ds_bitset_test(&bs, 64));
    CHECK(!ds_bitset_test(&bs, 129));

    CHECK(ds_bitset_resize(&bs, 0) == DS_OK);
    CHECK(bs.words == nullptr);
    CHECK(ds_bitset_len(&bs) == 0);
    CHECK(bs.word_count == 0);
    CHECK(ds_bitset_count(&bs) == 0);

    CHECK(ds_bitset_resize(&bs, 130) == DS_OK);
    CHECK(ds_bitset_count(&bs) == 0);
    ds_bitset_free(&bs);
}

TEST(test_word_boundaries_and_count) {
    ds_bitset bs;
    ds_bitset_init(&bs);
    CHECK(ds_bitset_resize(&bs, 70) == DS_OK);
    for (size_t i = 0; i < 70; i++) {
        ds_bitset_set(&bs, i);
    }
    CHECK(ds_bitset_count(&bs) == 70);
    CHECK(ds_bitset_test(&bs, 0));
    CHECK(ds_bitset_test(&bs, 63));
    CHECK(ds_bitset_test(&bs, 64));
    CHECK(ds_bitset_test(&bs, 69));

    ds_bitset_clear(&bs, 64);
    CHECK(ds_bitset_count(&bs) == 69);
    ds_bitset_clear_all(&bs);
    CHECK(ds_bitset_count(&bs) == 0);

    CHECK(ds_bitset_resize(&bs, 64) == DS_OK);
    CHECK(bs.word_count == 1);
    CHECK(ds_bitset_resize(&bs, 65) == DS_OK);
    CHECK(bs.word_count == 2);
    CHECK(!ds_bitset_test(&bs, 64));
    ds_bitset_set(&bs, 64);
    CHECK(ds_bitset_test(&bs, 64));
    CHECK(ds_bitset_count(&bs) == 1);
    ds_bitset_free(&bs);
}

TEST(test_resize_overflow) {
    ds_bitset bs;
    ds_bitset_init(&bs);
    CHECK(ds_bitset_resize(&bs, 64) == DS_OK);
    ds_bitset_set(&bs, 0);

    CHECK(ds_bitset_resize(&bs, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_bitset_len(&bs) == 64);
    CHECK(bs.word_count == 1);
    CHECK(ds_bitset_test(&bs, 0));
    CHECK(ds_bitset_count(&bs) == 1);
    ds_bitset_free(&bs);
}

int main(void) {
    test_state ts = {0};
    printf("bitset tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_set_clear_flip_test);
    RUN_TEST(&ts, test_resize_and_bit_bounds);
    RUN_TEST(&ts, test_word_boundaries_and_count);
    RUN_TEST(&ts, test_resize_overflow);
    TEST_SUMMARY(&ts);
}
