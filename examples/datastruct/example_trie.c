#include <stddef.h>
#include <stdio.h>

#include "datastruct/status.h"
#include "datastruct/trie.h"

static void print_item(const char *label, bool present, int value) {
    if (present) {
        printf("%s=%d\n", label, value);
    } else {
        printf("%s=missing\n", label);
    }
}

int main(void) {
    ds_trie trie;
    ds_trie_init(&trie, sizeof(int));

    const char *keys[] = {"cat", "car", "dog"};
    int values[] = {10, 20, 30};
    for (size_t i = 0; i < 3; i++) {
        if (ds_trie_insert(&trie, keys[i], 3, &values[i], nullptr) != DS_OK) {
            ds_trie_free(&trie);
            return 1;
        }
    }

    printf("len=%zu prefix_ca=%d\n", ds_trie_len(&trie), (int)ds_trie_has_prefix(&trie, "ca", 2));
    int found = 0;
    bool present = ds_trie_find(&trie, "car", 3, &found);
    print_item("car", present, found);
    present = ds_trie_find(&trie, "cow", 3, &found);
    print_item("cow", present, found);

    printf("erase car=%d\n", (int)ds_trie_erase(&trie, "car", 3));
    printf("len=%zu prefix_ca=%d\n", ds_trie_len(&trie), (int)ds_trie_has_prefix(&trie, "ca", 2));

    ds_trie_free(&trie);
    return 0;
}
