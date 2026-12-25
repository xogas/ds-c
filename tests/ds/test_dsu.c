#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds/dsu.h"
#include "status.h"
#include "test_common.h"

TEST(test_init_and_make_set) {
    ds_dsu dsu;
    ds_dsu_init(&dsu);
    CHECK(ds_dsu_len(&dsu) == 0);

    for (size_t i = 0; i < 4; i++) {
        size_t id = SIZE_MAX;
        CHECK(ds_dsu_make_set(&dsu, &id) == DS_OK);
        CHECK(id == i);
        CHECK(ds_dsu_len(&dsu) == i + 1);
        CHECK(ds_dsu_find(&dsu, id) == id);
    }

    ds_dsu_free(&dsu);
    CHECK(ds_dsu_len(&dsu) == 0);
    ds_dsu_free(&dsu);
}

TEST(test_unite_and_same) {
    ds_dsu dsu;
    ds_dsu_init(&dsu);
    size_t ids[6];
    for (size_t i = 0; i < 6; i++) {
        CHECK(ds_dsu_make_set(&dsu, &ids[i]) == DS_OK);
    }

    CHECK(ds_dsu_unite(&dsu, ids[0], ids[1]));
    CHECK(ds_dsu_same(&dsu, ids[0], ids[1]));
    CHECK(!ds_dsu_same(&dsu, ids[0], ids[2]));
    CHECK(!ds_dsu_unite(&dsu, ids[1], ids[0]));
    CHECK(ds_dsu_same(&dsu, ids[0], ids[1]));

    CHECK(ds_dsu_unite(&dsu, ids[2], ids[3]));
    CHECK(ds_dsu_unite(&dsu, ids[4], ids[5]));
    CHECK(!ds_dsu_same(&dsu, ids[0], ids[2]));
    CHECK(!ds_dsu_same(&dsu, ids[2], ids[4]));

    CHECK(ds_dsu_unite(&dsu, ids[1], ids[3]));
    CHECK(ds_dsu_same(&dsu, ids[0], ids[2]));
    CHECK(ds_dsu_same(&dsu, ids[0], ids[3]));
    CHECK(!ds_dsu_same(&dsu, ids[0], ids[4]));
    CHECK(ds_dsu_same(&dsu, ids[4], ids[5]));

    CHECK(ds_dsu_unite(&dsu, ids[5], ids[2]));
    for (size_t i = 0; i < 6; i++) {
        CHECK(ds_dsu_same(&dsu, ids[0], ids[i]));
        CHECK(ds_dsu_same(&dsu, ids[5], ids[i]));
    }
    CHECK(ds_dsu_len(&dsu) == 6);
    ds_dsu_free(&dsu);
}

TEST(test_growth_and_new_sets) {
    ds_dsu dsu;
    ds_dsu_init(&dsu);
    size_t ids[1000];
    for (size_t i = 0; i < 1000; i++) {
        CHECK(ds_dsu_make_set(&dsu, &ids[i]) == DS_OK);
        CHECK(ids[i] == i);
    }
    CHECK(ds_dsu_len(&dsu) == 1000);

    for (size_t i = 0; i + 1 < 1000; i++) {
        CHECK(ds_dsu_unite(&dsu, ids[i], ids[i + 1]));
    }
    CHECK(ds_dsu_same(&dsu, ids[0], ids[999]));
    CHECK(ds_dsu_same(&dsu, ids[0], ids[500]));

    size_t extra = SIZE_MAX;
    CHECK(ds_dsu_make_set(&dsu, &extra) == DS_OK);
    CHECK(extra == 1000);
    CHECK(ds_dsu_len(&dsu) == 1001);
    CHECK(!ds_dsu_same(&dsu, ids[0], extra));
    CHECK(ds_dsu_unite(&dsu, ids[0], extra));
    CHECK(ds_dsu_same(&dsu, ids[0], extra));
    ds_dsu_free(&dsu);
}

int main(void) {
    test_state ts = { 0 };
    printf("dsu tests:\n");
    RUN_TEST(&ts, test_init_and_make_set);
    RUN_TEST(&ts, test_unite_and_same);
    RUN_TEST(&ts, test_growth_and_new_sets);
    TEST_SUMMARY(&ts);
}
