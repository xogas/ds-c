#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/bitset.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

TEST(test_init_and_empty) {
    ds_bitset b;
    ds_bitset_init(&b, nullptr);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_cap(&b) == 0);
    CHECK(ds_bitset_is_empty(&b));
    CHECK(ds_bitset_reserve(&b, 0) == DS_OK);
    CHECK(ds_bitset_resize(&b, 0) == DS_OK);
    CHECK(ds_bitset_count(&b) == 0);

    size_t out = 99;
    CHECK(!ds_bitset_find_next(&b, 0, &out));
    CHECK(out == 99);
    ds_bitset_clear_all(&b);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_cap(&b) == 0);

    ds_bitset_free(&b);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_cap(&b) == 0);
    ds_bitset_free(&b);
}

TEST(test_set_clear_toggle_test) {
    ds_bitset b;
    ds_bitset_init(&b, nullptr);
    CHECK(ds_bitset_resize(&b, 65) == DS_OK);
    CHECK(ds_bitset_len(&b) == 65);
    CHECK(ds_bitset_cap(&b) >= 65);
    CHECK(ds_bitset_cap(&b) % 64 == 0);
    CHECK(!ds_bitset_is_empty(&b));
    CHECK(!ds_bitset_test(&b, 0));
    CHECK(!ds_bitset_test(&b, 63));
    CHECK(!ds_bitset_test(&b, 64));

    ds_bitset_set(&b, 0);
    ds_bitset_set(&b, 63);
    ds_bitset_set(&b, 64);
    CHECK(ds_bitset_test(&b, 0));
    CHECK(ds_bitset_test(&b, 63));
    CHECK(ds_bitset_test(&b, 64));
    CHECK(ds_bitset_count(&b) == 3);

    ds_bitset_clear(&b, 63);
    CHECK(!ds_bitset_test(&b, 63));
    CHECK(ds_bitset_count(&b) == 2);
    ds_bitset_toggle(&b, 64);
    CHECK(!ds_bitset_test(&b, 64));
    CHECK(ds_bitset_count(&b) == 1);
    ds_bitset_toggle(&b, 64);
    ds_bitset_toggle(&b, 1);
    CHECK(ds_bitset_test(&b, 1));
    CHECK(ds_bitset_count(&b) == 3);

    size_t cap = ds_bitset_cap(&b);
    ds_bitset_clear_all(&b);
    CHECK(ds_bitset_count(&b) == 0);
    CHECK(ds_bitset_len(&b) == 65);
    CHECK(ds_bitset_cap(&b) == cap);
    CHECK(!ds_bitset_test(&b, 0));
    CHECK(!ds_bitset_test(&b, 1));
    CHECK(!ds_bitset_test(&b, 63));
    CHECK(!ds_bitset_test(&b, 64));
    size_t out = 123;
    CHECK(!ds_bitset_find_next(&b, 0, &out));
    CHECK(out == 123);
    ds_bitset_free(&b);
}

TEST(test_count_and_find_next) {
    ds_bitset b;
    ds_bitset_init(&b, nullptr);
    CHECK(ds_bitset_resize(&b, 130) == DS_OK);
    ds_bitset_set(&b, 5);
    ds_bitset_set(&b, 63);
    ds_bitset_set(&b, 64);
    ds_bitset_set(&b, 129);
    CHECK(ds_bitset_count(&b) == 4);

    size_t found = 0;
    CHECK(ds_bitset_find_next(&b, 0, &found));
    CHECK(found == 5);
    CHECK(ds_bitset_find_next(&b, 5, &found));
    CHECK(found == 5);
    CHECK(ds_bitset_find_next(&b, 6, &found));
    CHECK(found == 63);
    CHECK(ds_bitset_find_next(&b, 64, &found));
    CHECK(found == 64);
    CHECK(ds_bitset_find_next(&b, 65, &found));
    CHECK(found == 129);

    found = 777;
    CHECK(!ds_bitset_find_next(&b, 130, &found));
    CHECK(found == 777);
    CHECK(!ds_bitset_find_next(&b, 131, &found));
    CHECK(found == 777);
    CHECK(!ds_bitset_find_next(&b, SIZE_MAX, &found));
    CHECK(found == 777);

    ds_bitset_clear(&b, 5);
    CHECK(ds_bitset_count(&b) == 3);
    CHECK(ds_bitset_find_next(&b, 0, &found));
    CHECK(found == 63);
    ds_bitset_free(&b);
}

