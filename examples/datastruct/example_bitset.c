#include <stddef.h>
#include <stdio.h>

#include "datastruct/bitset.h"
#include "datastruct/status.h"

int main(void) {
    ds_bitset bits;
    ds_bitset_init(&bits);
    if (ds_bitset_resize(&bits, 130) != DS_OK) {
        ds_bitset_free(&bits);
        return 1;
    }

    ds_bitset_set(&bits, 0);
    ds_bitset_set(&bits, 63);
    ds_bitset_set(&bits, 64);
    ds_bitset_set(&bits, 129);
    printf(
        "len=%zu words=%zu count=%zu bit64=%d\n",
        ds_bitset_len(&bits),
        bits.word_count,
        ds_bitset_count(&bits),
        (int)ds_bitset_test(&bits, 64)
    );

    ds_bitset_clear(&bits, 64);
    ds_bitset_flip(&bits, 1);
    printf(
        "count=%zu bit1=%d bit64=%d\n",
        ds_bitset_count(&bits),
        (int)ds_bitset_test(&bits, 1),
        (int)ds_bitset_test(&bits, 64)
    );

    if (ds_bitset_resize(&bits, 64) != DS_OK) {
        ds_bitset_free(&bits);
        return 1;
    }
    printf(
        "len=%zu words=%zu count=%zu\n",
        ds_bitset_len(&bits),
        bits.word_count,
        ds_bitset_count(&bits)
    );

    ds_bitset_free(&bits);
    return 0;
}
