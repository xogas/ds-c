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

DS_VECTOR_DEFINE(int_vec, int);
DS_VECTOR_DEFINE(pair_vec, struct pair);
DS_VECTOR_DEFINE(int_ptr_vec, int *);
DS_VECTOR_DEFINE(fn_vec, int (*)(int));
DS_VECTOR_DEFINE(long_vec, long);

static int fp_add_one(int value) {
    return value + 1;
}

static int fp_add_two(int value) {
    return value + 2;
}

TEST(test_init_and_basic_properties) {
    int_vec v;
    int_vec_init(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_is_empty(&v));
    CHECK(int_vec_data(&v) == nullptr);
    CHECK(int_vec_begin(&v) == int_vec_end(&v));
    int_vec_free(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 0);
}

TEST(test_push_pop_and_growth) {
    int_vec v;
    int_vec_init(&v);
    for (int i = 0; i < 100; i++) {
        CHECK(int_vec_push(&v, i) == DS_OK);
        CHECK(int_vec_len(&v) == (size_t)i + 1);
    }
    CHECK(int_vec_cap(&v) >= 100);
    CHECK(!int_vec_is_empty(&v));
    for (int i = 0; i < 100; i++) {
        CHECK(int_vec_get(&v, (size_t)i) == i);
    }
    for (int i = 99; i >= 0; i--) {
        CHECK(int_vec_pop(&v) == i);
        CHECK(int_vec_len(&v) == (size_t)i);
    }
    CHECK(int_vec_cap(&v) >= 100);
    int_vec_free(&v);
}

TEST(test_get_set_at_and_cat) {
    int_vec v;
    int_vec_init_with(&v, ds_allocator_default());
    for (int i = 0; i < 4; i++) {
        CHECK(int_vec_push(&v, i) == DS_OK);
    }
    CHECK(int_vec_get(&v, 2) == 2);
    CHECK(*int_vec_at(&v, 1) == 1);
    CHECK(*int_vec_cat(&v, 3) == 3);
    int_vec_set(&v, 2, 20);
    CHECK(int_vec_get(&v, 2) == 20);
    *int_vec_at(&v, 3) = 30;
    CHECK(int_vec_get(&v, 3) == 30);
    CHECK(int_vec_cdata(&v)[0] == 0);

    const int_vec *cv = &v;
    CHECK(int_vec_get(cv, 2) == 20);
    CHECK(*int_vec_cat(cv, 3) == 30);
    CHECK(int_vec_cbegin(cv) == int_vec_cdata(cv));
    CHECK(int_vec_cend(cv) == int_vec_cdata(cv) + int_vec_len(cv));
    int_vec_free(&v);
}

TEST(test_reserve_and_shrink_to_fit) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    CHECK(int_vec_cap(&v) == 0);

    CHECK(int_vec_reserve(&v, 10) == DS_OK);
    CHECK(int_vec_cap(&v) == 16);
    size_t cap_before = int_vec_cap(&v);
    CHECK(int_vec_reserve(&v, 5) == DS_OK);
    CHECK(int_vec_cap(&v) == cap_before);

    for (int i = 0; i < 10; i++) {
        CHECK(int_vec_push(&v, i * i) == DS_OK);
    }
    CHECK(int_vec_len(&v) == 10);
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 10);
    for (int i = 0; i < 10; i++) {
        CHECK(int_vec_get(&v, (size_t)i) == i * i);
    }
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 10);

    int_vec_clear(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 10);
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_data(&v) == nullptr);

    int_vec_free(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_insert_and_remove) {
    int_vec v;
    int_vec_init(&v);
    for (int i = 0; i < 4; i++) {
        CHECK(int_vec_push(&v, i + 1) == DS_OK);
    }
    int expected1[] = {1, 2, 3, 4};
    for (size_t i = 0; i < 4; i++) {
        CHECK(int_vec_get(&v, i) == expected1[i]);
    }

    CHECK(int_vec_insert(&v, 0, 0) == DS_OK);
    CHECK(int_vec_insert(&v, 3, 99) == DS_OK);
    CHECK(int_vec_insert(&v, int_vec_len(&v), 100) == DS_OK);
    int expected2[] = {0, 1, 2, 99, 3, 4, 100};
    CHECK(int_vec_len(&v) == 7);
    for (size_t i = 0; i < 7; i++) {
        CHECK(int_vec_get(&v, i) == expected2[i]);
    }

    CHECK(int_vec_remove(&v, 0) == 0);
    CHECK(int_vec_remove(&v, 2) == 99);
    CHECK(int_vec_remove(&v, int_vec_len(&v) - 1) == 100);
    int expected3[] = {1, 2, 3, 4};
    CHECK(int_vec_len(&v) == 4);
    for (size_t i = 0; i < 4; i++) {
        CHECK(int_vec_get(&v, i) == expected3[i]);
    }
    int_vec_free(&v);
}

