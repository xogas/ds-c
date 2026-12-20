#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/allocator.h"
#include "ds-c/status.h"
#include "ds-c/vector.h"
#include "test_allocator.h"
#include "test_common.h"

struct pair {
    int a;
    int b;
};

static int fp_add_one(int value) {
    return value + 1;
}

static int fp_add_two(int value) {
    return value + 2;
}

TEST(test_init_and_basic_properties) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    CHECK(DS_VECTOR_LEN(&v) == 0);
    CHECK(DS_VECTOR_CAP(&v) == 0);
    CHECK(DS_VECTOR_IS_EMPTY(&v));
    CHECK(DS_VECTOR_DATA(&v, int) == nullptr);
    CHECK(DS_VECTOR_BEGIN(&v, int) == DS_VECTOR_END(&v, int));
    DS_VECTOR_FREE(&v);
    CHECK(DS_VECTOR_LEN(&v) == 0);
    CHECK(DS_VECTOR_CAP(&v) == 0);
}

TEST(test_push_pop_and_growth) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    for (int i = 0; i < 100; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i) == DS_OK);
        CHECK(DS_VECTOR_LEN(&v) == (size_t)i + 1);
    }
    CHECK(DS_VECTOR_CAP(&v) >= 100);
    CHECK(!DS_VECTOR_IS_EMPTY(&v));
    for (int i = 0; i < 100; i++) {
        CHECK(DS_VECTOR_GET(&v, int, (size_t)i) == i);
    }
    for (int i = 99; i >= 0; i--) {
        CHECK(DS_VECTOR_POP(&v, int) == i);
        CHECK(DS_VECTOR_LEN(&v) == (size_t)i);
    }
    CHECK(DS_VECTOR_CAP(&v) >= 100);
    DS_VECTOR_FREE(&v);
}

TEST(test_get_set_at_and_cat) {
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, ds_allocator_default());
    for (int i = 0; i < 4; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i) == DS_OK);
    }
    CHECK(DS_VECTOR_GET(&v, int, 2) == 2);
    CHECK(DS_VECTOR_AT(&v, int, 1) == 1);
    CHECK(DS_VECTOR_CAT(&v, int, 3) == 3);
    DS_VECTOR_SET(&v, 2, 20);
    CHECK(DS_VECTOR_GET(&v, int, 2) == 20);
    DS_VECTOR_AT(&v, int, 3) = 30;
    CHECK(DS_VECTOR_GET(&v, int, 3) == 30);
    CHECK(DS_VECTOR_CDATA(&v, int)[0] == 0);

    const ds_vector *cv = &v;
    CHECK(DS_VECTOR_GET(cv, int, 2) == 20);
    CHECK(DS_VECTOR_CAT(cv, int, 3) == 30);
    CHECK(DS_VECTOR_CBEGIN(cv, int) == DS_VECTOR_CDATA(cv, int));
    CHECK(DS_VECTOR_CEND(cv, int) == DS_VECTOR_CDATA(cv, int) + DS_VECTOR_LEN(cv));
    DS_VECTOR_FREE(&v);
}

