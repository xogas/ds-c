#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "ds-c/heap.h"
#include "ds-c/status.h"
#include "test_allocator.h"
#include "test_common.h"

typedef struct heap_ctx {
    size_t compare_calls;
} heap_ctx;

struct item {
    int key;
    int tag;
};

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    heap_ctx *hc = ctx;
    int left = 0;
    int right = 0;
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    hc->compare_calls++;
    return (left > right) - (left < right);
}

static int item_compare(const void *lhs, const void *rhs, void *ctx) {
    heap_ctx *hc = ctx;
    struct item left = {0};
    struct item right = {0};
    memcpy(&left, lhs, sizeof(left));
    memcpy(&right, rhs, sizeof(right));
    hc->compare_calls++;
    return (left.key > right.key) - (left.key < right.key);
}

static bool peek_int(const ds_heap *heap, int expected) {
    int value = 0;
    return ds_heap_peek(heap, &value) == &value && value == expected;
}

TEST(test_init_and_empty) {
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, &ctx, nullptr);
    CHECK(ds_heap_len(&heap) == 0);
    CHECK(ds_heap_cap(&heap) == 0);
    CHECK(ds_heap_is_empty(&heap));
    CHECK(ds_heap_reserve(&heap, 0) == DS_OK);
    CHECK(ds_heap_build(&heap, nullptr, 0) == DS_OK);
    CHECK(ds_heap_len(&heap) == 0);

    ds_heap_clear(&heap);
    CHECK(ds_heap_len(&heap) == 0);
    ds_heap_free(&heap);
    CHECK(ds_heap_len(&heap) == 0);
    CHECK(ds_heap_cap(&heap) == 0);
    CHECK(ds_heap_is_empty(&heap));
    ds_heap_free(&heap);
}

TEST(test_push_pop_and_peek) {
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, &ctx, nullptr);
    const int values[] = {5, 1, 4, 2, 3, 2};
    for (size_t i = 0; i < 6; i++) {
        CHECK(ds_heap_push(&heap, &values[i]) == DS_OK);
    }
    CHECK(ds_heap_len(&heap) == 6);
    CHECK(peek_int(&heap, 1));
    CHECK(peek_int(&heap, 1));
    CHECK(ds_heap_len(&heap) == 6);

    const int expected[] = {1, 2, 2, 3, 4, 5};
    for (size_t i = 0; i < 6; i++) {
        int out = 0;
        CHECK(ds_heap_pop(&heap, &out) == &out);
        CHECK(out == expected[i]);
    }
    CHECK(ds_heap_is_empty(&heap));
    CHECK(ctx.compare_calls > 0);

    size_t cap = ds_heap_cap(&heap);
    ds_heap_clear(&heap);
    CHECK(ds_heap_len(&heap) == 0);
    CHECK(ds_heap_cap(&heap) == cap);
    int value = 7;
    CHECK(ds_heap_push(&heap, &value) == DS_OK);
    CHECK(peek_int(&heap, 7));
    int out = 0;
    CHECK(ds_heap_pop(&heap, &out) == &out);
    CHECK(out == 7);
    ds_heap_free(&heap);
}

TEST(test_build_and_reserve) {
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, &ctx, nullptr);
    int values[] = {9, 4, 7, 1, 8, 2};
    CHECK(ds_heap_build(&heap, values, 6) == DS_OK);
    CHECK(ds_heap_len(&heap) == 6);
    values[0] = 100;
    values[5] = -5;
    CHECK(peek_int(&heap, 1));
    const int expected[] = {1, 2, 4, 7, 8, 9};
    for (size_t i = 0; i < 6; i++) {
        int out = 0;
        CHECK(ds_heap_pop(&heap, &out) == &out);
        CHECK(out == expected[i]);
    }

    int old = 100;
    CHECK(ds_heap_push(&heap, &old) == DS_OK);
    int replacement[] = {3, 1, 2};
    CHECK(ds_heap_build(&heap, replacement, 3) == DS_OK);
    CHECK(ds_heap_len(&heap) == 3);
    CHECK(ds_heap_reserve(&heap, 16) == DS_OK);
    CHECK(ds_heap_cap(&heap) >= 16);
    CHECK(ds_heap_len(&heap) == 3);
    CHECK(peek_int(&heap, 1));
    const int replaced[] = {1, 2, 3};
    for (size_t i = 0; i < 3; i++) {
        int out = 0;
        CHECK(ds_heap_pop(&heap, &out) == &out);
        CHECK(out == replaced[i]);
    }
    CHECK(ds_heap_build(&heap, nullptr, 0) == DS_OK);
    CHECK(ds_heap_len(&heap) == 0);
    ds_heap_free(&heap);
}

