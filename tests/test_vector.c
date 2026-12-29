#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/vector.h"
#include "test.h"

struct pair {
    int a;
    int b;
};

DS_VECTOR_DEFINE(int_vec, int);
DS_VECTOR_DEFINE(pair_vec, struct pair);
DS_VECTOR_DEFINE(int_ptr_vec, int *);
DS_VECTOR_DEFINE(long_vec, long);

TEST(test_init_and_empty) {
    struct int_vec v;
    int_vec_init(&v);
    TEST_ASSERT(int_vec_len(&v) == 0);
    TEST_ASSERT(int_vec_cap(&v) == 0);
    TEST_ASSERT(int_vec_data(&v) == nullptr);

    const struct int_vec *cv = &v;
    TEST_ASSERT(int_vec_cdata(cv) == nullptr);

    TEST_ASSERT(int_vec_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 0);
    TEST_ASSERT(int_vec_reserve(&v, 0) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 0);
    TEST_ASSERT(int_vec_resize(&v, 0) == DS_OK);
    TEST_ASSERT(int_vec_len(&v) == 0);
    int_vec_free(&v);
    TEST_ASSERT(int_vec_len(&v) == 0);
    TEST_ASSERT(int_vec_cap(&v) == 0);
    int_vec_free(&v);
}

TEST(test_push_remove_and_access) {
    struct int_vec v;
    int_vec_init(&v);

    TEST_ASSERT(int_vec_push(&v, 42) == DS_OK);
    TEST_ASSERT(int_vec_len(&v) == 1);
    TEST_ASSERT(int_vec_get(&v, 0) == 42);
    TEST_ASSERT(int_vec_remove(&v, 0) == 42);
    TEST_ASSERT(int_vec_len(&v) == 0);

    for (int i = 0; i < 100; i++) {
        TEST_ASSERT(int_vec_push(&v, i) == DS_OK);
        TEST_ASSERT(int_vec_len(&v) == (size_t)i + 1);
    }
    TEST_ASSERT(int_vec_cap(&v) >= 100);
    for (int i = 0; i < 100; i++) {
        TEST_ASSERT(int_vec_get(&v, (size_t)i) == i);
    }
    for (int i = 99; i >= 0; i--) {
        TEST_ASSERT(int_vec_remove(&v, int_vec_len(&v) - 1) == i);
        TEST_ASSERT(int_vec_len(&v) == (size_t)i);
    }
    TEST_ASSERT(int_vec_cap(&v) >= 100);

    for (int i = 0; i < 4; i++) {
        TEST_ASSERT(int_vec_push(&v, i) == DS_OK);
    }
    TEST_ASSERT(int_vec_get(&v, 2) == 2);
    TEST_ASSERT(int_vec_data(&v)[1] == 1);
    TEST_ASSERT(int_vec_cdata(&v)[3] == 3);
    int_vec_set(&v, 2, 20);
    TEST_ASSERT(int_vec_get(&v, 2) == 20);
    int_vec_data(&v)[3] = 30;
    TEST_ASSERT(int_vec_get(&v, 3) == 30);
    TEST_ASSERT(int_vec_cdata(&v)[0] == 0);

    const struct int_vec *cv = &v;
    TEST_ASSERT(int_vec_get(cv, 2) == 20);
    TEST_ASSERT(int_vec_cdata(cv)[3] == 30);
    int_vec_free(&v);

    struct int_vec it;
    int_vec_init(&it);
    for (int i = 0; i < 6; i++) {
        TEST_ASSERT(int_vec_push(&it, i + 1) == DS_OK);
    }
    int *first = int_vec_data(&it);
    int *last = first + int_vec_len(&it);
    int sum = 0;
    for (int *p = first; p != last; ++p) {
        sum += *p;
    }
    TEST_ASSERT(sum == 21);
    for (int *p = first; p != last; ++p) {
        *p *= 2;
    }
    const struct int_vec *cit = &it;
    const int *cfirst = int_vec_cdata(cit);
    const int *clast = cfirst + int_vec_len(cit);
    sum = 0;
    for (const int *p = cfirst; p != clast; ++p) {
        sum += *p;
    }
    TEST_ASSERT(sum == 42);
    int_vec_free(&it);
}

