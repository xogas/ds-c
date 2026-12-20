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
DS_VECTOR_DEFINE(long_vec, long);

static bool int_vec_has_sequence(const int_vec *v, int first) {
    for (size_t i = 0; i < int_vec_len(v); i++) {
        if (int_vec_get(v, i) != first + (int)i) {
            return false;
        }
    }
    return true;
}

TEST(test_init_and_empty) {
    int_vec v;
    int_vec_init(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_is_empty(&v));
    CHECK(int_vec_data(&v) == nullptr);
    CHECK(int_vec_begin(&v) == nullptr);
    CHECK(int_vec_end(&v) == nullptr);

    const int_vec *cv = &v;
    CHECK(int_vec_cbegin(cv) == nullptr);
    CHECK(int_vec_cend(cv) == nullptr);

    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_reserve(&v, 0) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_resize(&v, 0) == DS_OK);
    CHECK(int_vec_len(&v) == 0);
    int_vec_free(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 0);
    int_vec_free(&v);
}

TEST(test_push_pop_and_access) {
    int_vec v;
    int_vec_init_with(&v, ds_allocator_default());

    CHECK(int_vec_push(&v, 42) == DS_OK);
    CHECK(int_vec_len(&v) == 1);
    CHECK(int_vec_get(&v, 0) == 42);
    CHECK(int_vec_pop(&v) == 42);
    CHECK(int_vec_is_empty(&v));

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

    int_vec it;
    int_vec_init(&it);
    for (int i = 0; i < 6; i++) {
        CHECK(int_vec_push(&it, i + 1) == DS_OK);
    }
    int sum = 0;
    for (int *p = int_vec_begin(&it); p != int_vec_end(&it); ++p) {
        sum += *p;
    }
    CHECK(sum == 21);
    for (int *p = int_vec_begin(&it); p != int_vec_end(&it); ++p) {
        *p *= 2;
    }
    const int_vec *cit = &it;
    sum = 0;
    for (const int *p = int_vec_cbegin(cit); p != int_vec_cend(cit); ++p) {
        sum += *p;
    }
    CHECK(sum == 42);
    int_vec_free(&it);
}

TEST(test_insert_remove_resize) {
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

    int_vec r;
    int_vec_init(&r);
    CHECK(int_vec_resize_fill(&r, 4, 7) == DS_OK);
    CHECK(int_vec_len(&r) == 4);
    for (size_t i = 0; i < 4; i++) {
        CHECK(int_vec_get(&r, i) == 7);
    }
    CHECK(int_vec_resize(&r, 2) == DS_OK);
    CHECK(int_vec_len(&r) == 2);
    CHECK(int_vec_get(&r, 0) == 7);
    CHECK(int_vec_get(&r, 1) == 7);
    CHECK(int_vec_resize(&r, 4) == DS_OK);
    CHECK(int_vec_len(&r) == 4);
    CHECK(int_vec_get(&r, 2) == 0);
    CHECK(int_vec_get(&r, 3) == 0);
    CHECK(int_vec_resize_fill(&r, 6, -5) == DS_OK);
    CHECK(int_vec_get(&r, 4) == -5);
    CHECK(int_vec_get(&r, 5) == -5);
    CHECK(int_vec_resize(&r, 0) == DS_OK);
    CHECK(int_vec_len(&r) == 0);
    CHECK(int_vec_resize(&r, 0) == DS_OK);
    int_vec_free(&r);
}

