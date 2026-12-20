#include <stddef.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/vector.h"

DS_VECTOR_DEFINE(int_vec, int);

int main(void) {
    int_vec v;
    int_vec_init(&v);

    for (int i = 1; i <= 5; i++) {
        if (int_vec_push(&v, i * 10) != DS_OK) {
            int_vec_free(&v);
            return 1;
        }
    }
    if (int_vec_insert(&v, 2, 25) != DS_OK) {
        int_vec_free(&v);
        return 1;
    }
    (void)int_vec_remove(&v, 0);

    printf("len=%zu cap=%zu:", int_vec_len(&v), int_vec_cap(&v));
    for (size_t i = 0; i < int_vec_len(&v); i++) {
        printf(" %d", int_vec_get(&v, i));
    }
    printf("\n");

    int_vec_free(&v);
    return 0;
}