TEST(test_resize_and_resize_fill) {
    int_vec v;
    int_vec_init(&v);
    CHECK(int_vec_resize_fill(&v, 4, 7) == DS_OK);
    CHECK(int_vec_len(&v) == 4);
    for (size_t i = 0; i < 4; i++) {
        CHECK(int_vec_get(&v, i) == 7);
    }

    CHECK(int_vec_resize(&v, 2) == DS_OK);
    CHECK(int_vec_len(&v) == 2);
    CHECK(int_vec_get(&v, 0) == 7);
    CHECK(int_vec_get(&v, 1) == 7);

    CHECK(int_vec_resize(&v, 4) == DS_OK);
    CHECK(int_vec_len(&v) == 4);
    CHECK(int_vec_get(&v, 2) == 0);
    CHECK(int_vec_get(&v, 3) == 0);

    CHECK(int_vec_resize_fill(&v, 6, -5) == DS_OK);
    CHECK(int_vec_get(&v, 4) == -5);
    CHECK(int_vec_get(&v, 5) == -5);

    CHECK(int_vec_resize(&v, 0) == DS_OK);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_resize(&v, 0) == DS_OK);
    int_vec_free(&v);
}

TEST(test_iterators) {
    int_vec v;
    int_vec_init(&v);
    for (int i = 0; i < 6; i++) {
        CHECK(int_vec_push(&v, i + 1) == DS_OK);
    }

    int sum = 0;
    for (int *it = int_vec_begin(&v); it != int_vec_end(&v); ++it) {
        sum += *it;
    }
    CHECK(sum == 21);

    for (int *it = int_vec_begin(&v); it != int_vec_end(&v); ++it) {
        *it *= 2;
    }
    const int_vec *cv = &v;
    int sum2 = 0;
    for (const int *it = int_vec_cbegin(cv); it != int_vec_cend(cv); ++it) {
        sum2 += *it;
    }
    CHECK(sum2 == 42);
    int_vec_free(&v);
}

TEST(test_struct_elements) {
    pair_vec v;
    pair_vec_init(&v);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_vec_push(&v, p1) == DS_OK);
    CHECK(pair_vec_push(&v, p2) == DS_OK);
    CHECK(pair_vec_insert(&v, 1, ((struct pair){.a = 5, .b = 6})) == DS_OK);
    CHECK(pair_vec_len(&v) == 3);
    CHECK(pair_vec_get(&v, 0).a == 1);
    CHECK(pair_vec_get(&v, 1).a == 5);
    CHECK(pair_vec_get(&v, 1).b == 6);
    CHECK(pair_vec_get(&v, 2).b == 4);
    struct pair removed = pair_vec_remove(&v, 1);
    CHECK(removed.a == 5);
    CHECK(removed.b == 6);
    struct pair popped = pair_vec_pop(&v);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    pair_vec_at(&v, 0)->b = 20;
    CHECK(pair_vec_cat(&v, 0)->b == 20);
    pair_vec_free(&v);
}

TEST(test_pointer_elements) {
    int_ptr_vec v;
    int_ptr_vec_init(&v);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(int_ptr_vec_push(&v, pa) == DS_OK);
    CHECK(int_ptr_vec_push(&v, pb) == DS_OK);
    CHECK(int_ptr_vec_push(&v, nullptr) == DS_OK);
    CHECK(int_ptr_vec_get(&v, 0) == pa);
    CHECK(int_ptr_vec_get(&v, 1) == pb);
    CHECK(int_ptr_vec_get(&v, 2) == nullptr);
    CHECK(*int_ptr_vec_get(&v, 0) == 1);
    int_ptr_vec_set(&v, 0, pb);
    CHECK(int_ptr_vec_get(&v, 0) == pb);
    int_ptr_vec_free(&v);
}

