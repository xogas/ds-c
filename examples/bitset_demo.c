#include <stddef.h>
#include <stdio.h>

#include "ds-c/bitset.h"
#include "ds-c/status.h"

int main(void) {
    ds_bitset bits;
    ds_bitset_init(&bits, nullptr);
    if (ds_bitset_resize(&bits, 16) != DS_OK) {
        ds_bitset_free(&bits);
        return 1;
    }

    ds_bitset_set(&bits, 1);
    ds_bitset_set(&bits, 5);
    ds_bitset_set(&bits, 15);
    printf(
        "len=%zu cap=%zu count=%zu\n",
        ds_bitset_len(&bits),
        ds_bitset_cap(&bits),
        ds_bitset_count(&bits)
    );

    size_t start = 0;
    size_t next = 0;
    while (ds_bitset_find_next(&bits, start, &next)) {
        printf("set bit: %zu\n", next);
        start = next + 1;
    }

    ds_bitset_toggle(&bits, 5);
    printf("after toggle: count=%zu\n", ds_bitset_count(&bits));
    ds_bitset_clear_all(&bits);
    printf("after clear: count=%zu\n", ds_bitset_count(&bits));
    ds_bitset_free(&bits);
    return 0;
}
