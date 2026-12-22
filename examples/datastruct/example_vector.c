#include <stddef.h>
#include <stdio.h>

#include "datastruct/status.h"
#include "datastruct/vector.h"

DS_VECTOR_DEFINE(int_vec, int);

int main(void) {
    int_vec v;
    int_vec_init(&v);

    for (int value = 10; value <= 50; value += 10) {
        if (int_vec_push(&v, value) != DS_OK) {
            int_vec_free(&v);
            return 1;
        }
    }
    if (int_vec_insert(&v, 2, 99) != DS_OK) {
        int_vec_free(&v);
        return 1;
    }

    printf("vector (%zu):", int_vec_len(&v));
    for (size_t i = 0; i < int_vec_len(&v); i++) {
        printf(" %d", int_vec_get(&v, i));
    }
    printf("\n");

    int removed = int_vec_remove(&v, 1);
    printf("removed %d, remaining:", removed);
    const int *data = int_vec_cdata(&v);
    size_t len = int_vec_len(&v);
    for (size_t i = 0; i < len; i++) {
        printf(" %d", data[i]);
    }
    printf("\n");

    int_vec_free(&v);
    return 0;
}
