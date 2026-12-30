#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/list.h"
#include "ds-c/status.h"

int main() {
    struct ds_list list;
    ds_list_init(&list);

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_list_push_back(&list, 2));
    TRY(ds_list_push_back(&list, 3));
    TRY(ds_list_push_front(&list, 1));
    TRY(ds_list_push_front(&list, 0));
    TRY(ds_list_push_back(&list, 4));

#undef TRY

    printf(
        "list (%zu), front %" PRId32 ", back %" PRId32 "\n",
        list.len,
        list.sentinel.next->value,
        list.sentinel.prev->value
    );
    printf("items:");
    for (const struct ds_list_node *node = list.sentinel.next; node != &list.sentinel; node = node->next) {
        printf(" %" PRId32, node->value);
    }
    printf("\n");

    printf("popped:");
    int32_t value = 0;
    while (ds_list_pop_front(&list, &value)) {
        printf(" %" PRId32, value);
    }
    printf("\n");
    ds_list_free(&list);
    return 0;

fail:
    ds_list_free(&list);
    return 1;
}
