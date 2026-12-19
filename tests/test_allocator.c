#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/allocator.h"
#include "test_allocator.h"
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

TEST(test_tracker_accounting) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);

    unsigned char *p = alloc.alloc(alloc.ctx, 16);
    CHECK(p != nullptr);
    CHECK((uintptr_t)p % alignof(max_align_t) == 0);
    CHECK(st.allocs == 1);
    CHECK(st.live_bytes == 16);
    memset(p, 0x3c, 16);

    unsigned char *q = alloc.realloc(alloc.ctx, p, 16, 64);
    CHECK(q != nullptr);
    CHECK(st.reallocs == 1);
    CHECK(st.live_bytes == 64);
    for (size_t i = 0; i < 16; i++) {
        CHECK(q[i] == 0x3c);
    }

    alloc.free(alloc.ctx, q, 64);
    CHECK(st.frees == 1);
    CHECK(st.live_bytes == 0);
}

TEST(test_tracker_failure_injection) {
    track_state st = {0};
    ds_allocator alloc = make_tracker(&st, true);

    st.fail_alloc = true;
    CHECK(alloc.alloc(alloc.ctx, 16) == nullptr);
    CHECK(st.allocs == 0);
    CHECK(st.live_bytes == 0);

    st.fail_alloc = false;
    CHECK(alloc.alloc(alloc.ctx, SIZE_MAX) == nullptr);
    CHECK(st.allocs == 0);
    CHECK(st.live_bytes == 0);

    unsigned char *p = alloc.alloc(alloc.ctx, 16);
    CHECK(p != nullptr);
    memset(p, 0x7e, 16);

    st.fail_realloc = true;
    CHECK(alloc.realloc(alloc.ctx, p, 16, 64) == nullptr);
    CHECK(st.live_bytes == 16);
    for (size_t i = 0; i < 16; i++) {
        CHECK(p[i] == 0x7e);
    }

    st.fail_realloc = false;
    alloc.free(alloc.ctx, p, 16);
    CHECK(st.allocs == 1);
    CHECK(st.frees == 1);
    CHECK(st.live_bytes == 0);
}

int main(void) {
    test_state ts = {0};
    printf("allocator tests:\n");
    RUN_TEST(&ts, test_default_allocator);
    RUN_TEST(&ts, test_tracker_accounting);
    RUN_TEST(&ts, test_tracker_failure_injection);
    TEST_SUMMARY(&ts);
}