TEST(test_reserve_and_shrink_to_fit) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    CHECK(DS_VECTOR_CAP(&v) == 0);

    CHECK(DS_VECTOR_RESERVE(&v, 10) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 16);
    size_t cap_before = DS_VECTOR_CAP(&v);
    CHECK(DS_VECTOR_RESERVE(&v, 5) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == cap_before);

    for (int i = 0; i < 10; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i * i) == DS_OK);
    }
    CHECK(DS_VECTOR_LEN(&v) == 10);
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 10);
    for (int i = 0; i < 10; i++) {
        CHECK(DS_VECTOR_GET(&v, int, (size_t)i) == i * i);
    }
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 10);

    DS_VECTOR_CLEAR(&v);
    CHECK(DS_VECTOR_LEN(&v) == 0);
    CHECK(DS_VECTOR_CAP(&v) == 10);
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 0);
    CHECK(DS_VECTOR_DATA(&v, int) == nullptr);

    DS_VECTOR_FREE(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_insert_and_remove) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    for (int i = 0; i < 4; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i + 1) == DS_OK);
    }
    int expected1[] = {1, 2, 3, 4};
    for (size_t i = 0; i < 4; i++) {
        CHECK(DS_VECTOR_GET(&v, int, i) == expected1[i]);
    }

    CHECK(DS_VECTOR_INSERT(&v, 0, 0) == DS_OK);
    CHECK(DS_VECTOR_INSERT(&v, 3, 99) == DS_OK);
    CHECK(DS_VECTOR_INSERT(&v, DS_VECTOR_LEN(&v), 100) == DS_OK);
    int expected2[] = {0, 1, 2, 99, 3, 4, 100};
    CHECK(DS_VECTOR_LEN(&v) == 7);
    for (size_t i = 0; i < 7; i++) {
        CHECK(DS_VECTOR_GET(&v, int, i) == expected2[i]);
    }

    CHECK(DS_VECTOR_REMOVE(&v, int, 0) == 0);
    CHECK(DS_VECTOR_REMOVE(&v, int, 2) == 99);
    CHECK(DS_VECTOR_REMOVE(&v, int, DS_VECTOR_LEN(&v) - 1) == 100);
    int expected3[] = {1, 2, 3, 4};
    CHECK(DS_VECTOR_LEN(&v) == 4);
    for (size_t i = 0; i < 4; i++) {
        CHECK(DS_VECTOR_GET(&v, int, i) == expected3[i]);
    }
    DS_VECTOR_FREE(&v);
}

TEST(test_resize_and_resize_fill) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    CHECK(DS_VECTOR_RESIZE_FILL(&v, 4, 7) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 4);
    for (size_t i = 0; i < 4; i++) {
        CHECK(DS_VECTOR_GET(&v, int, i) == 7);
    }

    CHECK(DS_VECTOR_RESIZE(&v, 2) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 2);
    CHECK(DS_VECTOR_GET(&v, int, 0) == 7);
    CHECK(DS_VECTOR_GET(&v, int, 1) == 7);

    CHECK(DS_VECTOR_RESIZE(&v, 4) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 4);
    CHECK(DS_VECTOR_GET(&v, int, 2) == 0);
    CHECK(DS_VECTOR_GET(&v, int, 3) == 0);

    CHECK(DS_VECTOR_RESIZE_FILL(&v, 6, -5) == DS_OK);
    CHECK(DS_VECTOR_GET(&v, int, 4) == -5);
    CHECK(DS_VECTOR_GET(&v, int, 5) == -5);

    CHECK(DS_VECTOR_RESIZE(&v, 0) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 0);
    CHECK(DS_VECTOR_RESIZE(&v, 0) == DS_OK);
    DS_VECTOR_FREE(&v);
}

TEST(test_iterators) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    for (int i = 0; i < 6; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i + 1) == DS_OK);
    }

    int sum = 0;
    for (int *it = DS_VECTOR_BEGIN(&v, int); it != DS_VECTOR_END(&v, int); ++it) {
        sum += *it;
    }
    CHECK(sum == 21);

    for (int *it = DS_VECTOR_BEGIN(&v, int); it != DS_VECTOR_END(&v, int); ++it) {
        *it *= 2;
    }
    const ds_vector *cv = &v;
    int sum2 = 0;
    for (const int *it = DS_VECTOR_CBEGIN(cv, int); it != DS_VECTOR_CEND(cv, int); ++it) {
        sum2 += *it;
    }
    CHECK(sum2 == 42);
    DS_VECTOR_FREE(&v);
}

TEST(test_struct_elements) {
    ds_vector v;
    DS_VECTOR_INIT(&v, struct pair);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(DS_VECTOR_PUSH(&v, p1) == DS_OK);
    CHECK(DS_VECTOR_PUSH(&v, p2) == DS_OK);
    CHECK(DS_VECTOR_INSERT(&v, 1, ((struct pair){.a = 5, .b = 6})) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 3);
    CHECK(DS_VECTOR_GET(&v, struct pair, 0).a == 1);
    CHECK(DS_VECTOR_GET(&v, struct pair, 1).a == 5);
    CHECK(DS_VECTOR_GET(&v, struct pair, 1).b == 6);
    CHECK(DS_VECTOR_GET(&v, struct pair, 2).b == 4);
    struct pair removed = DS_VECTOR_REMOVE(&v, struct pair, 1);
    CHECK(removed.a == 5);
    CHECK(removed.b == 6);
    struct pair popped = DS_VECTOR_POP(&v, struct pair);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    DS_VECTOR_AT(&v, struct pair, 0).b = 20;
    CHECK(DS_VECTOR_CAT(&v, struct pair, 0).b == 20);
    DS_VECTOR_FREE(&v);
}