TEST(test_resize_and_tail) {
    ds_bitset b;
    ds_bitset_init(&b, nullptr);
    CHECK(ds_bitset_resize(&b, 130) == DS_OK);
    ds_bitset_set(&b, 0);
    ds_bitset_set(&b, 64);
    ds_bitset_set(&b, 129);
    CHECK(ds_bitset_count(&b) == 3);

    CHECK(ds_bitset_resize(&b, 65) == DS_OK);
    CHECK(ds_bitset_len(&b) == 65);
    CHECK(ds_bitset_count(&b) == 2);
    CHECK(ds_bitset_test(&b, 0));
    CHECK(ds_bitset_test(&b, 64));
    CHECK(ds_bitset_resize(&b, 130) == DS_OK);
    CHECK(ds_bitset_len(&b) == 130);
    CHECK(!ds_bitset_test(&b, 129));
    CHECK(ds_bitset_count(&b) == 2);
    size_t found = 0;
    CHECK(!ds_bitset_find_next(&b, 65, &found));

    CHECK(ds_bitset_resize(&b, 10) == DS_OK);
    CHECK(ds_bitset_len(&b) == 10);
    CHECK(ds_bitset_count(&b) == 1);
    CHECK(ds_bitset_resize(&b, 130) == DS_OK);
    CHECK(ds_bitset_count(&b) == 1);
    CHECK(!ds_bitset_test(&b, 64));
    CHECK(!ds_bitset_test(&b, 129));

    ds_bitset_set(&b, 129);
    CHECK(ds_bitset_test(&b, 129));
    CHECK(ds_bitset_resize(&b, 0) == DS_OK);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_is_empty(&b));
    CHECK(ds_bitset_count(&b) == 0);
    CHECK(ds_bitset_resize(&b, 130) == DS_OK);
    CHECK(ds_bitset_count(&b) == 0);
    CHECK(!ds_bitset_find_next(&b, 0, &found));
    ds_bitset_free(&b);
}

