#ifndef DS_C_TEST_COMMON_H
#define DS_C_TEST_COMMON_H

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L
#error "ds-c tests require C23 or later"
#endif

#include <stddef.h>
#include <stdio.h>

/* Element type with max_align_t alignment for layout regression tests. */
typedef struct test_aligned_int {
    alignas(max_align_t) int value;
} test_aligned_int;

typedef struct test_state {
    int run;
    int failed;
} test_state;

/* Declares test fn taking caller-owned ds_test_ts; returns void. */
#define TEST(name) static void name(test_state *ds_test_ts)

/* Fails current test and returns when cond is false; cond evaluated once. */
#define CHECK(cond)                                                                        \
    do {                                                                                   \
        if (!(cond)) {                                                                     \
            fprintf(stderr, "\n    %s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); \
            ds_test_ts->failed++;                                                          \
            return;                                                                        \
        }                                                                                  \
    } while (0)

/* Runs fn on caller-owned state and prints progress; state evaluated once. */
#define RUN_TEST(state, fn)                                                            \
    do {                                                                               \
        test_state *ds_test_ts = (state);                                              \
        int ds_test_failed_before = ds_test_ts->failed;                                \
        ds_test_ts->run++;                                                             \
        printf("  %s ... ", #fn);                                                      \
        (fn)(ds_test_ts);                                                              \
        printf("%s\n", ds_test_ts->failed == ds_test_failed_before ? "ok" : "failed"); \
    } while (0)

/* Prints state summary; returns main exit code; state evaluated once. */
#define TEST_SUMMARY(state)                                                   \
    do {                                                                      \
        test_state *ds_test_ts = (state);                                     \
        printf("%d tests, %d failed\n", ds_test_ts->run, ds_test_ts->failed); \
        return ds_test_ts->failed == 0 ? 0 : 1;                               \
    } while (0)

#endif /* DS_C_TEST_COMMON_H */
