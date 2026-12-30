#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/vector.h"

int main() {
    struct ds_vector v;
    ds_vector_init(&v);

    for (int32_t value = 10; value <= 50; value += 10) {
        if (ds_vector_push(&v, value) != DS_OK) {
            ds_vector_free(&v);
            return 1;
        }
    }
    if (ds_vector_insert(&v, 2, 99) != DS_OK) {
        ds_vector_free(&v);
        return 1;
    }

    printf("vector (%zu):", v.len);
    for (size_t i = 0; i < v.len; i++) {
        printf(" %" PRId32, ds_vector_get(&v, i));
    }
    printf("\n");

    int32_t removed = ds_vector_remove(&v, 1);
    printf("removed %" PRId32 ", remaining:", removed);
    for (size_t i = 0; i < v.len; i++) {
        printf(" %" PRId32, v.data[i]);
    }
    printf("\n");

    ds_vector_free(&v);
    return 0;
}
