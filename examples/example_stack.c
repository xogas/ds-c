#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/stack.h"
#include "ds-c/status.h"

int main() {
    struct ds_stack stack;
    ds_stack_init(&stack);

    for (int32_t value = 1; value <= 4; value++) {
        if (ds_stack_push(&stack, value) != DS_OK) {
            ds_stack_free(&stack);
            return 1;
        }
    }

    printf("stack (%zu):", stack.len);
    for (size_t i = 0; i < stack.len; i++) {
        printf(" %" PRId32, stack.data[i]);
    }
    printf("\ntop: %" PRId32 "\n", stack.data[stack.len - 1]);

    printf("popped:");
    int32_t out = 0;
    while (ds_stack_pop(&stack, &out)) {
        printf(" %" PRId32, out);
    }
    printf("\n");
    ds_stack_free(&stack);
    return 0;
}
