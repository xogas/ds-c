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

TEST(test_view_creation_and_conversion) {
    ds_string s;
    ds_string_init(&s, nullptr);

    /* Empty string: view has len 0 and null data. */
    ds_string_view ev = ds_string_view_of(&s);
    CHECK(ev.data == nullptr);
    CHECK(ev.len == 0);
    CHECK(ds_string_view_is_empty(ev));
    CHECK(ds_string_view_len(ev) == 0);

    CHECK(ds_string_assign(&s, "a\0c", 3) == DS_OK);
    ds_string_view v = ds_string_view_of(&s);
    CHECK(v.len == 3);
    CHECK(v.data == ds_string_cdata(&s));
    CHECK(v.data[1] == '\0');

    ds_string_view cv = ds_string_view_from_cstr("hello");
    CHECK(cv.len == 5);
    CHECK(ds_string_view_equal(cv, ds_string_view_from_cstr("hello")));

    ds_string_view pv = ds_string_view_from_parts("bin\0ary", 7);
    CHECK(pv.len == 7);
    CHECK(pv.data[3] == '\0');
    ds_string_view null_empty = ds_string_view_from_parts(nullptr, 0);
    CHECK(null_empty.data == nullptr);
    CHECK(null_empty.len == 0);

    /* A view is a snapshot: re-deriving it gives an equal pair. */
    ds_string_view fresh = ds_string_view_of(&s);
    CHECK(ds_string_view_equal(fresh, v));

    ds_string_free(&s);
}

TEST(test_view_slice_and_access) {
    ds_string_view v = ds_string_view_from_cstr("abcdef");
    ds_string_view sub = ds_string_view_slice(v, 2, 3);
    CHECK(ds_string_view_equal(sub, ds_string_view_from_cstr("cde")));
    sub = ds_string_view_slice(v, 0, 6);
    CHECK(ds_string_view_equal(sub, v));
    sub = ds_string_view_slice(v, 6, 0);
    CHECK(ds_string_view_is_empty(sub));
    CHECK(sub.data == v.data + 6);

    ds_string_view null_empty = ds_string_view_from_parts(nullptr, 0);
    sub = ds_string_view_slice(null_empty, 0, 0);
    CHECK(ds_string_view_is_empty(sub));
    CHECK(sub.data == nullptr);

    CHECK(*ds_string_view_at(v, 0) == 'a');
    CHECK(*ds_string_view_at(v, 5) == 'f');
}

TEST(test_view_compare_and_predicates) {
    ds_string_view abc = ds_string_view_from_cstr("abc");
    ds_string_view abd = ds_string_view_from_cstr("abd");
    ds_string_view ab = ds_string_view_from_cstr("ab");
    ds_string_view empty = {.data = nullptr, .len = 0};

    CHECK(ds_string_view_equal(abc, abc));
    CHECK(!ds_string_view_equal(abc, abd));
    CHECK(!ds_string_view_equal(abc, ab));
    CHECK(ds_string_view_equal(empty, ds_string_view_from_cstr("")));
    CHECK(ds_string_view_compare(abc, abc) == 0);
    CHECK(ds_string_view_compare(abc, abd) < 0);
    CHECK(ds_string_view_compare(abd, abc) > 0);
    CHECK(ds_string_view_compare(ab, abc) < 0);
    CHECK(ds_string_view_compare(abc, ab) > 0);

    CHECK(ds_string_view_starts_with(abc, ab));
    CHECK(ds_string_view_starts_with(abc, abc));
    CHECK(ds_string_view_starts_with(abc, empty));
    CHECK(!ds_string_view_starts_with(ab, abc));
    CHECK(!ds_string_view_starts_with(abc, abd));

    ds_string_view bc = ds_string_view_from_cstr("bc");
    CHECK(ds_string_view_ends_with(abc, bc));
    CHECK(ds_string_view_ends_with(abc, abc));
    CHECK(ds_string_view_ends_with(abc, empty));
    CHECK(!ds_string_view_ends_with(abc, abd));
    CHECK(!ds_string_view_ends_with(bc, abc));
}

