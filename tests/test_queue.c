#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/queue.h"
#include "ds-c/status.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_queue queue;
    ds_queue_init(&queue);
    TEST_ASSERT(queue.len == 0);
    TEST_ASSERT(queue.head == nullptr);
    TEST_ASSERT(queue.tail == nullptr);

    int32_t out = -1;
    TEST_ASSERT(!ds_queue_pop(&queue, &out));
    TEST_ASSERT(!ds_queue_peek(&queue, &out));
    TEST_ASSERT(out == -1);

    ds_queue_clear(&queue);
    TEST_ASSERT(queue.len == 0);
    ds_queue_free(&queue);
    ds_queue_free(&queue);
}

TEST(test_fifo) {
    struct ds_queue queue;
    ds_queue_init(&queue);

    TEST_ASSERT(ds_queue_push(&queue, 1) == DS_OK);
    TEST_ASSERT(ds_queue_push(&queue, 2) == DS_OK);
    TEST_ASSERT(ds_queue_push(&queue, 3) == DS_OK);
    TEST_ASSERT(queue.len == 3);
    TEST_ASSERT(queue.head->value == 1);
    TEST_ASSERT(queue.tail->value == 3);
    TEST_ASSERT(queue.tail->next == nullptr);

    int32_t out = 0;
    TEST_ASSERT(ds_queue_peek(&queue, &out));
    TEST_ASSERT(out == 1);
    const struct ds_queue *const_queue = &queue;
    TEST_ASSERT(ds_queue_peek(const_queue, &out));
    TEST_ASSERT(out == 1);

    TEST_ASSERT(ds_queue_pop(&queue, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_queue_pop(&queue, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_queue_pop(&queue, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(queue.len == 0);
    TEST_ASSERT(queue.head == nullptr);
    TEST_ASSERT(queue.tail == nullptr);
    TEST_ASSERT(!ds_queue_pop(&queue, &out));
    ds_queue_free(&queue);
}

TEST(test_clear_and_reuse) {
    struct ds_queue queue;
    ds_queue_init(&queue);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_queue_push(&queue, i) == DS_OK);
    }
    TEST_ASSERT(queue.len == 100);
    int32_t out = 0;
    TEST_ASSERT(ds_queue_peek(&queue, &out));
    TEST_ASSERT(out == 0);

    ds_queue_clear(&queue);
    TEST_ASSERT(queue.len == 0);
    TEST_ASSERT(queue.head == nullptr);
    TEST_ASSERT(queue.tail == nullptr);
    TEST_ASSERT(!ds_queue_peek(&queue, &out));

    TEST_ASSERT(ds_queue_push(&queue, 7) == DS_OK);
    TEST_ASSERT(ds_queue_push(&queue, 8) == DS_OK);
    TEST_ASSERT(ds_queue_pop(&queue, &out));
    TEST_ASSERT(out == 7);
    TEST_ASSERT(ds_queue_pop(&queue, &out));
    TEST_ASSERT(out == 8);
    ds_queue_free(&queue);
}

int main(void) {
    struct test_state state = { 0 };
    printf("queue tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_fifo);
    RUN_TEST(&state, test_clear_and_reuse);
    TEST_SUMMARY(&state);
}
