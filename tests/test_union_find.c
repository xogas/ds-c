#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/union_find.h"
#include "test_allocator.h"
#include "test_common.h"

TEST(test_init_and_empty) {
    ds_union_find uf;
    ds_union_find_init(&uf, nullptr);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_cap(&uf) == 0);
    CHECK(ds_union_find_is_empty(&uf));
    CHECK(ds_union_find_reserve(&uf, 0) == DS_OK);
    CHECK(ds_union_find_cap(&uf) == 0);

    ds_union_find_clear(&uf);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_is_empty(&uf));
    ds_union_find_free(&uf);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_cap(&uf) == 0);
    ds_union_find_free(&uf);
}

TEST(test_add_reserve_and_clear) {
    ds_union_find uf;
    ds_union_find_init(&uf, nullptr);
    CHECK(ds_union_find_reserve(&uf, 4) == DS_OK);
    CHECK(ds_union_find_cap(&uf) == 8);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_is_empty(&uf));

    for (size_t i = 0; i < 8; i++) {
        size_t index = 99;
        CHECK(ds_union_find_add(&uf, &index) == DS_OK);
        CHECK(index == i);
        CHECK(ds_union_find_len(&uf) == i + 1);
    }
    CHECK(ds_union_find_cap(&uf) == 8);
    for (size_t i = 0; i < 8; i++) {
        CHECK(ds_union_find_find(&uf, i) == i);
    }

    size_t index = 99;
    CHECK(ds_union_find_add(&uf, &index) == DS_OK);
    CHECK(index == 8);
    CHECK(ds_union_find_len(&uf) == 9);
    CHECK(ds_union_find_cap(&uf) == 16);
    CHECK(ds_union_find_find(&uf, 8) == 8);

    CHECK(ds_union_find_reserve(&uf, 17) == DS_OK);
    CHECK(ds_union_find_cap(&uf) == 32);
    CHECK(ds_union_find_len(&uf) == 9);
    CHECK(ds_union_find_find(&uf, 8) == 8);

    size_t cap = ds_union_find_cap(&uf);
    ds_union_find_clear(&uf);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_cap(&uf) == cap);
    CHECK(ds_union_find_is_empty(&uf));
    CHECK(ds_union_find_add(&uf, &index) == DS_OK);
    CHECK(index == 0);
    CHECK(ds_union_find_len(&uf) == 1);
    CHECK(ds_union_find_find(&uf, 0) == 0);
    ds_union_find_free(&uf);
}

TEST(test_find_and_unite) {
    ds_union_find uf;
    ds_union_find_init(&uf, nullptr);
    for (size_t i = 0; i < 8; i++) {
        size_t index = 0;
        CHECK(ds_union_find_add(&uf, &index) == DS_OK);
        CHECK(index == i);
        CHECK(ds_union_find_find(&uf, i) == i);
    }

    CHECK(ds_union_find_unite(&uf, 0, 1));
    CHECK(ds_union_find_find(&uf, 0) == 0);
    CHECK(ds_union_find_find(&uf, 1) == 0);
    CHECK(ds_union_find_unite(&uf, 2, 3));
    CHECK(ds_union_find_find(&uf, 2) == 2);
    CHECK(ds_union_find_find(&uf, 3) == 2);
    CHECK(ds_union_find_unite(&uf, 0, 2));
    CHECK(ds_union_find_find(&uf, 0) == 0);
    CHECK(ds_union_find_find(&uf, 1) == 0);
    CHECK(ds_union_find_find(&uf, 2) == 0);
    CHECK(ds_union_find_find(&uf, 3) == 0);

    CHECK(ds_union_find_unite(&uf, 4, 0));
    CHECK(ds_union_find_find(&uf, 4) == 0);
    CHECK(ds_union_find_find(&uf, 0) == 0);
    CHECK(ds_union_find_unite(&uf, 5, 4));
    CHECK(ds_union_find_find(&uf, 5) == 0);
    CHECK(ds_union_find_unite(&uf, 6, 0));
    CHECK(ds_union_find_find(&uf, 6) == 0);
    CHECK(ds_union_find_unite(&uf, 0, 7));
    CHECK(ds_union_find_find(&uf, 7) == 0);

    CHECK(!ds_union_find_unite(&uf, 0, 7));
    CHECK(!ds_union_find_unite(&uf, 1, 3));
    CHECK(ds_union_find_len(&uf) == 8);
    CHECK(ds_union_find_find(&uf, 0) == 0);
    ds_union_find_free(&uf);
}