TEST(test_view_search_and_count) {
    ds_string_view v = ds_string_view_from_cstr("abcabcabd");
    ds_string_view abc = ds_string_view_from_cstr("abc");
    ds_string_view abd = ds_string_view_from_cstr("abd");
    ds_string_view zz = ds_string_view_from_cstr("zz");
    ds_string_view empty = {.data = nullptr, .len = 0};

    size_t at = 0;
    CHECK(ds_string_view_index(v, abd, &at));
    CHECK(at == 6);
    CHECK(ds_string_view_index(v, abc, &at));
    CHECK(at == 0);
    CHECK(!ds_string_view_index(v, zz, &at));
    CHECK(ds_string_view_index(empty, empty, &at));
    CHECK(at == 0);
    CHECK(ds_string_view_index(v, empty, &at));
    CHECK(at == 0);
    CHECK(ds_string_view_index(empty, abc, &at) == false);

    CHECK(ds_string_view_contains(v, abc));
    CHECK(ds_string_view_contains(v, abd));
    CHECK(!ds_string_view_contains(v, zz));
    CHECK(ds_string_view_contains(empty, empty));
    CHECK(!ds_string_view_contains(empty, abc));

    CHECK(ds_string_view_count(v, abc) == 2);
    CHECK(ds_string_view_count(v, abd) == 1);
    CHECK(ds_string_view_count(v, zz) == 0);
    CHECK(ds_string_view_count(v, empty) == v.len + 1);
    CHECK(ds_string_view_count(empty, empty) == 1);
    CHECK(ds_string_view_count(empty, abc) == 0);
    /* Non-overlapping counting: "aaa" contains "aa" once. */
    ds_string_view aaa = ds_string_view_from_cstr("aaa");
    ds_string_view aa = ds_string_view_from_cstr("aa");
    CHECK(ds_string_view_count(aaa, aa) == 1);
}

TEST(test_view_trim) {
    ds_string_view v = ds_string_view_from_cstr("..hi..!");
    ds_string_view dots = ds_string_view_from_cstr(".");
    ds_string_view dotbang = ds_string_view_from_cstr(".!");
    ds_string_view empty = {.data = nullptr, .len = 0};

    ds_string_view t = ds_string_view_trim_left(v, dots);
    CHECK(ds_string_view_equal(t, ds_string_view_from_cstr("hi..!")));
    t = ds_string_view_trim_right(v, dotbang);
    CHECK(ds_string_view_equal(t, ds_string_view_from_cstr("..hi")));
    t = ds_string_view_trim(v, dotbang);
    CHECK(ds_string_view_equal(t, ds_string_view_from_cstr("hi")));
    t = ds_string_view_trim(v, dots);
    CHECK(ds_string_view_equal(t, ds_string_view_from_cstr("hi..!")));
    t = ds_string_view_trim(v, empty);
    CHECK(ds_string_view_equal(t, v));
    ds_string_view all = ds_string_view_from_cstr("....");
    t = ds_string_view_trim(all, dots);
    CHECK(ds_string_view_is_empty(t));
    t = ds_string_view_trim(empty, dots);
    CHECK(ds_string_view_is_empty(t));
    CHECK(t.data == nullptr);
}

TEST(test_string_view_conversion_roundtrip) {
    ds_string s;
    ds_string_init(&s, nullptr);

    /* string -> view -> string: copy through a temporary because the
     * append source may not overlap the string's own storage. */
    CHECK(ds_string_assign(&s, "payload", 7) == DS_OK);
    ds_string_view v = ds_string_view_of(&s);
    char tmp[8];
    CHECK(v.len < sizeof(tmp));
    memcpy(tmp, v.data, v.len);
    CHECK(ds_string_append(&s, tmp, v.len) == DS_OK);
    CHECK(ds_string_view_equal(ds_string_view_of(&s), ds_string_view_from_cstr("payloadpayload")));

    ds_string_free(&s);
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
    RUN_TEST(&ts, test_view_creation_and_conversion);
    RUN_TEST(&ts, test_view_slice_and_access);
    RUN_TEST(&ts, test_view_compare_and_predicates);
    RUN_TEST(&ts, test_view_search_and_count);
    RUN_TEST(&ts, test_view_trim);
    RUN_TEST(&ts, test_string_view_conversion_roundtrip);
    TEST_SUMMARY(&ts);
}
