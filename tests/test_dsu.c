#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/dsu.h"
#include "ds-c/status.h"
#include "test.h"

static bool dsu_valid(const struct ds_dsu *dsu) {
    if (dsu->len > dsu->cap) {
        return false;
    }
    if (dsu->cap == 0) {
        return dsu->nodes == nullptr && dsu->len == 0;
    }
    if (dsu->nodes == nullptr) {
        return false;
    }
    size_t root_sizes = 0;
    for (size_t i = 0; i < dsu->len; i++) {
        size_t root = i;
        size_t steps = 0;
        while (dsu->nodes[root].parent != root) {
            root = dsu->nodes[root].parent;
            if (root >= dsu->len || steps++ > dsu->len) {
                return false;
            }
        }
        if (root == i) {
            if (dsu->nodes[root].size == 0 || dsu->nodes[root].size > dsu->len) {
                return false;
            }
            root_sizes += dsu->nodes[root].size;
        }
    }
    return root_sizes == dsu->len;
}

TEST(test_init_and_growth) {
    struct ds_dsu dsu;
    ds_dsu_init(&dsu);
    TEST_ASSERT(dsu.nodes == nullptr);
    TEST_ASSERT(dsu.len == 0);
    TEST_ASSERT(dsu.cap == 0);
    TEST_ASSERT(dsu_valid(&dsu));

    for (size_t i = 0; i < 100; i++) {
        size_t id = SIZE_MAX;
        TEST_ASSERT(ds_dsu_make_set(&dsu, &id) == DS_OK);
        TEST_ASSERT(id == i);
        TEST_ASSERT(dsu.len == i + 1);
        TEST_ASSERT(dsu_valid(&dsu));
    }
    TEST_ASSERT(dsu.cap >= 100);
    for (size_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_dsu_find(&dsu, i) == i);
    }
    ds_dsu_free(&dsu);
    TEST_ASSERT(dsu.nodes == nullptr);
    TEST_ASSERT(dsu.len == 0);
    TEST_ASSERT(dsu.cap == 0);
    ds_dsu_free(&dsu);
}

TEST(test_find_unite_same) {
    struct ds_dsu dsu;
    ds_dsu_init(&dsu);
    for (size_t i = 0; i < 5; i++) {
        size_t id = SIZE_MAX;
        TEST_ASSERT(ds_dsu_make_set(&dsu, &id) == DS_OK);
    }

    TEST_ASSERT(ds_dsu_same(&dsu, 0, 0));
    TEST_ASSERT(!ds_dsu_same(&dsu, 0, 1));
    TEST_ASSERT(ds_dsu_unite(&dsu, 0, 1));
    TEST_ASSERT(ds_dsu_unite(&dsu, 2, 3));
    TEST_ASSERT(!ds_dsu_unite(&dsu, 0, 1));
    TEST_ASSERT(ds_dsu_same(&dsu, 0, 1));
    TEST_ASSERT(ds_dsu_same(&dsu, 2, 3));
    TEST_ASSERT(!ds_dsu_same(&dsu, 1, 2));
    TEST_ASSERT(dsu_valid(&dsu));

    TEST_ASSERT(ds_dsu_unite(&dsu, 1, 2));
    TEST_ASSERT(ds_dsu_same(&dsu, 0, 3));
    TEST_ASSERT(ds_dsu_same(&dsu, 0, 2));
    TEST_ASSERT(!ds_dsu_same(&dsu, 0, 4));
    TEST_ASSERT(ds_dsu_find(&dsu, 3) == ds_dsu_find(&dsu, 0));
    TEST_ASSERT(dsu_valid(&dsu));

    TEST_ASSERT(ds_dsu_unite(&dsu, 4, 0));
    TEST_ASSERT(ds_dsu_same(&dsu, 4, 1));
    size_t root = ds_dsu_find(&dsu, 3);
    TEST_ASSERT(dsu.nodes[root].size == 5);
    TEST_ASSERT(dsu_valid(&dsu));
    ds_dsu_free(&dsu);
}

int main(void) {
    struct test_state state = { 0 };
    printf("dsu tests:\n");
    RUN_TEST(&state, test_init_and_growth);
    RUN_TEST(&state, test_find_unite_same);
    TEST_SUMMARY(&state);
}
