#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/vector.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_vector v;
    ds_vector_init(&v);
    TEST_ASSERT(v.len == 0);
    TEST_ASSERT(v.cap == 0);
    TEST_ASSERT(v.data == nullptr);

    TEST_ASSERT(ds_vector_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(v.cap == 0);
    TEST_ASSERT(ds_vector_reserve(&v, 0) == DS_OK);
    TEST_ASSERT(v.cap == 0);
    TEST_ASSERT(ds_vector_resize(&v, 0, 0) == DS_OK);
    TEST_ASSERT(v.len == 0);
    ds_vector_free(&v);
    TEST_ASSERT(v.len == 0);
    TEST_ASSERT(v.cap == 0);
    TEST_ASSERT(v.data == nullptr);
    ds_vector_free(&v);
}

TEST(test_push_remove_and_access) {
    struct ds_vector v;
    ds_vector_init(&v);

    TEST_ASSERT(ds_vector_push(&v, 42) == DS_OK);
    TEST_ASSERT(v.len == 1);
    TEST_ASSERT(v.cap == 8);
    TEST_ASSERT(ds_vector_get(&v, 0) == 42);
    TEST_ASSERT(ds_vector_remove(&v, 0) == 42);
    TEST_ASSERT(v.len == 0);

    TEST_ASSERT(ds_vector_push(&v, INT32_MIN) == DS_OK);
    TEST_ASSERT(ds_vector_push(&v, INT32_MAX) == DS_OK);
    TEST_ASSERT(ds_vector_get(&v, 0) == INT32_MIN);
    TEST_ASSERT(ds_vector_get(&v, 1) == INT32_MAX);
    TEST_ASSERT(ds_vector_remove(&v, 0) == INT32_MIN);
    TEST_ASSERT(ds_vector_remove(&v, 0) == INT32_MAX);
    TEST_ASSERT(v.len == 0);

    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_vector_push(&v, i) == DS_OK);
        TEST_ASSERT(v.len == (size_t)i + 1);
    }
    TEST_ASSERT(v.cap >= 100);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_vector_get(&v, (size_t)i) == i);
    }

    ds_vector_set(&v, 2, 20);
    TEST_ASSERT(ds_vector_get(&v, 2) == 20);
    v.data[3] = 30;

    TEST_ASSERT(ds_vector_remove(&v, v.len - 1) == 99);
    TEST_ASSERT(ds_vector_remove(&v, 2) == 20);
    TEST_ASSERT(v.len == 98);
    TEST_ASSERT(ds_vector_get(&v, 2) == 30);
    TEST_ASSERT(ds_vector_get(&v, 97) == 98);
    ds_vector_free(&v);
}

TEST(test_pointer_iteration) {
    struct ds_vector v;
    ds_vector_init(&v);
    for (int32_t i = 0; i < 6; i++) {
        TEST_ASSERT(ds_vector_push(&v, i + 1) == DS_OK);
    }

    int32_t *first = v.data;
    int32_t *last = first + v.len;
    int32_t sum = 0;
    for (int32_t *p = first; p != last; p++) {
        sum += *p;
    }
    TEST_ASSERT(sum == 21);
    for (int32_t *p = first; p != last; p++) {
        *p *= 2;
    }
    ds_vector_free(&v);
}

TEST(test_insert_remove_resize) {
    struct ds_vector v;
    ds_vector_init(&v);
    for (int32_t i = 0; i < 4; i++) {
        TEST_ASSERT(ds_vector_push(&v, i + 1) == DS_OK);
    }
    int32_t expected1[] = { 1, 2, 3, 4 };
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(ds_vector_get(&v, i) == expected1[i]);
    }

    TEST_ASSERT(ds_vector_insert(&v, 0, 0) == DS_OK);
    TEST_ASSERT(ds_vector_insert(&v, 3, 99) == DS_OK);
    TEST_ASSERT(ds_vector_insert(&v, v.len, 100) == DS_OK);
    int32_t expected2[] = { 0, 1, 2, 99, 3, 4, 100 };
    TEST_ASSERT(v.len == 7);
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_vector_get(&v, i) == expected2[i]);
    }

    TEST_ASSERT(ds_vector_remove(&v, 0) == 0);
    TEST_ASSERT(ds_vector_remove(&v, 2) == 99);
    TEST_ASSERT(ds_vector_remove(&v, v.len - 1) == 100);
    int32_t expected3[] = { 1, 2, 3, 4 };
    TEST_ASSERT(v.len == 4);
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(ds_vector_get(&v, i) == expected3[i]);
    }
    ds_vector_free(&v);

    struct ds_vector r;
    ds_vector_init(&r);
    TEST_ASSERT(ds_vector_resize(&r, 4, 7) == DS_OK);
    TEST_ASSERT(r.len == 4);
    for (size_t i = 0; i < 4; i++) {
        TEST_ASSERT(ds_vector_get(&r, i) == 7);
    }
    TEST_ASSERT(ds_vector_resize(&r, 2, -7) == DS_OK);
    TEST_ASSERT(r.len == 2);
    TEST_ASSERT(ds_vector_get(&r, 0) == 7);
    TEST_ASSERT(ds_vector_get(&r, 1) == 7);
    TEST_ASSERT(ds_vector_resize(&r, 4, 0) == DS_OK);
    TEST_ASSERT(r.len == 4);
    TEST_ASSERT(ds_vector_get(&r, 2) == 0);
    TEST_ASSERT(ds_vector_get(&r, 3) == 0);
    TEST_ASSERT(ds_vector_resize(&r, 6, -5) == DS_OK);
    TEST_ASSERT(ds_vector_get(&r, 4) == -5);
    TEST_ASSERT(ds_vector_get(&r, 5) == -5);
    TEST_ASSERT(ds_vector_resize(&r, 0, 0) == DS_OK);
    TEST_ASSERT(r.len == 0);
    TEST_ASSERT(ds_vector_resize(&r, 0, 0) == DS_OK);
    ds_vector_free(&r);
}