TEST(test_capacity_and_overflow) {
    ds_bitset b;
    ds_bitset_init(&b, nullptr);
    CHECK(ds_bitset_reserve(&b, 1) == DS_OK);
    CHECK(ds_bitset_cap(&b) == 64);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_resize(&b, 1) == DS_OK);
    CHECK(ds_bitset_cap(&b) == 64);
    ds_bitset_set(&b, 0);
    CHECK(ds_bitset_reserve(&b, 65) == DS_OK);
    CHECK(ds_bitset_cap(&b) == 128);
    CHECK(ds_bitset_test(&b, 0));
    CHECK(ds_bitset_reserve(&b, 129) == DS_OK);
    CHECK(ds_bitset_cap(&b) == 256);
    CHECK(ds_bitset_test(&b, 0));
    CHECK(ds_bitset_resize(&b, 65) == DS_OK);
    ds_bitset_set(&b, 64);
    CHECK(ds_bitset_count(&b) == 2);
    ds_bitset_free(&b);

    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_bitset o;
    ds_bitset_init(&o, &alloc);
    size_t word_bits = sizeof(uint64_t) * CHAR_BIT;
    size_t max_bits = ((size_t)PTRDIFF_MAX / word_bits) * word_bits;
    CHECK(ds_bitset_reserve(&o, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_bitset_reserve(&o, max_bits + 1) == DS_ERR_OVERFLOW);
    CHECK(ds_bitset_resize(&o, max_bits + 1) == DS_ERR_OVERFLOW);
    CHECK(ds_bitset_len(&o) == 0);
    CHECK(ds_bitset_cap(&o) == 0);
    CHECK(st.allocs == 0);
    CHECK(st.reallocs == 0);

    st.fail_alloc = true;
    CHECK(ds_bitset_reserve(&o, max_bits) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&o) == 0);
    CHECK(ds_bitset_cap(&o) == 0);
    CHECK(st.live_bytes == 0);
    st.fail_alloc = false;
    ds_bitset_free(&o);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_bitset b;
    ds_bitset_init(&b, &alloc);
    st.fail_alloc = true;
    CHECK(ds_bitset_reserve(&b, 1) == DS_ERR_NOMEM);
    CHECK(ds_bitset_resize(&b, 1) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&b) == 0);
    CHECK(ds_bitset_cap(&b) == 0);
    CHECK(st.live_bytes == 0);
    st.fail_alloc = false;
    CHECK(ds_bitset_resize(&b, 64) == DS_OK);
    ds_bitset_set(&b, 0);
    ds_bitset_set(&b, 63);
    CHECK(ds_bitset_count(&b) == 2);

    size_t live_before = st.live_bytes;
    st.fail_realloc = true;
    CHECK(ds_bitset_reserve(&b, 65) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&b) == 64);
    CHECK(ds_bitset_cap(&b) == 64);
    CHECK(ds_bitset_count(&b) == 2);
    CHECK(ds_bitset_test(&b, 0));
    CHECK(ds_bitset_test(&b, 63));
    CHECK(st.live_bytes == live_before);
    CHECK(ds_bitset_resize(&b, 65) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&b) == 64);
    CHECK(ds_bitset_cap(&b) == 64);
    CHECK(ds_bitset_count(&b) == 2);
    CHECK(st.live_bytes == live_before);

    st.fail_realloc = false;
    CHECK(ds_bitset_reserve(&b, 65) == DS_OK);
    CHECK(ds_bitset_cap(&b) == 128);
    CHECK(ds_bitset_len(&b) == 64);
    CHECK(ds_bitset_count(&b) == 2);
    CHECK(st.reallocs == 1);
    ds_bitset_free(&b);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, false);
    ds_bitset c;
    ds_bitset_init(&c, &alloc2);
    CHECK(ds_bitset_resize(&c, 64) == DS_OK);
    ds_bitset_set(&c, 0);
    ds_bitset_set(&c, 63);
    size_t live_before2 = st2.live_bytes;
    st2.fail_alloc = true;
    CHECK(ds_bitset_reserve(&c, 65) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&c) == 64);
    CHECK(ds_bitset_cap(&c) == 64);
    CHECK(ds_bitset_count(&c) == 2);
    CHECK(st2.live_bytes == live_before2);
    CHECK(ds_bitset_resize(&c, 65) == DS_ERR_NOMEM);
    CHECK(ds_bitset_len(&c) == 64);
    CHECK(ds_bitset_cap(&c) == 64);
    CHECK(ds_bitset_count(&c) == 2);
    CHECK(st2.live_bytes == live_before2);

    st2.fail_alloc = false;
    CHECK(ds_bitset_reserve(&c, 65) == DS_OK);
    CHECK(ds_bitset_cap(&c) == 128);
    CHECK(ds_bitset_count(&c) == 2);
    CHECK(ds_bitset_test(&c, 0));
    CHECK(ds_bitset_test(&c, 63));
    CHECK(st2.reallocs == 0);
    ds_bitset_free(&c);
    CHECK(st2.allocs == st2.frees);
    CHECK(st2.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("bitset tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_set_clear_toggle_test);
    RUN_TEST(&ts, test_count_and_find_next);
    RUN_TEST(&ts, test_resize_and_tail);
    RUN_TEST(&ts, test_capacity_and_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
