#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ds-c/status.h"
#include "ds-c/trie.h"
#include "test.h"

TEST(test_init_and_empty) {
    struct ds_trie trie;
    ds_trie_init(&trie);
    TEST_ASSERT(trie.root == nullptr);
    TEST_ASSERT(trie.len == 0);

    int32_t out = -1;
    TEST_ASSERT(!ds_trie_get(&trie, "a", 1, &out));
    TEST_ASSERT(!ds_trie_get(&trie, "", 0, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!ds_trie_remove(&trie, "a", 1));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "a", 1));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "", 0));

    ds_trie_clear(&trie);
    TEST_ASSERT(trie.len == 0);
    ds_trie_free(&trie);
    TEST_ASSERT(trie.root == nullptr);
    TEST_ASSERT(trie.len == 0);
    ds_trie_free(&trie);
}

TEST(test_set_get_replace_remove) {
    struct ds_trie trie;
    ds_trie_init(&trie);

    TEST_ASSERT(ds_trie_set(&trie, "apple", 5, 1) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "app", 3, 2) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "ape", 3, 3) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "banana", 6, 4) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "", 0, 5) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "a", 1, 6) == DS_OK);
    TEST_ASSERT(trie.len == 6);

    int32_t out = 0;
    TEST_ASSERT(ds_trie_get(&trie, "apple", 5, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_trie_get(&trie, "app", 3, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_trie_get(&trie, "ape", 3, &out));
    TEST_ASSERT(out == 3);
    TEST_ASSERT(ds_trie_get(&trie, "banana", 6, &out));
    TEST_ASSERT(out == 4);
    TEST_ASSERT(ds_trie_get(&trie, "", 0, &out));
    TEST_ASSERT(out == 5);
    TEST_ASSERT(ds_trie_get(&trie, "a", 1, &out));
    TEST_ASSERT(out == 6);
    TEST_ASSERT(!ds_trie_get(&trie, "ap", 2, &out));

    TEST_ASSERT(ds_trie_set(&trie, "app", 3, 20) == DS_OK);
    TEST_ASSERT(trie.len == 6);
    TEST_ASSERT(ds_trie_get(&trie, "app", 3, &out));
    TEST_ASSERT(out == 20);

    TEST_ASSERT(ds_trie_remove(&trie, "app", 3));
    TEST_ASSERT(trie.len == 5);
    TEST_ASSERT(!ds_trie_get(&trie, "app", 3, &out));
    TEST_ASSERT(ds_trie_get(&trie, "apple", 5, &out));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "ap", 2));
    TEST_ASSERT(!ds_trie_remove(&trie, "app", 3));

    const char embedded[] = { 'a', '\0', 'b' };
    TEST_ASSERT(ds_trie_set(&trie, embedded, 3, 7) == DS_OK);
    TEST_ASSERT(trie.len == 6);
    TEST_ASSERT(ds_trie_get(&trie, embedded, 3, &out));
    TEST_ASSERT(out == 7);
    TEST_ASSERT(ds_trie_has_prefix(&trie, embedded, 2));
    TEST_ASSERT(ds_trie_remove(&trie, embedded, 3));
    TEST_ASSERT(!ds_trie_get(&trie, embedded, 3, &out));

    TEST_ASSERT(ds_trie_remove(&trie, "apple", 5));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "ap", 2));
    TEST_ASSERT(ds_trie_remove(&trie, "ape", 3));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "ap", 2));
    TEST_ASSERT(ds_trie_remove(&trie, "banana", 6));
    TEST_ASSERT(ds_trie_remove(&trie, "", 0));
    TEST_ASSERT(ds_trie_remove(&trie, "a", 1));
    TEST_ASSERT(trie.len == 0);
    TEST_ASSERT(trie.root == nullptr);
    ds_trie_free(&trie);
}

TEST(test_prefix_and_pruning) {
    struct ds_trie trie;
    ds_trie_init(&trie);
    TEST_ASSERT(ds_trie_set(&trie, "car", 3, 1) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "cart", 4, 2) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "cat", 3, 3) == DS_OK);
    TEST_ASSERT(ds_trie_set(&trie, "dog", 3, 4) == DS_OK);
    TEST_ASSERT(trie.len == 4);

    TEST_ASSERT(ds_trie_has_prefix(&trie, "", 0));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "c", 1));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "car", 3));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "cart", 4));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "do", 2));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "cargo", 5));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "z", 1));

    TEST_ASSERT(ds_trie_remove(&trie, "car", 3));
    TEST_ASSERT(ds_trie_has_prefix(&trie, "car", 3));
    int32_t out = 0;
    TEST_ASSERT(!ds_trie_get(&trie, "car", 3, &out));
    TEST_ASSERT(ds_trie_get(&trie, "cart", 4, &out));
    TEST_ASSERT(out == 2);
    TEST_ASSERT(ds_trie_get(&trie, "cat", 3, &out));
    TEST_ASSERT(out == 3);

    TEST_ASSERT(ds_trie_remove(&trie, "cart", 4));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "car", 3));
    TEST_ASSERT(ds_trie_remove(&trie, "cat", 3));
    TEST_ASSERT(!ds_trie_has_prefix(&trie, "c", 1));
    TEST_ASSERT(ds_trie_get(&trie, "dog", 3, &out));
    TEST_ASSERT(out == 4);
    TEST_ASSERT(ds_trie_remove(&trie, "dog", 3));
    TEST_ASSERT(trie.len == 0);
    TEST_ASSERT(trie.root == nullptr);
    ds_trie_free(&trie);
}

int main(void) {
    struct test_state state = { 0 };
    printf("trie tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_get_replace_remove);
    RUN_TEST(&state, test_prefix_and_pruning);
    TEST_SUMMARY(&state);
}