TEST(test_overflow) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_union_find uf;
    ds_union_find_init(&uf, &alloc);
    size_t index = 0;
    for (size_t i = 0; i < 4; i++) {
        CHECK(ds_union_find_add(&uf, &index) == DS_OK);
        CHECK(index == i);
    }
    CHECK(ds_union_find_unite(&uf, 0, 1));
    size_t live_before = st.live_bytes;
    size_t cap_before = ds_union_find_cap(&uf);
    size_t len_before = ds_union_find_len(&uf);

    CHECK(ds_union_find_reserve(&uf, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_union_find_cap(&uf) == cap_before);
    CHECK(ds_union_find_len(&uf) == len_before);
    CHECK(st.live_bytes == live_before);
    CHECK(ds_union_find_find(&uf, 1) == ds_union_find_find(&uf, 0));
    ds_union_find_free(&uf);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_union_find uf;
    ds_union_find_init(&uf, &alloc);
    size_t index = 777;

    st.fail_alloc = true;
    CHECK(ds_union_find_add(&uf, &index) == DS_ERR_NOMEM);
    CHECK(index == 777);
    CHECK(ds_union_find_len(&uf) == 0);
    CHECK(ds_union_find_cap(&uf) == 0);
    CHECK(st.live_bytes == 0);
    CHECK(ds_union_find_reserve(&uf, 4) == DS_ERR_NOMEM);
    CHECK(ds_union_find_cap(&uf) == 0);
    st.fail_alloc = false;

    for (size_t i = 0; i < 8; i++) {
        CHECK(ds_union_find_add(&uf, &index) == DS_OK);
        CHECK(index == i);
    }
    CHECK(ds_union_find_unite(&uf, 0, 1));
    CHECK(ds_union_find_unite(&uf, 2, 3));
    CHECK(ds_union_find_unite(&uf, 0, 2));
    CHECK(ds_union_find_find(&uf, 1) == 0);
    size_t live_before = st.live_bytes;
    size_t cap_before = ds_union_find_cap(&uf);

    st.fail_alloc = true;
    st.fail_realloc = true;
    index = 777;
    CHECK(ds_union_find_add(&uf, &index) == DS_ERR_NOMEM);
    CHECK(index == 777);
    CHECK(ds_union_find_len(&uf) == 8);
    CHECK(ds_union_find_cap(&uf) == cap_before);
    CHECK(st.live_bytes == live_before);
    CHECK(ds_union_find_find(&uf, 1) == 0);
    CHECK(ds_union_find_find(&uf, 3) == 0);

    CHECK(ds_union_find_reserve(&uf, 20) == DS_ERR_NOMEM);
    CHECK(ds_union_find_len(&uf) == 8);
    CHECK(ds_union_find_cap(&uf) == cap_before);
    CHECK(st.live_bytes == live_before);
    CHECK(ds_union_find_find(&uf, 1) == 0);

    st.fail_alloc = false;
    st.fail_realloc = false;
    CHECK(ds_union_find_add(&uf, &index) == DS_OK);
    CHECK(index == 8);
    CHECK(ds_union_find_len(&uf) == 9);
    CHECK(ds_union_find_find(&uf, 1) == 0);
    CHECK(ds_union_find_reserve(&uf, 20) == DS_OK);
    CHECK(ds_union_find_cap(&uf) >= 20);
    CHECK(ds_union_find_len(&uf) == 9);
    CHECK(ds_union_find_find(&uf, 3) == 0);
    ds_union_find_free(&uf);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, false);
    ds_union_find uf2;
    ds_union_find_init(&uf2, &alloc2);
    for (size_t i = 0; i < 8; i++) {
        CHECK(ds_union_find_add(&uf2, &index) == DS_OK);
        CHECK(index == i);
    }
    CHECK(ds_union_find_unite(&uf2, 0, 1));
    CHECK(ds_union_find_unite(&uf2, 2, 3));
    CHECK(ds_union_find_unite(&uf2, 0, 2));
    size_t live_before2 = st2.live_bytes;

    st2.fail_alloc = true;
    index = 777;
    CHECK(ds_union_find_add(&uf2, &index) == DS_ERR_NOMEM);
    CHECK(index == 777);
    CHECK(ds_union_find_len(&uf2) == 8);
    CHECK(st2.live_bytes == live_before2);
    CHECK(ds_union_find_find(&uf2, 1) == 0);
    CHECK(ds_union_find_reserve(&uf2, 20) == DS_ERR_NOMEM);
    CHECK(st2.live_bytes == live_before2);

    st2.fail_alloc = false;
    CHECK(ds_union_find_add(&uf2, &index) == DS_OK);
    CHECK(index == 8);
    CHECK(ds_union_find_find(&uf2, 1) == 0);
    CHECK(ds_union_find_unite(&uf2, 8, 0));
    CHECK(ds_union_find_find(&uf2, 8) == 0);
    ds_union_find_free(&uf2);
    CHECK(st2.live_bytes == 0);
    CHECK(st2.allocs == st2.frees);
}

int main(void) {
    test_state ts = {0};
    printf("union_find tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_add_reserve_and_clear);
    RUN_TEST(&ts, test_find_and_unite);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
