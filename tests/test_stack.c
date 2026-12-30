#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/stack.h"
#include "ds-c/status.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_stack stack;
    ds_stack_init(&stack);
    TEST_ASSERT(stack.len == 0);
    TEST_ASSERT(stack.cap == 0);
    TEST_ASSERT(stack.data == nullptr);

    int32_t out = -1;
    TEST_ASSERT(!ds_stack_pop(&stack, &out));
    TEST_ASSERT(!ds_stack_peek(&stack, &out));
    TEST_ASSERT(out == -1);

    ds_stack_clear(&stack);
    TEST_ASSERT(stack.len == 0);
    ds_stack_free(&stack);
    TEST_ASSERT(stack.data == nullptr);
    TEST_ASSERT(stack.len == 0);
    TEST_ASSERT(stack.cap == 0);
    ds_stack_free(&stack);
}

TEST(test_push_pop_lifo) {
    struct ds_stack stack;
    ds_stack_init(&stack);

    TEST_ASSERT(ds_stack_push(&stack, 1) == DS_OK);
    TEST_ASSERT(stack.cap == 8);
    TEST_ASSERT(ds_stack_push(&stack, 2) == DS_OK);
    TEST_ASSERT(ds_stack_push(&stack, 3) == DS_OK);
    TEST_ASSERT(stack.len == 3);

    int32_t out = 0;
    TEST_ASSERT(ds_stack_peek(&stack, &out));
    TEST_ASSERT(out == 3);
    const struct ds_stack *const_stack = &stack;
    TEST_ASSERT(ds_stack_peek(const_stack, &out));
    TEST_ASSERT(out == 3);

    TEST_ASSERT(ds_stack_pop(&stack, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_stack_pop(&stack, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_stack_pop(&stack, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(stack.len == 0);
    TEST_ASSERT(!ds_stack_pop(&stack, &out));
    TEST_ASSERT(!ds_stack_peek(&stack, &out));
    ds_stack_free(&stack);
}

TEST(test_growth_and_clear) {
    struct ds_stack stack;
    ds_stack_init(&stack);

    for (int32_t i = 0; i < 8; i++) {
        TEST_ASSERT(ds_stack_push(&stack, i) == DS_OK);
    }
    TEST_ASSERT(stack.cap == 8);
    TEST_ASSERT(ds_stack_push(&stack, 8) == DS_OK);
    TEST_ASSERT(stack.cap == 16);

    for (int32_t i = 9; i < 100; i++) {
        TEST_ASSERT(ds_stack_push(&stack, i) == DS_OK);
    }
    TEST_ASSERT(stack.len == 100);
    TEST_ASSERT(stack.cap >= 100);
    int32_t out = 0;
    TEST_ASSERT(ds_stack_peek(&stack, &out));
    TEST_ASSERT(out == 99);

    for (int32_t i = 99; i >= 0; i--) {
        TEST_ASSERT(ds_stack_pop(&stack, &out));
        TEST_ASSERT(out == i);
    }
    TEST_ASSERT(stack.len == 0);
    size_t cap_before = stack.cap;

    for (int32_t i = 1; i <= 3; i++) {
        TEST_ASSERT(ds_stack_push(&stack, i) == DS_OK);
    }
    ds_stack_clear(&stack);
    TEST_ASSERT(stack.len == 0);
    TEST_ASSERT(stack.cap == cap_before);
    TEST_ASSERT(stack.data != nullptr);
    TEST_ASSERT(!ds_stack_peek(&stack, &out));

    TEST_ASSERT(ds_stack_push(&stack, 7) == DS_OK);
    TEST_ASSERT(ds_stack_pop(&stack, &out));
    TEST_ASSERT(out == 7);
    ds_stack_free(&stack);
}

int main(void) {
    struct test_state state = { 0 };
    printf("stack tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_push_pop_lifo);
    RUN_TEST(&state, test_growth_and_clear);
    TEST_SUMMARY(&state);
}
