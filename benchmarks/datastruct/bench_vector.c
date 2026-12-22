#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "datastruct/status.h"
#include "datastruct/vector.h"

DS_VECTOR_DEFINE(int_vec, int);

static volatile uint64_t bench_sink;

static void fail(const char *what) {
    fprintf(stderr, "benchmark failed: %s\n", what);
    exit(EXIT_FAILURE);
}

static double now_sec(void) {
    struct timespec ts = {0};
    if (timespec_get(&ts, TIME_UTC) != TIME_UTC) {
        fail("timespec_get");
    }
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
}

static void report(const char *name, size_t ops, double seconds) {
    printf(
        "%-20s %9zu ops %10.2f ms %10.1f ns/op\n",
        name,
        ops,
        seconds * 1000.0,
        seconds * 1000000000.0 / (double)ops
    );
}

static void bench_push_growth(void) {
    const size_t ops = 1000000;
    int_vec v;
    int_vec_init(&v);

    double start = now_sec();
    for (size_t i = 0; i < ops; i++) {
        if (int_vec_push(&v, (int)i) != DS_OK) {
            fail("push");
        }
    }
    double elapsed = now_sec() - start;

    bench_sink = (uint64_t)int_vec_len(&v) + (uint64_t)int_vec_cap(&v);
    int_vec_free(&v);
    report("push_growth", ops, elapsed);
}

static void bench_push_reserved(void) {
    const size_t ops = 1000000;
    int_vec v;
    int_vec_init(&v);
    if (int_vec_reserve(&v, ops) != DS_OK) {
        fail("reserve");
    }

    double start = now_sec();
    for (size_t i = 0; i < ops; i++) {
        if (int_vec_push(&v, (int)i) != DS_OK) {
            fail("push");
        }
    }
    double elapsed = now_sec() - start;

    bench_sink = (uint64_t)int_vec_len(&v);
    int_vec_free(&v);
    report("push_reserved", ops, elapsed);
}

static void bench_get_random(void) {
    const size_t ops = 1000000;
    int_vec v;
    int_vec_init(&v);
    if (int_vec_resize_fill(&v, ops, 1) != DS_OK) {
        fail("resize_fill");
    }

    uint32_t state = 1;
    uint64_t sum = 0;
    double start = now_sec();
    for (size_t i = 0; i < ops; i++) {
        state = state * 1664525u + 1013904223u;
        size_t index = (size_t)state % ops;
        sum += (uint64_t)(unsigned int)int_vec_get(&v, index);
    }
    double elapsed = now_sec() - start;

    bench_sink = sum;
    int_vec_free(&v);
    report("get_random", ops, elapsed);
}

static void bench_insert_front(void) {
    const size_t ops = 20000;
    int_vec v;
    int_vec_init(&v);
    if (int_vec_reserve(&v, ops) != DS_OK) {
        fail("reserve");
    }

    double start = now_sec();
    for (size_t i = 0; i < ops; i++) {
        if (int_vec_insert(&v, 0, (int)i) != DS_OK) {
            fail("insert");
        }
    }
    double elapsed = now_sec() - start;

    bench_sink = (uint64_t)int_vec_len(&v);
    int_vec_free(&v);
    report("insert_front", ops, elapsed);
}

static void bench_remove_front(void) {
    const size_t ops = 20000;
    int_vec v;
    int_vec_init(&v);
    if (int_vec_resize_fill(&v, ops, 1) != DS_OK) {
        fail("resize_fill");
    }

    uint64_t sum = 0;
    double start = now_sec();
    for (size_t i = 0; i < ops; i++) {
        sum += (uint64_t)(unsigned int)int_vec_remove(&v, 0);
    }
    double elapsed = now_sec() - start;

    bench_sink = sum;
    int_vec_free(&v);
    report("remove_front", ops, elapsed);
}

int main(void) {
    printf("vector benchmarks:\n");
    bench_push_growth();
    bench_push_reserved();
    bench_get_random();
    bench_insert_front();
    bench_remove_front();
    return 0;
}