TEST(test_pointer_elements) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int *);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(DS_VECTOR_PUSH(&v, pa) == DS_OK);
    CHECK(DS_VECTOR_PUSH(&v, pb) == DS_OK);
    CHECK(DS_VECTOR_PUSH(&v, nullptr) == DS_OK);
    CHECK(DS_VECTOR_GET(&v, int *, 0) == pa);
    CHECK(DS_VECTOR_GET(&v, int *, 1) == pb);
    CHECK(DS_VECTOR_GET(&v, int *, 2) == nullptr);
    CHECK(*DS_VECTOR_GET(&v, int *, 0) == 1);
    DS_VECTOR_SET(&v, 0, pb);
    CHECK(DS_VECTOR_GET(&v, int *, 0) == pb);
    DS_VECTOR_FREE(&v);
}

TEST(test_function_pointer_elements) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int (*)(int));
    int (*f1)(int) = fp_add_one;
    int (*f2)(int) = fp_add_two;

    CHECK(DS_VECTOR_PUSH(&v, f1) == DS_OK);
    CHECK(DS_VECTOR_PUSH(&v, f2) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 2);
    CHECK(DS_VECTOR_GET(&v, int (*)(int), 0) == f1);
    int (*got)(int) = DS_VECTOR_GET(&v, int (*)(int), 1);
    CHECK(got(5) == 7);
    CHECK(DS_VECTOR_AT(&v, int (*)(int), 0) == f1);
    CHECK(DS_VECTOR_CAT(&v, int (*)(int), 1) == f2);
    CHECK(DS_VECTOR_DATA(&v, int (*)(int))[0] == f1);
    CHECK(DS_VECTOR_END(&v, int (*)(int)) == DS_VECTOR_BEGIN(&v, int (*)(int)) + 2);

    const ds_vector *cv = &v;
    CHECK(DS_VECTOR_GET(cv, int (*)(int), 0) == f1);
    CHECK(DS_VECTOR_CAT(cv, int (*)(int), 0) == f1);
    CHECK(DS_VECTOR_CDATA(cv, int (*)(int))[1] == f2);
    CHECK(DS_VECTOR_CBEGIN(cv, int (*)(int)) == DS_VECTOR_CDATA(cv, int (*)(int)));
    CHECK(DS_VECTOR_CEND(cv, int (*)(int)) == DS_VECTOR_CBEGIN(cv, int (*)(int)) + 2);

    DS_VECTOR_SET(&v, 0, f2);
    CHECK(DS_VECTOR_GET(&v, int (*)(int), 0) == f2);
    DS_VECTOR_AT(&v, int (*)(int), 0) = f1;
    CHECK(DS_VECTOR_GET(&v, int (*)(int), 0) == f1);

    CHECK(DS_VECTOR_POP(&v, int (*)(int)) == f2);
    CHECK(DS_VECTOR_REMOVE(&v, int (*)(int), 0) == f1);
    CHECK(DS_VECTOR_IS_EMPTY(&v));

    CHECK(DS_VECTOR_RESIZE_FILL(&v, 2, f2) == DS_OK);
    CHECK(DS_VECTOR_GET(&v, int (*)(int), 0) == f2);
    CHECK(DS_VECTOR_GET(&v, int (*)(int), 1) == f2);
    DS_VECTOR_FREE(&v);
}

