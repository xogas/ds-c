#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/string.h"
#include "ds-c/string_view.h"
#include "test_allocator.h"
#include "test_common.h"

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

int main(void) {
    test_state ts = {0};
    printf("string_view tests:\n");
    RUN_TEST(&ts, test_view_creation_and_conversion);
    RUN_TEST(&ts, test_view_slice_and_access);
    RUN_TEST(&ts, test_view_compare_and_predicates);
    RUN_TEST(&ts, test_view_search_and_count);
    RUN_TEST(&ts, test_view_trim);
    RUN_TEST(&ts, test_string_view_conversion_roundtrip);
    TEST_SUMMARY(&ts);
}
