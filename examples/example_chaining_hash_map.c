#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/chaining_hash_map.h"
#include "ds-c/status.h"

int main() {
    struct ds_chaining_hash_map map;
    ds_chaining_hash_map_init(&map);

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_chaining_hash_map_set(&map, 1, 10));
    TRY(ds_chaining_hash_map_set(&map, 2, 20));
    TRY(ds_chaining_hash_map_set(&map, 3, 30));
    TRY(ds_chaining_hash_map_set(&map, 1, 11));

#undef TRY

    int32_t out = 0;
    if (!ds_chaining_hash_map_get(&map, 1, &out)) {
        ds_chaining_hash_map_free(&map);
        return 1;
    }
    printf("chaining_hash_map (%zu entries, %zu buckets): key 1 -> %" PRId32 "\n", map.len, map.bucket_count, out);
    printf("keys:");
    for (int32_t key = 1; key <= 3; key++) {
        if (ds_chaining_hash_map_get(&map, key, &out)) {
            printf(" %" PRId32 "=%" PRId32, key, out);
        }
    }
    printf("\n");
    ds_chaining_hash_map_remove(&map, 2);
    printf("after removing 2, len = %zu\n", map.len);
    ds_chaining_hash_map_free(&map);
    return 0;

fail:
    ds_chaining_hash_map_free(&map);
    return 1;
}
