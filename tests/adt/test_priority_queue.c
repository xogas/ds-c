#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "adt/priority_queue.h"
#include "status.h"
#include "test_common.h"

struct pair {
    int key;
    int value;
};

static int int_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    int a = *(const int *)lhs;
    int b = *(const int *)rhs;
    return (a > b) - (a < b);
}

static int int_compare_sign(const void *lhs, const void *rhs, void *ctx) {
    int sign = *(const int *)ctx;
    return sign * int_compare(lhs, rhs, nullptr);
}

static int pair_compare(const void *lhs, const void *rhs, void *ctx) {
    (void)ctx;
    const struct pair *a = lhs;
    const struct pair *b = rhs;
    return (a->key > b->key) - (a->key < b->key);
}

TEST(test_init_and_empty) {
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(int), int_compare, nullptr);
    CHECK(ds_priority_queue_len(&pq) == 0);

    int out = -1;
    CHECK(!ds_priority_queue_pop(&pq, &out));
    CHECK(out == -1);
    CHECK(!ds_priority_queue_peek(&pq, &out));
    CHECK(out == -1);
    CHECK(ds_priority_queue_len(&pq) == 0);

    ds_priority_queue_clear(&pq);
    CHECK(ds_priority_queue_len(&pq) == 0);
    ds_priority_queue_free(&pq);
    CHECK(ds_priority_queue_len(&pq) == 0);
    ds_priority_queue_free(&pq);
}

TEST(test_push_pop_order) {
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(int), int_compare, nullptr);

    int values[] = { 5, 1, 4, 2, 3, 7, 6 };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        CHECK(ds_priority_queue_push(&pq, &values[i]) == DS_OK);
        CHECK(ds_priority_queue_len(&pq) == i + 1);
    }

    int out = -1;
    CHECK(ds_priority_queue_peek(&pq, &out));
    CHECK(out == 1);
    CHECK(ds_priority_queue_len(&pq) == 7);
    for (int expected = 1; expected <= 7; expected++) {
        CHECK(ds_priority_queue_pop(&pq, &out));
        CHECK(out == expected);
        CHECK(ds_priority_queue_len(&pq) == (size_t)(7 - expected));
    }
    CHECK(!ds_priority_queue_pop(&pq, &out));
    CHECK(out == 7);
    CHECK(!ds_priority_queue_peek(&pq, &out));

    ds_priority_queue_clear(&pq);
    CHECK(ds_priority_queue_len(&pq) == 0);
    CHECK(ds_priority_queue_push(&pq, &values[0]) == DS_OK);
    CHECK(ds_priority_queue_peek(&pq, &out));
    CHECK(out == 5);
    ds_priority_queue_free(&pq);
}

TEST(test_comparator_ctx) {
    int sign = -1;
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(int), int_compare_sign, &sign);

    int values[] = { 5, 1, 4, 2, 3 };
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        CHECK(ds_priority_queue_push(&pq, &values[i]) == DS_OK);
    }
    int out = -1;
    CHECK(ds_priority_queue_peek(&pq, &out));
    CHECK(out == 5);
    for (int expected = 5; expected >= 1; expected--) {
        CHECK(ds_priority_queue_pop(&pq, &out));
        CHECK(out == expected);
    }
    CHECK(!ds_priority_queue_pop(&pq, &out));
    ds_priority_queue_free(&pq);
}

TEST(test_duplicates_and_growth) {
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(int), int_compare, nullptr);

    int duplicates[] = { 3, 1, 3, 2, 1 };
    for (size_t i = 0; i < sizeof(duplicates) / sizeof(duplicates[0]); i++) {
        CHECK(ds_priority_queue_push(&pq, &duplicates[i]) == DS_OK);
    }
    int out = -1;
    int expected_duplicates[] = { 1, 1, 2, 3, 3 };
    for (size_t i = 0; i < sizeof(expected_duplicates) / sizeof(expected_duplicates[0]); i++) {
        CHECK(ds_priority_queue_pop(&pq, &out));
        CHECK(out == expected_duplicates[i]);
    }
    CHECK(!ds_priority_queue_pop(&pq, &out));

    for (int i = 0; i < 1000; i++) {
        int value = (i * 37) % 1000;
        CHECK(ds_priority_queue_push(&pq, &value) == DS_OK);
    }
    CHECK(ds_priority_queue_len(&pq) == 1000);
    for (int expected = 0; expected < 1000; expected++) {
        CHECK(ds_priority_queue_pop(&pq, &out));
        CHECK(out == expected);
    }
    CHECK(ds_priority_queue_len(&pq) == 0);

    int value = -5;
    CHECK(ds_priority_queue_push(&pq, &value) == DS_OK);
    ds_priority_queue_clear(&pq);
    CHECK(ds_priority_queue_len(&pq) == 0);
    CHECK(ds_priority_queue_push(&pq, &value) == DS_OK);
    CHECK(ds_priority_queue_peek(&pq, &out));
    CHECK(out == -5);
    ds_priority_queue_free(&pq);
}

TEST(test_struct_elements) {
    ds_priority_queue pq;
    ds_priority_queue_init(&pq, sizeof(struct pair), pair_compare, nullptr);

    struct pair p1 = { .key = 3, .value = 30 };
    struct pair p2 = { .key = 1, .value = 10 };
    struct pair p3 = { .key = 2, .value = 20 };
    CHECK(ds_priority_queue_push(&pq, &p1) == DS_OK);
    CHECK(ds_priority_queue_push(&pq, &p2) == DS_OK);
    CHECK(ds_priority_queue_push(&pq, &p3) == DS_OK);

    struct pair out;
    CHECK(ds_priority_queue_peek(&pq, &out));
    CHECK(out.key == 1);
    CHECK(out.value == 10);
    CHECK(ds_priority_queue_pop(&pq, &out));
    CHECK(out.key == 1);
    CHECK(out.value == 10);
    CHECK(ds_priority_queue_pop(&pq, &out));
    CHECK(out.key == 2);
    CHECK(out.value == 20);
    CHECK(ds_priority_queue_pop(&pq, &out));
    CHECK(out.key == 3);
    CHECK(out.value == 30);
    CHECK(!ds_priority_queue_pop(&pq, &out));
    ds_priority_queue_free(&pq);
}

int main(void) {
    test_state ts = { 0 };
    printf("priority queue tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_push_pop_order);
    RUN_TEST(&ts, test_comparator_ctx);
    RUN_TEST(&ts, test_duplicates_and_growth);
    RUN_TEST(&ts, test_struct_elements);
    TEST_SUMMARY(&ts);
}
