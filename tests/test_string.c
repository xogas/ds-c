#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/string.h"
#include "test_allocator.h"
#include "test_common.h"

static bool string_has_bytes(const ds_string *s, const char *expect, size_t expect_len) {
    if (ds_string_len(s) != expect_len) {
        return false;
    }
    if (expect_len == 0) {
        return true;
    }
    return memcmp(ds_string_cdata(s), expect, expect_len) == 0;
}

TEST(test_init_and_empty) {
    ds_string s;
    ds_string_init(&s, nullptr);
    CHECK(ds_string_len(&s) == 0);
    CHECK(ds_string_cap(&s) == 0);
    CHECK(ds_string_is_empty(&s));
    CHECK(ds_string_data(&s) == nullptr);
    CHECK(ds_string_cdata(&s) == nullptr);

    CHECK(ds_string_reserve(&s, 0) == DS_OK);
    CHECK(ds_string_cap(&s) == 0);

    ds_string_truncate(&s, 0);
    CHECK(ds_string_len(&s) == 0);
    ds_string_remove(&s, 0, 0);
    CHECK(ds_string_is_empty(&s));

    ds_string_free(&s);
    CHECK(ds_string_len(&s) == 0);
    CHECK(ds_string_cap(&s) == 0);
    CHECK(ds_string_data(&s) == nullptr);
    ds_string_free(&s);
}

TEST(test_assign_append_and_read) {
    ds_string s;
    ds_string_init(&s, nullptr);

    CHECK(ds_string_assign(&s, "hello", 5) == DS_OK);
    CHECK(string_has_bytes(&s, "hello", 5));
    CHECK(ds_string_cap(&s) >= 5);

    CHECK(ds_string_append(&s, "", 0) == DS_OK);
    CHECK(string_has_bytes(&s, "hello", 5));
    CHECK(ds_string_append(&s, " world", 6) == DS_OK);
    CHECK(string_has_bytes(&s, "hello world", 11));

    char bang = '!';
    CHECK(ds_string_append(&s, &bang, 1) == DS_OK);
    CHECK(string_has_bytes(&s, "hello world!", 12));

    CHECK(*ds_string_at(&s, 0) == 'h');
    CHECK(*ds_string_at(&s, 11) == '!');
    CHECK(*ds_string_cat(&s, 6) == 'w');
    *ds_string_at(&s, 0) = 'H';
    CHECK(string_has_bytes(&s, "Hello world!", 12));

    /* Embedded NUL bytes are legal; length-driven access still works. */
    CHECK(ds_string_assign(&s, "a\0b", 3) == DS_OK);
    CHECK(ds_string_len(&s) == 3);
    CHECK(ds_string_cdata(&s)[0] == 'a');
    CHECK(ds_string_cdata(&s)[1] == '\0');
    CHECK(ds_string_cdata(&s)[2] == 'b');

    /* Borrowed source must be copied, not stored. */
    char stack_src[] = "temp";
    CHECK(ds_string_assign(&s, stack_src, 4) == DS_OK);
    stack_src[0] = 'X';
    CHECK(string_has_bytes(&s, "temp", 4));

    ds_string_free(&s);
}

TEST(test_insert_remove_truncate) {
    ds_string s;
    ds_string_init(&s, nullptr);

    CHECK(ds_string_insert(&s, 0, "", 0) == DS_OK);
    CHECK(ds_string_is_empty(&s));
    CHECK(ds_string_insert(&s, 0, "abc", 3) == DS_OK);
    CHECK(ds_string_insert(&s, 1, "X", 1) == DS_OK);
    CHECK(ds_string_insert(&s, ds_string_len(&s), "!", 1) == DS_OK);
    CHECK(string_has_bytes(&s, "aXbc!", 5));

    ds_string_remove(&s, 0, 1);
    CHECK(string_has_bytes(&s, "Xbc!", 4));
    ds_string_remove(&s, 1, 2);
    CHECK(string_has_bytes(&s, "X!", 2));
    ds_string_remove(&s, 0, 0);
    CHECK(string_has_bytes(&s, "X!", 2));
    ds_string_remove(&s, ds_string_len(&s) - 1, 1);
    CHECK(string_has_bytes(&s, "X", 1));

    CHECK(*ds_string_cat(&s, 0) == 'X');
    ds_string_truncate(&s, 1);
    CHECK(ds_string_is_empty(&s));
    CHECK(ds_string_cap(&s) > 0);

    CHECK(ds_string_append(&s, "qrs", 3) == DS_OK);
    CHECK(string_has_bytes(&s, "qrs", 3));
    ds_string_truncate(&s, 1);
    CHECK(string_has_bytes(&s, "qr", 2));
    CHECK(ds_string_cap(&s) >= 5);
    ds_string_truncate(&s, 2);
    CHECK(ds_string_is_empty(&s));

    ds_string_clear(&s);
    CHECK(ds_string_cap(&s) >= 5);
    ds_string_free(&s);
}

