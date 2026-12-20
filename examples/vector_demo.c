#include <stddef.h>
#include <stdio.h>

#include "ds-c/status.h"
#include "ds-c/vector.h"

int main(void) {
    ds_vector v;
    DS_VECTOR_INIT_WITH(&v, int, nullptr);

    for (int i = 1; i <= 5; i++) {
        if (DS_VECTOR_PUSH(&v, i * 10) != DS_OK) {
            DS_VECTOR_FREE(&v);
            return 1;
        }
    }
    if (DS_VECTOR_INSERT(&v, 2, 25) != DS_OK) {
        DS_VECTOR_FREE(&v);
        return 1;
    }
    (void)DS_VECTOR_REMOVE(&v, int, 0);

    printf("len=%zu cap=%zu:", DS_VECTOR_LEN(&v), DS_VECTOR_CAP(&v));
    for (size_t i = 0; i < DS_VECTOR_LEN(&v); i++) {
        printf(" %d", DS_VECTOR_GET(&v, int, i));
    }
    printf("\n");

    DS_VECTOR_FREE(&v);
    return 0;
}
