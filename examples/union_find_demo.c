#include <stddef.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/union_find.h"

int main(void) {
    ds_union_find uf;
    ds_union_find_init(&uf, nullptr);
    size_t ids[6];
    for (size_t i = 0; i < 6; i++) {
        if (ds_union_find_add(&uf, &ids[i]) != DS_OK) {
            ds_union_find_free(&uf);
            return 1;
        }
    }

    if (!ds_union_find_unite(&uf, ids[0], ids[1]) ||
        !ds_union_find_unite(&uf, ids[2], ids[3]) ||
        !ds_union_find_unite(&uf, ids[0], ids[2])) {
        ds_union_find_free(&uf);
        return 1;
    }
    printf(
        "len=%zu cap=%zu root(0)=%zu root(4)=%zu root(5)=%zu\n",
        ds_union_find_len(&uf),
        ds_union_find_cap(&uf),
        ds_union_find_find(&uf, ids[0]),
        ds_union_find_find(&uf, ids[4]),
        ds_union_find_find(&uf, ids[5])
    );
    ds_union_find_free(&uf);
    return 0;
}
