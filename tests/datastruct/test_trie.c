#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "datastruct/status.h"
#include "datastruct/trie.h"
#include "test_common.h"

static bool key_has_value(const ds_trie *trie, const char *key, int expected) {
    int value = 0;
    return ds_trie_find(trie, key, strlen(key), &value) && value == expected;
}

TEST(test_init_and_empty) {
    ds_trie trie;
    ds_trie_init(&trie, sizeof(int));
    CHECK(trie.root == nullptr);
    CHECK(ds_trie_len(&trie) == 0);
    CHECK(ds_trie_is_empty(&trie));

    int out = 77;
    CHECK(!ds_trie_find(&trie, "cat", 3, &out));
    CHECK(out == 77);
    CHECK(!ds_trie_has_prefix(&trie, "", 0));
    ds_trie_clear(&trie);
    CHECK(ds_trie_len(&trie) == 0);

    ds_trie_free(&trie);
    CHECK(trie.root == nullptr);
    CHECK(ds_trie_len(&trie) == 0);
    CHECK(trie.value_size == 0);
    ds_trie_free(&trie);
}

TEST(test_insert_find_replace) {
    ds_trie trie;
    ds_trie_init(&trie, sizeof(int));
    int value10 = 10;
    int value20 = 20;
    int value30 = 30;
    bool inserted = false;

    CHECK(ds_trie_insert(&trie, "cat", 3, &value10, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_insert(&trie, "car", 3, &value20, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_insert(&trie, "dog", 3, &value30, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_len(&trie) == 3);
    CHECK(key_has_value(&trie, "cat", 10));
    CHECK(key_has_value(&trie, "car", 20));
    CHECK(key_has_value(&trie, "dog", 30));
    value10 = 99;
    CHECK(key_has_value(&trie, "cat", 10));

    int value5 = 5;
    CHECK(ds_trie_insert(&trie, "ca", 2, &value5, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_len(&trie) == 4);
    CHECK(key_has_value(&trie, "ca", 5));

    int value6 = 6;
    inserted = true;
    CHECK(ds_trie_insert(&trie, "ca", 2, &value6, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_trie_len(&trie) == 4);
    CHECK(key_has_value(&trie, "ca", 6));

    int out = 77;
    CHECK(!ds_trie_find(&trie, "cow", 3, &out));
    CHECK(out == 77);
    CHECK(!ds_trie_erase(&trie, "cow", 3));
    CHECK(ds_trie_has_prefix(&trie, "ca", 2));
    CHECK(ds_trie_has_prefix(&trie, "do", 2));
    CHECK(!ds_trie_has_prefix(&trie, "z", 1));

    CHECK(ds_trie_erase(&trie, "ca", 2));
    CHECK(ds_trie_len(&trie) == 3);
    CHECK(!key_has_value(&trie, "ca", 6));
    CHECK(ds_trie_has_prefix(&trie, "ca", 2));
    CHECK(key_has_value(&trie, "cat", 10));
    CHECK(key_has_value(&trie, "car", 20));
    ds_trie_free(&trie);
}

TEST(test_prefixes_and_pruning) {
    ds_trie trie;
    ds_trie_init(&trie, sizeof(int));
    int value1 = 1;
    int value2 = 2;
    int value3 = 3;
    bool inserted = false;

    CHECK(ds_trie_insert(&trie, "", 0, &value1, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_insert(&trie, "a", 1, &value2, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_insert(&trie, "ab", 2, &value3, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_len(&trie) == 3);
    CHECK(key_has_value(&trie, "", 1));
    CHECK(ds_trie_has_prefix(&trie, "", 0));
    CHECK(ds_trie_has_prefix(&trie, "a", 1));
    CHECK(ds_trie_has_prefix(&trie, "ab", 2));
    CHECK(!ds_trie_has_prefix(&trie, "abc", 3));

    CHECK(ds_trie_erase(&trie, "a", 1));
    CHECK(ds_trie_len(&trie) == 2);
    CHECK(!key_has_value(&trie, "a", 2));
    CHECK(key_has_value(&trie, "ab", 3));
    CHECK(key_has_value(&trie, "", 1));
    CHECK(ds_trie_has_prefix(&trie, "a", 1));

    CHECK(ds_trie_erase(&trie, "ab", 2));
    CHECK(ds_trie_len(&trie) == 1);
    CHECK(ds_trie_has_prefix(&trie, "a", 1) == false);
    CHECK(key_has_value(&trie, "", 1));

    CHECK(ds_trie_erase(&trie, "", 0));
    CHECK(ds_trie_len(&trie) == 0);
    CHECK(trie.root == nullptr);
    CHECK(ds_trie_is_empty(&trie));
    CHECK(!ds_trie_find(&trie, "", 0, &value1));
    CHECK(!ds_trie_has_prefix(&trie, "", 0));
    ds_trie_free(&trie);
}

TEST(test_byte_keys_and_long_key) {
    ds_trie trie;
    ds_trie_init(&trie, sizeof(int));
    const unsigned char key1[] = {'a', 0, 'b'};
    const unsigned char key2[] = {'a', 0, 'c'};
    const unsigned char key3[] = {0, 255, 1};
    int values[] = {11, 22, 33};

    CHECK(ds_trie_insert(&trie, key1, sizeof(key1), &values[0], nullptr) == DS_OK);
    CHECK(ds_trie_insert(&trie, key2, sizeof(key2), &values[1], nullptr) == DS_OK);
    CHECK(ds_trie_insert(&trie, key3, sizeof(key3), &values[2], nullptr) == DS_OK);
    int out = 0;
    CHECK(ds_trie_find(&trie, key1, sizeof(key1), &out));
    CHECK(out == 11);
    CHECK(ds_trie_find(&trie, key2, sizeof(key2), &out));
    CHECK(out == 22);
    CHECK(ds_trie_find(&trie, key3, sizeof(key3), &out));
    CHECK(out == 33);
    CHECK(ds_trie_has_prefix(&trie, key1, 2));
    CHECK(ds_trie_has_prefix(&trie, key1, sizeof(key1)));
    CHECK(!ds_trie_has_prefix(&trie, "zz", 2));

    unsigned char long_key[300];
    for (size_t i = 0; i < sizeof(long_key); i++) {
        long_key[i] = (unsigned char)(i * 37);
    }
    int long_value = 44;
    CHECK(ds_trie_insert(&trie, long_key, sizeof(long_key), &long_value, nullptr) == DS_OK);
    CHECK(ds_trie_find(&trie, long_key, sizeof(long_key), &out));
    CHECK(out == 44);

    ds_trie_clear(&trie);
    CHECK(ds_trie_len(&trie) == 0);
    CHECK(trie.root == nullptr);
    CHECK(!ds_trie_find(&trie, long_key, sizeof(long_key), &out));
    CHECK(!ds_trie_has_prefix(&trie, key1, 2));

    CHECK(ds_trie_insert(&trie, key1, sizeof(key1), &values[0], nullptr) == DS_OK);
    CHECK(ds_trie_find(&trie, key1, sizeof(key1), &out));
    ds_trie_free(&trie);
}

TEST(test_zero_size_values) {
    ds_trie trie;
    ds_trie_init(&trie, 0);
    bool inserted = false;

    CHECK(ds_trie_insert(&trie, "x", 1, nullptr, &inserted) == DS_OK);
    CHECK(inserted);
    CHECK(ds_trie_len(&trie) == 1);
    CHECK(ds_trie_find(&trie, "x", 1, nullptr));
    CHECK(!ds_trie_find(&trie, "y", 1, nullptr));

    inserted = true;
    CHECK(ds_trie_insert(&trie, "x", 1, nullptr, &inserted) == DS_OK);
    CHECK(!inserted);
    CHECK(ds_trie_insert(&trie, "xy", 2, nullptr, nullptr) == DS_OK);
    CHECK(ds_trie_len(&trie) == 2);
    CHECK(ds_trie_has_prefix(&trie, "xy", 2));
    CHECK(ds_trie_erase(&trie, "x", 1));
    CHECK(!ds_trie_find(&trie, "x", 1, nullptr));
    CHECK(ds_trie_find(&trie, "xy", 2, nullptr));
    CHECK(ds_trie_erase(&trie, "xy", 2));
    CHECK(ds_trie_len(&trie) == 0);
    CHECK(trie.root == nullptr);
    ds_trie_free(&trie);
}

int main(void) {
    test_state ts = {0};
    printf("trie tests:\n");
    RUN_TEST(&ts, test_init_and_empty);
    RUN_TEST(&ts, test_insert_find_replace);
    RUN_TEST(&ts, test_prefixes_and_pruning);
    RUN_TEST(&ts, test_byte_keys_and_long_key);
    RUN_TEST(&ts, test_zero_size_values);
    TEST_SUMMARY(&ts);
}
