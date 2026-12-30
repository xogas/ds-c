#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/open_addressing_hash_map.h"
#include "ds-c/status.h"

int main() {
    struct ds_open_addressing_hash_map map;
    ds_open_addressing_hash_map_init(&map);

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_open_addressing_hash_map_set(&map, 1, 10));
    TRY(ds_open_addressing_hash_map_set(&map, 2, 20));
    TRY(ds_open_addressing_hash_map_set(&map, 3, 30));
    TRY(ds_open_addressing_hash_map_set(&map, 1, 11));

#undef TRY

    int32_t out = 0;
    if (!ds_open_addressing_hash_map_get(&map, 1, &out)) {
        ds_open_addressing_hash_map_free(&map);
        return 1;
    }
    printf(
        "open_addressing_hash_map (%zu entries, cap %zu, tombstones %zu): key 1 -> %" PRId32 "\n",
        map.len,
        map.cap,
        map.tombstones,
        out
    );
    ds_open_addressing_hash_map_remove(&map, 2);
    printf("after removing 2: len = %zu, tombstones = %zu\n", map.len, map.tombstones);
    printf("keys:");
    for (int32_t key = 1; key <= 3; key++) {
        if (ds_open_addressing_hash_map_get(&map, key, &out)) {
            printf(" %" PRId32 "=%" PRId32, key, out);
        }
    }
    printf("\n");
    ds_open_addressing_hash_map_free(&map);
    return 0;

fail:
    ds_open_addressing_hash_map_free(&map);
    return 1;
}