TEST(test_insert_remove_resize) {
    struct int_vec v;
    int_vec_init(&v);
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT(int_vec_push(&v, i + 1) == DS_OK);
    }
    int expected1[] = { 1, 2, 3, 4 };
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(int_vec_get(&v, i) == expected1[i]);
    }

    TEST_ASSERT(int_vec_insert(&v, 0, 0) == DS_OK);
    TEST_ASSERT(int_vec_insert(&v, 3, 99) == DS_OK);
    TEST_ASSERT(int_vec_insert(&v, int_vec_len(&v), 100) == DS_OK);
    int expected2[] = { 0, 1, 2, 99, 3, 4, 100 };
    TEST_ASSERT(int_vec_len(&v) == 7);
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(int_vec_get(&v, i) == expected2[i]);
    }

    TEST_ASSERT(int_vec_remove(&v, 0) == 0);
    TEST_ASSERT(int_vec_remove(&v, 2) == 99);
    TEST_ASSERT(int_vec_remove(&v, int_vec_len(&v) - 1) == 100);
    int expected3[] = { 1, 2, 3, 4 };
    TEST_ASSERT(int_vec_len(&v) == 4);
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(int_vec_get(&v, i) == expected3[i]);
    }
    int_vec_free(&v);

    struct int_vec r;
    int_vec_init(&r);
    TEST_ASSERT(int_vec_resize_fill(&r, 4, 7) == DS_OK);
    TEST_ASSERT(int_vec_len(&r) == 4);
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(int_vec_get(&r, i) == 7);
    }
    TEST_ASSERT(int_vec_resize(&r, 2) == DS_OK);
    TEST_ASSERT(int_vec_len(&r) == 2);
    TEST_ASSERT(int_vec_get(&r, 0) == 7);
    TEST_ASSERT(int_vec_get(&r, 1) == 7);
    TEST_ASSERT(int_vec_resize(&r, 4) == DS_OK);
    TEST_ASSERT(int_vec_len(&r) == 4);
    TEST_ASSERT(int_vec_get(&r, 2) == 0);
    TEST_ASSERT(int_vec_get(&r, 3) == 0);
    TEST_ASSERT(int_vec_resize_fill(&r, 6, -5) == DS_OK);
    TEST_ASSERT(int_vec_get(&r, 4) == -5);
    TEST_ASSERT(int_vec_get(&r, 5) == -5);
    TEST_ASSERT(int_vec_resize(&r, 0) == DS_OK);
    TEST_ASSERT(int_vec_len(&r) == 0);
    TEST_ASSERT(int_vec_resize(&r, 0) == DS_OK);
    int_vec_free(&r);
}