TEST(test_struct_elements) {
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(struct item), item_compare, &ctx, nullptr);
    const struct item items[] = {
        {.key = 3, .tag = 30},
        {.key = 1, .tag = 10},
        {.key = 2, .tag = 20},
    };
    CHECK(ds_heap_build(&heap, items, 3) == DS_OK);
    CHECK(ds_heap_len(&heap) == 3);
    CHECK(ctx.compare_calls > 0);
    const struct item expected[] = {
        {.key = 1, .tag = 10},
        {.key = 2, .tag = 20},
        {.key = 3, .tag = 30},
    };
    for (size_t i = 0; i < 3; i++) {
        struct item out = {0};
        CHECK(ds_heap_pop(&heap, &out) == &out);
        CHECK(out.key == expected[i].key);
        CHECK(out.tag == expected[i].tag);
    }
    ds_heap_free(&heap);
}

TEST(test_overflow) {
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, &ctx, nullptr);
    CHECK(ds_heap_reserve(&heap, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_heap_len(&heap) == 0);
    CHECK(ds_heap_cap(&heap) == 0);
    int value = 1;
    CHECK(ds_heap_build(&heap, &value, SIZE_MAX) == DS_ERR_OVERFLOW);
    CHECK(ds_heap_len(&heap) == 0);
    CHECK(ds_heap_cap(&heap) == 0);
    ds_heap_free(&heap);
}

TEST(test_allocation_failure) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, false);
    heap_ctx ctx = {0};
    ds_heap heap;
    ds_heap_init(&heap, sizeof(int), int_compare, &ctx, &alloc);
    int values[9];
    for (int i = 0; i < 8; i++) {
        values[i] = i + 1;
        CHECK(ds_heap_push(&heap, &values[i]) == DS_OK);
    }
    values[8] = 9;
    CHECK(ds_heap_len(&heap) == 8);
    CHECK(ds_heap_cap(&heap) == 8);
    CHECK(peek_int(&heap, 1));
    size_t live_before = st.live_bytes;

    st.fail_alloc = true;
    CHECK(ds_heap_push(&heap, &values[8]) == DS_ERR_NOMEM);
    CHECK(ds_heap_len(&heap) == 8);
    CHECK(ds_heap_cap(&heap) == 8);
    CHECK(st.live_bytes == live_before);
    CHECK(peek_int(&heap, 1));
    CHECK(ds_heap_build(&heap, values, 9) == DS_ERR_NOMEM);
    CHECK(ds_heap_len(&heap) == 8);
    CHECK(ds_heap_cap(&heap) == 8);
    CHECK(st.live_bytes == live_before);
    CHECK(peek_int(&heap, 1));
    CHECK(ds_heap_reserve(&heap, 16) == DS_ERR_NOMEM);
    CHECK(ds_heap_cap(&heap) == 8);
    CHECK(st.live_bytes == live_before);
    st.fail_alloc = false;

    for (int i = 1; i <= 8; i++) {
        int out = 0;
        CHECK(ds_heap_pop(&heap, &out) == &out);
        CHECK(out == i);
    }
    CHECK(ds_heap_is_empty(&heap));
    ds_heap_free(&heap);
    CHECK(st.live_bytes == 0);
    CHECK(st.allocs == st.frees);
}

int main(void) {
    test_state ts = {0};
    printf("heap tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_and_peek);
    RUN_TEST(&ts, test_build_and_reserve);
    RUN_TEST(&ts, test_struct_elements);
    RUN_TEST(&ts, test_overflow);
    RUN_TEST(&ts, test_allocation_failure);
    TEST_SUMMARY(&ts);
}
