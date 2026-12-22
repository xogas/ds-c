#include <stddef.h>
#include <stdio.h>

#include "ds-c/stack.h"
#include "ds-c/status.h"

DS_STACK_DEFINE(int_stack, int);

int main(void) {
    int_stack s;
    int_stack_init(&s);
    for (int i = 1; i <= 3; i++) {
        if (int_stack_push(&s, i) != DS_OK) {
            int_stack_free(&s);
            return 1;
        }
    }
    printf("len=%zu top=%d\n", int_stack_len(&s), int_stack_peek(&s));

    int first = int_stack_pop(&s);
    int second = int_stack_pop(&s);
    printf("pops=%d %d len=%zu\n", first, second, int_stack_len(&s));
    int_stack_free(&s);
    return 0;
}