TEST(test_typed_value_conversion) {
    long_vec v;
    long_vec_init(&v);

    CHECK(long_vec_push(&v, 1) == DS_OK);
    CHECK(long_vec_get(&v, 0) == 1L);
    CHECK(long_vec_resize_fill(&v, 2, -1) == DS_OK);
    CHECK(long_vec_get(&v, 1) == -1L);
    long_vec_free(&v);
}

TEST(test_typed_zero_initialization) {
    int_ptr_vec v;
    int_ptr_vec_init(&v);

    CHECK(int_ptr_vec_resize(&v, 3) == DS_OK);
    for (size_t i = 0; i < 3; i++) {
        CHECK(int_ptr_vec_get(&v, i) == nullptr);
    }
    int_ptr_vec_free(&v);
}

TEST(test_function_pointer_elements) {
    fn_vec v;
    fn_vec_init(&v);
    int (*f1)(int) = fp_add_one;
    int (*f2)(int) = fp_add_two;

    CHECK(fn_vec_push(&v, f1) == DS_OK);
    CHECK(fn_vec_push(&v, f2) == DS_OK);
    CHECK(fn_vec_len(&v) == 2);
    CHECK(fn_vec_get(&v, 0) == f1);
    int (*got)(int) = fn_vec_get(&v, 1);
    CHECK(got(5) == 7);
    CHECK(*fn_vec_at(&v, 0) == f1);
    CHECK(*fn_vec_cat(&v, 1) == f2);
    CHECK(fn_vec_data(&v)[0] == f1);
    CHECK(fn_vec_end(&v) == fn_vec_begin(&v) + 2);

    const fn_vec *cv = &v;
    CHECK(fn_vec_get(cv, 0) == f1);
    CHECK(*fn_vec_cat(cv, 0) == f1);
    CHECK(fn_vec_cdata(cv)[1] == f2);
    CHECK(fn_vec_cbegin(cv) == fn_vec_cdata(cv));
    CHECK(fn_vec_cend(cv) == fn_vec_cbegin(cv) + 2);

    fn_vec_set(&v, 0, f2);
    CHECK(fn_vec_get(&v, 0) == f2);
    *fn_vec_at(&v, 0) = f1;
    CHECK(fn_vec_get(&v, 0) == f1);

    CHECK(fn_vec_pop(&v) == f2);
    CHECK(fn_vec_remove(&v, 0) == f1);
    CHECK(fn_vec_is_empty(&v));

    CHECK(fn_vec_resize_fill(&v, 2, f2) == DS_OK);
    CHECK(fn_vec_get(&v, 0) == f2);
    CHECK(fn_vec_get(&v, 1) == f2);
    fn_vec_free(&v);
}

TEST(test_custom_allocator_and_realloc_fallback) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    CHECK(int_vec_reserve(&v, 2) == DS_OK);
    CHECK(st.allocs == 1);
    CHECK(st.reallocs == 0);
    for (int i = 0; i < 20; i++) {
        CHECK(int_vec_push(&v, i) == DS_OK);
    }
    for (int i = 0; i < 20; i++) {
        CHECK(int_vec_get(&v, (size_t)i) == i);
    }
    CHECK(st.reallocs == 0);
    CHECK(st.allocs > 1);
    CHECK(st.frees == st.allocs - 1);
    int_vec_free(&v);
    CHECK(st.frees == st.allocs);
    CHECK(st.live_bytes == 0);
}