TEST(test_capacity_and_overflow) {
    struct ds_vector v;
    ds_vector_init(&v);
    TEST_ASSERT(v.cap == 0);

    TEST_ASSERT(ds_vector_reserve(&v, 10) == DS_OK);
    TEST_ASSERT(v.cap == 16);
    size_t cap_before = v.cap;
    TEST_ASSERT(ds_vector_reserve(&v, 5) == DS_OK);
    TEST_ASSERT(v.cap == cap_before);
    for (int32_t i = 0; i < 10; i++) {
        TEST_ASSERT(ds_vector_push(&v, i * i) == DS_OK);
    }
    TEST_ASSERT(v.len == 10);
    TEST_ASSERT(ds_vector_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(v.cap == 10);
    for (int32_t i = 0; i < 10; i++) {
        TEST_ASSERT(ds_vector_get(&v, (size_t)i) == i * i);
    }
    TEST_ASSERT(ds_vector_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(v.cap == 10);

    TEST_ASSERT(ds_vector_resize(&v, 0, 0) == DS_OK);
    TEST_ASSERT(v.len == 0);
    TEST_ASSERT(v.cap == 10);
    TEST_ASSERT(v.data != nullptr);
    TEST_ASSERT(ds_vector_shrink_to_fit(&v) == DS_OK);
    TEST_ASSERT(v.cap == 0);
    TEST_ASSERT(v.data == nullptr);
    ds_vector_free(&v);

    struct ds_vector huge;
    ds_vector_init(&huge);
    size_t size_cap = SIZE_MAX / sizeof(int32_t);
    size_t ptrdiff_cap = (size_t)PTRDIFF_MAX / sizeof(int32_t);
    size_t max_cap = size_cap < ptrdiff_cap ? size_cap : ptrdiff_cap;
    TEST_ASSERT(ds_vector_reserve(&huge, SIZE_MAX) == DS_ERR_OVERFLOW);
    TEST_ASSERT(ds_vector_reserve(&huge, max_cap + 1) == DS_ERR_OVERFLOW);
    TEST_ASSERT(huge.len == 0);
    TEST_ASSERT(huge.cap == 0);
    TEST_ASSERT(huge.data == nullptr);
    ds_vector_free(&huge);

    struct ds_vector keep;
    ds_vector_init(&keep);
    TEST_ASSERT(ds_vector_push(&keep, 1) == DS_OK);
    TEST_ASSERT(ds_vector_push(&keep, 2) == DS_OK);
    size_t len_before = keep.len;
    size_t cap_saved = keep.cap;
    TEST_ASSERT(ds_vector_resize(&keep, SIZE_MAX, 0) == DS_ERR_OVERFLOW);
    TEST_ASSERT(keep.len == len_before);
    TEST_ASSERT(keep.cap == cap_saved);
    TEST_ASSERT(ds_vector_get(&keep, 0) == 1);
    TEST_ASSERT(ds_vector_get(&keep, 1) == 2);
    ds_vector_free(&keep);
}

int main(void) {
    struct test_state state = { 0 };
    printf("vector tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_push_remove_and_access);
    RUN_TEST(&state, test_pointer_iteration);
    RUN_TEST(&state, test_insert_remove_resize);
    RUN_TEST(&state, test_capacity_and_overflow);
    TEST_SUMMARY(&state);
}