TEST(test_reserve_growth) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_string s;
    ds_string_init(&s, &alloc);

    CHECK(ds_string_reserve(&s, 8) == DS_OK);
    CHECK(ds_string_cap(&s) == 8);
    CHECK(st.live_bytes == ds_string_cap(&s));
    /* First allocation stores no sentinel; the buffer is just bytes. */
    CHECK(ds_string_data(&s) != nullptr);

    /* In-place write within capacity must not allocate. */
    st.fail_alloc = true;
    st.fail_realloc = true;
    CHECK(ds_string_assign(&s, "abc", 3) == DS_OK);
    CHECK(string_has_bytes(&s, "abc", 3));
    CHECK(ds_string_cap(&s) == 8);
    CHECK(st.live_bytes == 8);
    st.fail_alloc = false;
    st.fail_realloc = false;

    CHECK(ds_string_append(&s, "defghij", 7) == DS_OK);
    CHECK(ds_string_len(&s) == 10);
    CHECK(ds_string_cap(&s) > 8);
    CHECK(st.live_bytes == ds_string_cap(&s));

    ds_string_free(&s);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_overflow_and_failure_injection) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_string s;
    ds_string_init(&s, &alloc);

    CHECK(ds_string_reserve(&s, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_string_reserve(&s, SIZE_MAX - 1) == DS_ERR_OVERFLOW);
    CHECK(ds_string_cap(&s) == 0);
    CHECK(st.allocs == 0);

    CHECK(ds_string_assign(&s, "abc", 3) == DS_OK);
    size_t cap = ds_string_cap(&s);
    void *data_before = ds_string_data(&s);
    size_t live_before = st.live_bytes;

    st.fail_alloc = true;
    st.fail_realloc = true;
    CHECK(ds_string_reserve(&s, cap + 1) == DS_ERR_NOMEM);
    CHECK(string_has_bytes(&s, "abc", 3));
    CHECK(ds_string_cap(&s) == cap);
    CHECK(ds_string_data(&s) == data_before);
    CHECK(st.live_bytes == live_before);

    /* assign needs no growth: it must succeed despite the injected
     * failure and overwrite the contents in place. */
    CHECK(ds_string_assign(&s, "xy", 2) == DS_OK);
    CHECK(string_has_bytes(&s, "xy", 2));
    CHECK(ds_string_cap(&s) == cap);

    /* Fill to cap bytes without allocating; the failure switches stay
     * on, so success proves no allocation ran. */
    size_t fill_len = cap - 2;
    CHECK(ds_string_append(&s, "xyxyxyxyxyxyxyxyxyxyxyxy", fill_len) == DS_OK);
    CHECK(ds_string_len(&s) == cap);

    CHECK(ds_string_append(&s, "defg", 4) == DS_ERR_NOMEM);
    CHECK(ds_string_len(&s) == cap);
    CHECK(ds_string_data(&s) == data_before);

    CHECK(ds_string_insert(&s, 1, "mn", 2) == DS_ERR_NOMEM);
    CHECK(ds_string_len(&s) == cap);

    char z = 'z';
    CHECK(ds_string_append(&s, &z, 1) == DS_ERR_NOMEM);
    CHECK(ds_string_len(&s) == cap);

    st.fail_alloc = false;
    st.fail_realloc = false;
    CHECK(ds_string_append(&s, "def", 3) == DS_OK);
    CHECK(ds_string_len(&s) == cap + 3);
    ds_string_free(&s);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, true);
    ds_string s2;
    ds_string_init(&s2, &alloc2);
    st2.fail_alloc = true;
    st2.fail_realloc = true;
    CHECK(ds_string_assign(&s2, "hi", 2) == DS_ERR_NOMEM);
    CHECK(ds_string_len(&s2) == 0);
    CHECK(ds_string_cap(&s2) == 0);
    CHECK(ds_string_data(&s2) == nullptr);
    CHECK(st2.live_bytes == 0);
    ds_string_free(&s2);
    CHECK(st2.allocs == st2.frees);
    CHECK(st2.live_bytes == 0);
}

TEST(test_no_realloc_fallback_paths) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    ds_string s;
    ds_string_init(&s, &alloc);

    CHECK(ds_string_assign(&s, "abc", 3) == DS_OK);
    CHECK(st.reallocs == 0);
    CHECK(st.allocs == 1);
    CHECK(ds_string_append(&s, "defghij", 7) == DS_OK);
    CHECK(string_has_bytes(&s, "abcdefghij", 10));
    CHECK(st.reallocs == 0);
    CHECK(st.allocs == 2);
    CHECK(st.frees == 1);
    ds_string_free(&s);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("string tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_assign_append_and_read);
    RUN_TEST(&ts, test_insert_remove_truncate);
    RUN_TEST(&ts, test_reserve_growth);
    RUN_TEST(&ts, test_overflow_and_failure_injection);
    RUN_TEST(&ts, test_no_realloc_fallback_paths);
    TEST_SUMMARY(&ts);
}