TEST(test_custom_allocator_and_realloc_fallback) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    CHECK(DS_VECTOR_RESERVE(&v, 2) == DS_OK);
    CHECK(st.allocs == 1);
    CHECK(st.reallocs == 0);
    for (int i = 0; i < 20; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i) == DS_OK);
    }
    for (int i = 0; i < 20; i++) {
        CHECK(DS_VECTOR_GET(&v, int, (size_t)i) == i);
    }
    CHECK(st.reallocs == 0);
    CHECK(st.allocs > 1);
    CHECK(st.frees == st.allocs - 1);
    DS_VECTOR_FREE(&v);
    CHECK(st.frees == st.allocs);
    CHECK(st.live_bytes == 0);
}

TEST(test_nomem_leaves_vector_unchanged) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    CHECK(DS_VECTOR_RESERVE(&v, 2) == DS_OK);
    size_t cap = DS_VECTOR_CAP(&v);
    CHECK(cap >= 2);
    for (size_t i = 0; i < cap; i++) {
        CHECK(DS_VECTOR_PUSH(&v, (int)(10 + i)) == DS_OK);
    }
    CHECK(DS_VECTOR_LEN(&v) == cap);

    st.fail_realloc = true;
    st.fail_alloc = true;
    CHECK(DS_VECTOR_PUSH(&v, 30) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_LEN(&v) == cap);
    CHECK(DS_VECTOR_CAP(&v) == cap);
    CHECK(DS_VECTOR_GET(&v, int, 0) == 10);
    CHECK(DS_VECTOR_GET(&v, int, 1) == 11);

    CHECK(DS_VECTOR_INSERT(&v, 1, 15) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_LEN(&v) == cap);
    CHECK(DS_VECTOR_GET(&v, int, 0) == 10);
    CHECK(DS_VECTOR_GET(&v, int, 1) == 11);

    CHECK(DS_VECTOR_RESIZE(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_LEN(&v) == cap);
    CHECK(DS_VECTOR_RESIZE_FILL(&v, cap + 1, 9) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_LEN(&v) == cap);

    CHECK(DS_VECTOR_RESERVE(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_CAP(&v) == cap);

    st.fail_realloc = false;
    st.fail_alloc = false;
    CHECK(DS_VECTOR_PUSH(&v, 30) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == cap + 1);
    CHECK(DS_VECTOR_GET(&v, int, cap) == 30);
    DS_VECTOR_FREE(&v);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, true);
    ds_vector v2;
    DS_VECTOR_INIT_WITH(&v2, int, &alloc2);
    st2.fail_alloc = true;
    st2.fail_realloc = true;
    CHECK(DS_VECTOR_RESERVE(&v2, 4) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_CAP(&v2) == 0);
    DS_VECTOR_FREE(&v2);
    CHECK(st2.live_bytes == 0);
}

TEST(test_shrink_failure_keeps_allocation) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    for (int i = 0; i < 10; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i) == DS_OK);
    }
    size_t cap = DS_VECTOR_CAP(&v);
    st.fail_realloc = true;
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_ERR_NOMEM);
    CHECK(DS_VECTOR_CAP(&v) == cap);
    CHECK(DS_VECTOR_LEN(&v) == 10);
    for (int i = 0; i < 10; i++) {
        CHECK(DS_VECTOR_GET(&v, int, (size_t)i) == i);
    }
    st.fail_realloc = false;
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 10);
    DS_VECTOR_FREE(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_overflow_is_detected) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    CHECK(DS_VECTOR_RESERVE(&v, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(DS_VECTOR_RESERVE(&v, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    CHECK(DS_VECTOR_CAP(&v) == 0);
    CHECK(st.allocs == 0);
    DS_VECTOR_FREE(&v);
}

TEST(test_exact_fit_and_shrink_without_realloc) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, &alloc);
    CHECK(DS_VECTOR_RESERVE(&v, 3) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 8);
    for (int i = 0; i < 3; i++) {
        CHECK(DS_VECTOR_PUSH(&v, i + 1) == DS_OK);
    }
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 3);
    for (int i = 0; i < 3; i++) {
        CHECK(DS_VECTOR_GET(&v, int, (size_t)i) == i + 1);
    }
    CHECK(DS_VECTOR_PUSH(&v, 4) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 6);
    CHECK(DS_VECTOR_GET(&v, int, 3) == 4);
    DS_VECTOR_CLEAR(&v);
    CHECK(st.live_bytes == DS_VECTOR_CAP(&v) * sizeof(int));
    DS_VECTOR_FREE(&v);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_struct_resize_and_default_allocator_alias) {
    ds_allocator dflt = *ds_allocator_default();
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, struct pair, &dflt);
    struct pair p = {.a = 8, .b = 9};
    CHECK(DS_VECTOR_RESIZE_FILL(&v, 3, p) == DS_OK);
    for (size_t i = 0; i < 3; i++) {
        CHECK(DS_VECTOR_GET(&v, struct pair, i).a == 8);
        CHECK(DS_VECTOR_GET(&v, struct pair, i).b == 9);
    }
    CHECK(DS_VECTOR_RESIZE(&v, 5) == DS_OK);
    CHECK(DS_VECTOR_GET(&v, struct pair, 4).a == 0);
    CHECK(DS_VECTOR_GET(&v, struct pair, 4).b == 0);
    DS_VECTOR_FREE(&v);
}

