#include <stddef.h>
#include <stdio.h>

#include "adt/stack.h"
#include "status.h"

DS_STACK_DEFINE(int_stack, int);

int main(void) {
    int_stack s;
    int_stack_init(&s);

    for (int value = 1; value <= 5; value++) {
        if (int_stack_push(&s, value) != DS_OK) {
            int_stack_free(&s);
            return 1;
        }
    }

    int top = 0;
    if (!int_stack_peek(&s, &top)) {
        int_stack_free(&s);
        return 1;
    }
    printf("stack (%zu), top %d\n", int_stack_len(&s), top);

    printf("popped:");
    int value = 0;
    while (int_stack_pop(&s, &value)) {
        printf(" %d", value);
    }
    printf("\n");
    int_stack_free(&s);
    return 0;
}
