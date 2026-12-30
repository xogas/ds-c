#include <stddef.h>
#include <stdio.h>

#include "ds-c/dsu.h"
#include "ds-c/status.h"

int main() {
    struct ds_dsu dsu;
    ds_dsu_init(&dsu);
    for (size_t i = 0; i < 6; i++) {
        size_t id = 0;
        if (ds_dsu_make_set(&dsu, &id) != DS_OK) {
            ds_dsu_free(&dsu);
            return 1;
        }
    }

    ds_dsu_unite(&dsu, 0, 1);
    ds_dsu_unite(&dsu, 2, 3);
    ds_dsu_unite(&dsu, 1, 3);
    printf("dsu (%zu elements, set 0 size %zu):", dsu.len, dsu.nodes[ds_dsu_find(&dsu, 0)].size);
    for (size_t i = 0; i < dsu.len; i++) {
        printf(" %zu->%zu", i, ds_dsu_find(&dsu, i));
    }
    printf("\n0 and 3 same: %s\n", ds_dsu_same(&dsu, 0, 3) ? "yes" : "no");
    printf("0 and 4 same: %s\n", ds_dsu_same(&dsu, 0, 4) ? "yes" : "no");
    ds_dsu_free(&dsu);
    return 0;
}