TEST(test_capacity_and_overflow) {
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
    CHECK(st.live_bytes == int_vec_cap(&v) * sizeof(int));
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 10);

    int_vec_clear(&v);
    CHECK(int_vec_len(&v) == 0);
    CHECK(int_vec_cap(&v) == 10);
    CHECK(st.live_bytes == int_vec_cap(&v) * sizeof(int));
    CHECK(int_vec_shrink_to_fit(&v) == DS_OK);
    CHECK(int_vec_cap(&v) == 0);
    CHECK(int_vec_data(&v) == nullptr);
    int_vec_free(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, false);
    int_vec v2;
    int_vec_init_with(&v2, &alloc2);
    CHECK(int_vec_reserve(&v2, 2) == DS_OK);
    CHECK(st2.allocs == 1);
    CHECK(st2.reallocs == 0);
    for (int i = 0; i < 20; i++) {
        CHECK(int_vec_push(&v2, i) == DS_OK);
    }
    for (int i = 0; i < 20; i++) {
        CHECK(int_vec_get(&v2, (size_t)i) == i);
    }
    CHECK(st2.reallocs == 0);
    CHECK(st2.allocs > 1);
    CHECK(st2.frees == st2.allocs - 1);
    int_vec_free(&v2);
    CHECK(st2.frees == st2.allocs);
    CHECK(st2.live_bytes == 0);

    track_state st3 = {0};
    ds_allocator alloc3 = make_tracker(&st3, true);
    int_vec v3;
    int_vec_init_with(&v3, &alloc3);
    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;

    CHECK(int_vec_reserve(&v3, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(int_vec_reserve(&v3, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    CHECK(int_vec_reserve(&v3, max_cap + 1) == DS_ERR_OVERFLOW);
    CHECK(int_vec_cap(&v3) == 0);
    CHECK(st3.allocs == 0);

    st3.fail_alloc = true;
    st3.fail_realloc = true;
    CHECK(int_vec_reserve(&v3, max_cap) == DS_ERR_NOMEM);
    CHECK(int_vec_cap(&v3) == 0);
    CHECK(st3.live_bytes == 0);
    int_vec_free(&v3);
    CHECK(st3.allocs == st3.frees);
    CHECK(st3.live_bytes == 0);
}

TEST(test_allocation_failure) {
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
    void *data_before = int_vec_data(&v);
    size_t live_before = st.live_bytes;

    st.fail_realloc = true;
    st.fail_alloc = true;
    CHECK(int_vec_push(&v, 30) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_data(&v) == data_before);
    CHECK(st.live_bytes == live_before);
    CHECK(int_vec_has_sequence(&v, 10));

    CHECK(int_vec_insert(&v, 1, 15) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_data(&v) == data_before);
    CHECK(st.live_bytes == live_before);
    CHECK(int_vec_has_sequence(&v, 10));

    CHECK(int_vec_resize(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_data(&v) == data_before);
    CHECK(st.live_bytes == live_before);
    CHECK(int_vec_has_sequence(&v, 10));

    CHECK(int_vec_resize_fill(&v, cap + 1, 9) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_data(&v) == data_before);
    CHECK(st.live_bytes == live_before);
    CHECK(int_vec_has_sequence(&v, 10));

    CHECK(int_vec_reserve(&v, cap + 1) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v) == cap);
    CHECK(int_vec_cap(&v) == cap);
    CHECK(int_vec_data(&v) == data_before);
    CHECK(st.live_bytes == live_before);
    CHECK(int_vec_has_sequence(&v, 10));

    st.fail_realloc = false;
    st.fail_alloc = false;
    CHECK(int_vec_push(&v, 30) == DS_OK);
    CHECK(int_vec_len(&v) == cap + 1);
    CHECK(int_vec_get(&v, cap) == 30);
    int_vec_free(&v);
    CHECK(st.allocs == st.frees);
    CHECK(st.live_bytes == 0);

    track_state st2 = {0};
    ds_allocator alloc2 = make_tracker(&st2, true);
    int_vec v2;
    int_vec_init_with(&v2, &alloc2);
    st2.fail_alloc = true;
    st2.fail_realloc = true;
    CHECK(int_vec_reserve(&v2, 4) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v2) == 0);
    CHECK(int_vec_cap(&v2) == 0);
    CHECK(int_vec_data(&v2) == nullptr);
    CHECK(st2.live_bytes == 0);
    int_vec_free(&v2);
    CHECK(st2.allocs == st2.frees);
    CHECK(st2.live_bytes == 0);

    track_state st3 = {0};
    ds_allocator alloc3 = make_tracker(&st3, true);
    int_vec v3;
    int_vec_init_with(&v3, &alloc3);
    for (int i = 0; i < 10; i++) {
        CHECK(int_vec_push(&v3, i) == DS_OK);
    }
    size_t cap3 = int_vec_cap(&v3);
    void *data3 = int_vec_data(&v3);
    size_t live3 = st3.live_bytes;
    st3.fail_alloc = true;
    st3.fail_realloc = true;
    CHECK(int_vec_shrink_to_fit(&v3) == DS_ERR_NOMEM);
    CHECK(int_vec_len(&v3) == 10);
    CHECK(int_vec_cap(&v3) == cap3);
    CHECK(int_vec_data(&v3) == data3);
    CHECK(st3.live_bytes == live3);
    CHECK(int_vec_has_sequence(&v3, 0));
    st3.fail_alloc = false;
    st3.fail_realloc = false;
    CHECK(int_vec_shrink_to_fit(&v3) == DS_OK);
    CHECK(int_vec_cap(&v3) == 10);
    CHECK(int_vec_has_sequence(&v3, 0));
    int_vec_free(&v3);
    CHECK(st3.allocs == st3.frees);
    CHECK(st3.live_bytes == 0);
}

TEST(test_typed_elements) {
    pair_vec pairs;
    pair_vec_init(&pairs);
    struct pair p1 = {.a = 1, .b = 2};
    struct pair p2 = {.a = 3, .b = 4};
    CHECK(pair_vec_push(&pairs, p1) == DS_OK);
    CHECK(pair_vec_push(&pairs, p2) == DS_OK);
    CHECK(pair_vec_insert(&pairs, 1, ((struct pair){.a = 5, .b = 6})) == DS_OK);
    CHECK(pair_vec_len(&pairs) == 3);
    CHECK(pair_vec_get(&pairs, 0).a == 1);
    CHECK(pair_vec_get(&pairs, 1).a == 5);
    CHECK(pair_vec_get(&pairs, 1).b == 6);
    CHECK(pair_vec_get(&pairs, 2).b == 4);
    struct pair removed = pair_vec_remove(&pairs, 1);
    CHECK(removed.a == 5);
    CHECK(removed.b == 6);
    struct pair popped = pair_vec_pop(&pairs);
    CHECK(popped.a == 3);
    CHECK(popped.b == 4);
    pair_vec_at(&pairs, 0)->b = 20;
    CHECK(pair_vec_cat(&pairs, 0)->b == 20);
    pair_vec_free(&pairs);

    int_ptr_vec ptrs;
    int_ptr_vec_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    CHECK(int_ptr_vec_push(&ptrs, pa) == DS_OK);
    CHECK(int_ptr_vec_push(&ptrs, pb) == DS_OK);
    CHECK(int_ptr_vec_push(&ptrs, nullptr) == DS_OK);
    CHECK(int_ptr_vec_get(&ptrs, 0) == pa);
    CHECK(int_ptr_vec_get(&ptrs, 1) == pb);
    CHECK(int_ptr_vec_get(&ptrs, 2) == nullptr);
    CHECK(*int_ptr_vec_get(&ptrs, 0) == 1);
    int_ptr_vec_set(&ptrs, 0, pb);
    CHECK(int_ptr_vec_get(&ptrs, 0) == pb);
    int_ptr_vec_free(&ptrs);

    int_ptr_vec zeros;
    int_ptr_vec_init(&zeros);
    CHECK(int_ptr_vec_resize(&zeros, 3) == DS_OK);
    for (size_t i = 0; i < 3; i++) {
        CHECK(int_ptr_vec_get(&zeros, i) == nullptr);
    }
    int_ptr_vec_free(&zeros);

    long_vec longs;
    long_vec_init(&longs);
    CHECK(long_vec_push(&longs, 1) == DS_OK);
    CHECK(long_vec_get(&longs, 0) == 1L);
    CHECK(long_vec_resize_fill(&longs, 2, -1) == DS_OK);
    CHECK(long_vec_get(&longs, 1) == -1L);
    long_vec_free(&longs);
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
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_access);
    RUN_TEST(&ts, test_insert_remove_resize);
    RUN_TEST(&ts, test_capacity_and_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    RUN_TEST(&ts, test_typed_elements);
    RUN_TEST(&ts, test_direct_runtime_api);
    TEST_SUMMARY(&ts);
}
