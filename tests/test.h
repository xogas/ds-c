#ifndef DS_C_TEST_H
#define DS_C_TEST_H

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
#error "ds-c tests require C23 or later"
#endif

#include <stddef.h>
#include <stdio.h>

/* Element type with max_align_t alignment for layout regression tests. */
struct test_aligned_int {
    alignas(max_align_t) int value;
};

struct test_state {
    int run;
    int failed;
};

/* Declares a test function that receives caller-owned test state; returns void. */
#define TEST(name) static void name(struct test_state *test_context)

/* Fails current test and returns when cond is false; cond evaluated once. */
#define TEST_ASSERT(cond)                                                                        \
    do {                                                                                         \
        if (!(cond)) {                                                                           \
            fprintf(stderr, "\n    %s:%d: TEST_ASSERT(%s) failed\n", __FILE__, __LINE__, #cond); \
            test_context->failed++;                                                              \
            return;                                                                              \
        }                                                                                        \
    } while (0)

/* Runs a test function on caller-owned state and prints progress; state evaluated once. */
#define RUN_TEST(state, fn)                                                      \
    do {                                                                         \
        struct test_state *test_context = (state);                               \
        int failed_before = test_context->failed;                                \
        test_context->run++;                                                     \
        printf("  %s ... ", #fn);                                                \
        (fn)(test_context);                                                      \
        printf("%s\n", test_context->failed == failed_before ? "ok" : "failed"); \
    } while (0)

/* Prints state summary; returns main exit code; state evaluated once. */
#define TEST_SUMMARY(state)                                                       \
    do {                                                                          \
        struct test_state *test_context = (state);                                \
        printf("%d tests, %d failed\n", test_context->run, test_context->failed); \
        return test_context->failed == 0 ? 0 : 1;                                 \
    } while (0)

#endif /* DS_C_TEST_H */