TEST(test_capacity_and_overflow) {
    struct int_vec v;
    int_vec_init(&v);
    TEST_ASSERT(int_vec_cap(&v) == 0);

    TEST_ASSERT(int_vec_reserve(&v, 10) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 16);
    size_t cap_before = int_vec_cap(&v);
    TEST_ASSERT(int_vec_reserve(&v, 5) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == cap_before);
    for (int i = 0; i < 10; i++) {
        TEST_ASSERT(int_vec_push(&v, i * i) == DS_OK);
    }
    TEST_ASSERT(int_vec_len(&v) == 10);
    TEST_ASSERT(int_vec_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 10);
    for (int i = 0; i < 10; i++) {
        TEST_ASSERT(int_vec_get(&v, (size_t)i) == i * i);
    }
    TEST_ASSERT(int_vec_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 10);

    TEST_ASSERT(int_vec_resize(&v, 0) == DS_OK);
    TEST_ASSERT(int_vec_len(&v) == 0);
    TEST_ASSERT(int_vec_cap(&v) == 10);
    TEST_ASSERT(int_vec_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(int_vec_cap(&v) == 0);
    TEST_ASSERT(int_vec_data(&v) == nullptr);
    int_vec_free(&v);

    struct int_vec huge;
    int_vec_init(&huge);
    size_t size_cap = SIZE_MAX / sizeof(int);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
    TEST_ASSERT(int_vec_reserve(&huge, SIZE_MAX) == DS_ERR_OVERFLOW);
    TEST_ASSERT(int_vec_reserve(&huge, SIZE_MAX / sizeof(int) + 1) == DS_ERR_OVERFLOW);
    TEST_ASSERT(int_vec_reserve(&huge, max_cap + 1) == DS_ERR_OVERFLOW);
    TEST_ASSERT(int_vec_cap(&huge) == 0);
    int_vec_free(&huge);
}

TEST(test_typed_elements) {
    struct pair_vec pairs;
    pair_vec_init(&pairs);
    struct pair p1 = { .a = 1, .b = 2 };
    struct pair p2 = { .a = 3, .b = 4 };
    TEST_ASSERT(pair_vec_push(&pairs, p1) == DS_OK);
    TEST_ASSERT(pair_vec_push(&pairs, p2) == DS_OK);
    TEST_ASSERT(pair_vec_insert(&pairs, 1, ((struct pair){ .a = 5, .b = 6 })) == DS_OK);
    TEST_ASSERT(pair_vec_len(&pairs) == 3);
    TEST_ASSERT(pair_vec_get(&pairs, 0).a == 1);
    TEST_ASSERT(pair_vec_get(&pairs, 1).a == 5);
    TEST_ASSERT(pair_vec_get(&pairs, 1).b == 6);
    TEST_ASSERT(pair_vec_get(&pairs, 2).b == 4);
    struct pair removed = pair_vec_remove(&pairs, 1);
    TEST_ASSERT(removed.a == 5);
    TEST_ASSERT(removed.b == 6);
    struct pair last = pair_vec_remove(&pairs, pair_vec_len(&pairs) - 1);
    TEST_ASSERT(last.a == 3);
    TEST_ASSERT(last.b == 4);
    pair_vec_data(&pairs)[0].b = 20;
    TEST_ASSERT(pair_vec_cdata(&pairs)[0].b == 20);
    pair_vec_free(&pairs);

    struct int_ptr_vec ptrs;
    int_ptr_vec_init(&ptrs);
    int a = 1;
    int b = 2;
    int *pa = &a;
    int *pb = &b;
    TEST_ASSERT(int_ptr_vec_push(&ptrs, pa) == DS_OK);
    TEST_ASSERT(int_ptr_vec_push(&ptrs, pb) == DS_OK);
    TEST_ASSERT(int_ptr_vec_push(&ptrs, nullptr) == DS_OK);
    TEST_ASSERT(int_ptr_vec_get(&ptrs, 0) == pa);
    TEST_ASSERT(int_ptr_vec_get(&ptrs, 1) == pb);
    TEST_ASSERT(int_ptr_vec_get(&ptrs, 2) == nullptr);
    TEST_ASSERT(*int_ptr_vec_get(&ptrs, 0) == 1);
    int_ptr_vec_set(&ptrs, 0, pb);
    TEST_ASSERT(int_ptr_vec_get(&ptrs, 0) == pb);
    int_ptr_vec_free(&ptrs);

    struct int_ptr_vec zeros;
    int_ptr_vec_init(&zeros);
    TEST_ASSERT(int_ptr_vec_resize(&zeros, 3) == DS_OK);
    for (size_t i = 0; i < 3; i++) {
        TEST_ASSERT(int_ptr_vec_get(&zeros, i) == nullptr);
    }
    int_ptr_vec_free(&zeros);

    struct long_vec longs;
    long_vec_init(&longs);
    TEST_ASSERT(long_vec_push(&longs, 1) == DS_OK);
    TEST_ASSERT(long_vec_get(&longs, 0) == 1L);
    TEST_ASSERT(long_vec_resize_fill(&longs, 2, -1) == DS_OK);
    TEST_ASSERT(long_vec_get(&longs, 1) == -1L);
    long_vec_free(&longs);
}

TEST(test_direct_runtime_api) {
    struct ds_vector v;
    ds_vector_init(&v, sizeof(int));
    int a = 1;
    int b = 2;
    TEST_ASSERT(ds_vector_push(&v, &a) == DS_OK);
    TEST_ASSERT(ds_vector_push(&v, &b) == DS_OK);
    TEST_ASSERT(ds_vector_len(&v) == 2);
    int out = 0;
    ds_vector_get(&v, 1, &out);
    TEST_ASSERT(out == 2);
    ds_vector_set(&v, 0, &b);
    ds_vector_get(&v, 0, &out);
    TEST_ASSERT(out == 2);
    TEST_ASSERT(((int *)ds_vector_data(&v))[1] == 2);
    TEST_ASSERT(((const int *)ds_vector_cdata(&v))[0] == 2);
    ds_vector_free(&v);
}

int main(void) {
    struct test_state state = { 0 };
    printf("vector tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_push_remove_and_access);
    RUN_TEST(&state, test_insert_remove_resize);
    RUN_TEST(&state, test_capacity_and_overflow);
    RUN_TEST(&state, test_typed_elements);
    RUN_TEST(&state, test_direct_runtime_api);
    TEST_SUMMARY(&state);
}