TEST(test_empty_and_noop_paths) {
    ds_vector v;
    DS_VECTOR_INIT(&v, int);
    CHECK(DS_VECTOR_SHRINK_TO_FIT(&v) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 0);
    CHECK(DS_VECTOR_RESERVE(&v, 0) == DS_OK);
    CHECK(DS_VECTOR_CAP(&v) == 0);
    CHECK(DS_VECTOR_RESIZE(&v, 0) == DS_OK);
    CHECK(DS_VECTOR_LEN(&v) == 0);
    CHECK(DS_VECTOR_BEGIN(&v, int) == nullptr);
    CHECK(DS_VECTOR_END(&v, int) == nullptr);
    const ds_vector *cv = &v;
    CHECK(DS_VECTOR_CBEGIN(cv, int) == nullptr);
    CHECK(DS_VECTOR_CEND(cv, int) == nullptr);
    DS_VECTOR_FREE(&v);
    DS_VECTOR_FREE(&v);
}

TEST(test_direct_runtime_api) {
    ds_vector v;
    ds_vector_init(&v, sizeof(int), nullptr);
    int a = 1;
    int b = 2;
    CHECK(ds_vector_push(&v, &a) == DS_OK);
    CHECK(ds_vector_push(&v, &b) == DS_OK);
    CHECK(ds_vector_len(&v) == 2);
    int out = 0;
    ds_vector_get(&v, 1, &out);
    CHECK(out == 2);
    ds_vector_set(&v, 0, &b);
    ds_vector_get(&v, 0, &out);
    CHECK(out == 2);
    CHECK(*(int *)ds_vector_at(&v, 1) == 2);
    CHECK(*(const int *)ds_vector_cat(&v, 0) == 2);
    CHECK(ds_vector_end(&v) == (char *)ds_vector_data(&v) + 2 * sizeof(int));
    ds_vector_free(&v);
}

int main(void) {
    test_state ts = {0};
    printf("vector tests:\n");
    RUN_TEST(&ts, test_init_and_basic_properties);
    RUN_TEST(&ts, test_push_pop_and_growth);
    RUN_TEST(&ts, test_get_set_at_and_cat);
    RUN_TEST(&ts, test_reserve_and_shrink_to_fit);
    RUN_TEST(&ts, test_insert_and_remove);
    RUN_TEST(&ts, test_resize_and_resize_fill);
    RUN_TEST(&ts, test_iterators);
    RUN_TEST(&ts, test_struct_elements);
    RUN_TEST(&ts, test_pointer_elements);
    RUN_TEST(&ts, test_function_pointer_elements);
    RUN_TEST(&ts, test_custom_allocator_and_realloc_fallback);
    RUN_TEST(&ts, test_nomem_leaves_vector_unchanged);
    RUN_TEST(&ts, test_shrink_failure_keeps_allocation);
    RUN_TEST(&ts, test_overflow_is_detected);
    RUN_TEST(&ts, test_exact_fit_and_shrink_without_realloc);
    RUN_TEST(&ts, test_struct_resize_and_default_allocator_alias);
    RUN_TEST(&ts, test_empty_and_noop_paths);
    RUN_TEST(&ts, test_direct_runtime_api);

    TEST_SUMMARY(&ts);
}
