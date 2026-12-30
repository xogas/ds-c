#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/bitset.h"
#include "ds-c/status.h"

int main() {
    struct ds_bitset bitset;
    if (ds_bitset_init(&bitset, 70) != DS_OK) {
        return 1;
    }

    ds_bitset_set(&bitset, 0);
    ds_bitset_set(&bitset, 1);
    ds_bitset_set(&bitset, 31);
    ds_bitset_set(&bitset, 32);
    ds_bitset_set(&bitset, 69);
    ds_bitset_flip(&bitset, 1);

    printf("bitset (%zu bits, %zu set):", bitset.bit_count, ds_bitset_count(&bitset));
    for (size_t i = 0; i < bitset.bit_count; i++) {
        if (ds_bitset_test(&bitset, i)) {
            printf(" %zu", i);
        }
    }
    printf("\n");

    ds_bitset_set_all(&bitset);
    printf("after set_all: %zu set\n", ds_bitset_count(&bitset));
    ds_bitset_clear_all(&bitset);
    printf("after clear_all: %zu set\n", ds_bitset_count(&bitset));
    ds_bitset_free(&bitset);
    return 0;
}