TEST(test_nomem_leaves_vector_unchanged) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    CHECK(int_vec_reserve(&v, 2) == DS_OK);
    size_t cap = int_vec_cap(&v);
    CHECK(cap >= 2);
    for (size_t i = 0; i < cap; i++) {
        CHECK(int_vec_push(&v, (int)(10 + i)) == DS_OK);
    }
    CHECK(int_vec_len(&v) == cap);

    st.fail_realloc = true;
    st.fail_alloc = true;
    CHECK(int_vec_push(&v, 30) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_get(&v, 0) == 10);
    CHECK(int_vec_get(&v, 1) == 11);

    CHECK(int_vec_insert(&v, 1, 15) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_get(&v, 0) == 10);
    CHECK(int_vec_get(&v, 1) == 11);

    CHECK(int_vec_resize(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_resize_fill(&v, cap + 1, 9) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);

    CHECK(int_vec_reserve(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(int_vec_cap(&v) == cap);

    st.fail_realloc = false;
    st.fail_alloc = false;
    CHECK(int_vec_push(&v, 30) == DS_OK);
    CHECK(int_vec_len(&v) == cap + 1);
    CHECK(int_vec_get(&v, cap) == 30);
    int_vec_free(&v);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, true);
    int_vec v2;
    int_vec_init_with(&v2, &alloc2);
    st2.fail_alloc = true;
    st2.fail_realloc = true;
    CHECK(int_vec_reserve(&v2, 4) == DS_ERR_NOMEM);
    CHECK(int_vec_cap(&v2) == 0);
    int_vec_free(&v2);
    CHECK(st2.live_bytes == 0);
}

TEST(test_shrink_failure_keeps_allocation) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    for (int i = 0; i < 10; i++) {
        CHECK(int_vec_push(&v, i) == DS_OK);
    }
    size_t cap = int_vec_cap(&v);
    st.fail_realloc = true;
    CHECK(int_vec_shrink_to_fit(&v) == DS_ERR_NOMEM);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_len(&v) == 10);
    for (int i = 0; i < 10; i++) {
        CHECK(int_vec_get(&v, (size_t)i) == i);
    }
    st.fail_realloc = false;
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 10);
    int_vec_free(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);
}

TEST(test_overflow_is_detected) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;

    CHECK(int_vec_reserve(&v, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(int_vec_reserve(&v, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    CHECK(int_vec_reserve(&v, max_cap + 1) == DS_ERR_OVERFLOW);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(st.allocs == 0);

    st.fail_alloc = true;
    st.fail_realloc = true;
    CHECK(int_vec_reserve(&v, max_cap) == DS_ERR_NOMEM);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(st.live_bytes == 0);
    int_vec_free(&v);
}

TEST(test_exact_fit_and_shrink_without_realloc) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    int_vec v;
    int_vec_init_with(&v, &alloc);
    CHECK(int_vec_reserve(&v, 3) == DS_OK);
    CHECK(int_vec_cap(&v) == 8);
    for (int i = 0; i < 3; i++) {
        CHECK(int_vec_push(&v, i + 1) == DS_OK);
    }
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 3);
    for (int i = 0; i < 3; i++) {
        CHECK(int_vec_get(&v, (size_t)i) == i + 1);
    }
    CHECK(int_vec_push(&v, 4) == DS_OK);
    CHECK(int_vec_cap(&v) == 6);
    CHECK(int_vec_get(&v, 3) == 4);
    int_vec_clear(&v);
    CHECK(st.live_bytes == int_vec_cap(&v) * sizeof(int));
    int_vec_free(&v);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

TEST(test_struct_resize_and_default_allocator_alias) {
    ds_allocator dflt = *ds_allocator_default();
    pair_vec v;
    pair_vec_init_with(&v, &dflt);
    struct pair p = {.a = 8, .b = 9};
    CHECK(pair_vec_resize_fill(&v, 3, p) == DS_OK);
    for (size_t i = 0; i < 3; i++) {
        CHECK(pair_vec_get(&v, i).a == 8);
        CHECK(pair_vec_get(&v, i).b == 9);
    }
    CHECK(pair_vec_resize(&v, 5) == DS_OK);
    CHECK(pair_vec_get(&v, 4).a == 0);
    CHECK(pair_vec_get(&v, 4).b == 0);
    pair_vec_free(&v);
}

TEST(test_empty_and_noop_paths) {
    int_vec v;
    int_vec_init(&v);
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_reserve(&v, 0) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_resize(&v, 0) == DS_OK);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_begin(&v) == nullptr);
    CHECK(int_vec_end(&v) == nullptr);
    const int_vec *cv = &v;
    CHECK(int_vec_cbegin(cv) == nullptr);
    CHECK(int_vec_cend(cv) == nullptr);
    int_vec_free(&v);
    int_vec_free(&v);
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
    RUN_TEST(&ts, test_typed_value_conversion);
    RUN_TEST(&ts, test_typed_zero_initialization);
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
