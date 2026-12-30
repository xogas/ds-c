#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/status.h"
#include "ds-c/trie.h"

int main() {
    struct ds_trie trie;
    ds_trie_init(&trie);

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_trie_set(&trie, "app", strlen("app"), 1));
    TRY(ds_trie_set(&trie, "apple", strlen("apple"), 2));
    TRY(ds_trie_set(&trie, "banana", strlen("banana"), 3));

#undef TRY

    printf("trie (%zu keys):", trie.len);
    const char *keys[] = { "app", "apple", "banana" };
    int32_t out = 0;
    for (size_t i = 0; i < 3; i++) {
        if (ds_trie_get(&trie, keys[i], strlen(keys[i]), &out)) {
            printf(" %s=%" PRId32, keys[i], out);
        }
    }
    printf("\nprefix ap: %s\n", ds_trie_has_prefix(&trie, "ap", 2) ? "yes" : "no");
    ds_trie_remove(&trie, "app", strlen("app"));
    printf("after removing app, prefix ap: %s\n", ds_trie_has_prefix(&trie, "ap", 2) ? "yes" : "no");
    ds_trie_free(&trie);
    return 0;

fail:
    ds_trie_free(&trie);
    return 1;
}
