#include <stddef.h>
#include <stdio.h>

#include "ds/dsu.h"
#include "status.h"

int main(void) {
    ds_dsu dsu;
    ds_dsu_init(&dsu);

    size_t ids[6];
    for (size_t i = 0; i < 6; i++) {
        if (ds_dsu_make_set(&dsu, &ids[i]) != DS_OK) {
            ds_dsu_free(&dsu);
            return 1;
        }
    }

    ds_dsu_unite(&dsu, ids[0], ids[1]);
    ds_dsu_unite(&dsu, ids[2], ids[3]);
    ds_dsu_unite(&dsu, ids[4], ids[5]);
    ds_dsu_unite(&dsu, ids[1], ids[3]);

    printf("elements=%zu\n", ds_dsu_len(&dsu));
    for (size_t i = 0; i < 6; i++) {
        printf(
            "find(%zu)=%zu same_as_0=%d\n",
            ids[i],
            ds_dsu_find(&dsu, ids[i]),
            ds_dsu_same(&dsu, ids[0], ids[i])
        );
    }
    ds_dsu_free(&dsu);
    return 0;
}
