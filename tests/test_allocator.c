#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "test_common.h"

TEST(test_default_allocator) {
    const ds_allocator *alloc = ds_allocator_default();
    CHECK(alloc != nullptr);
    CHECK(alloc->alloc != nullptr);
    CHECK(alloc->realloc != nullptr);
    CHECK(alloc->free != nullptr);

    unsigned char *p = alloc->alloc(alloc->ctx, 32);
    CHECK(p != nullptr);
    CHECK((uintptr_t)p % alignof(max_align_t) == 0);
    memset(p, 0x5a, 32);

    unsigned char *q = alloc->realloc(alloc->ctx, p, 32, 64);
    CHECK(q != nullptr);
    for (size_t i = 0; i < 32; i++) {
        CHECK(q[i] == 0x5a);
    }
    alloc->free(alloc->ctx, q, 64);
}

int main(void) {
    test_state ts = {0};
    printf("allocator tests:\n");
    RUN_TEST(&ts, test_default_allocator);
    TEST_SUMMARY(&ts);
}
