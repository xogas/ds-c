#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/skip_list.h"
#include "ds-c/status.h"
#include "test.h"

static bool skip_list_valid(const struct ds_skip_list *list) {
    if (list->head.level != DS_SKIP_LIST_MAX_LEVEL) {
        return false;
    }
    if (list->level < 1 || list->level > DS_SKIP_LIST_MAX_LEVEL) {
        return false;
    }
    for (int32_t i = list->level; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
        if (list->head.next[i] != nullptr) {
            return false;
        }
    }

    size_t count = 0;
    bool have_prev = false;
    int32_t prev = 0;
    const struct ds_skip_list_node *node = list->head.next[0];
    while (node != nullptr) {
        if (have_prev && node->key <= prev) {
            return false;
        }
        prev = node->key;
        have_prev = true;
        if (node->level < 1 || node->level > DS_SKIP_LIST_MAX_LEVEL) {
            return false;
        }
        for (int32_t i = node->level; i < DS_SKIP_LIST_MAX_LEVEL; i++) {
            if (node->next[i] != nullptr) {
                return false;
            }
        }
        count++;
        node = node->next[0];
    }
    if (count != list->len) {
        return false;
    }

    for (int32_t level = 0; level < list->level; level++) {
        const struct ds_skip_list_node *cur = list->head.next[level];
        bool have = false;
        int32_t last = 0;
        while (cur != nullptr) {
            if (cur->level <= level) {
                return false;
            }
            if (have && cur->key <= last) {
                return false;
            }
            last = cur->key;
            have = true;
            cur = cur->next[level];
        }
    }
    for (int32_t level = 1; level < list->level; level++) {
        for (const struct ds_skip_list_node *n = list->head.next[0]; n != nullptr; n = n->next[0]) {
            if (n->level > level) {
                const struct ds_skip_list_node *cur = list->head.next[level];
                while (cur != nullptr && cur != n) {
                    cur = cur->next[level];
                }
                if (cur != n) {
                    return false;
                }
            }
        }
    }
    return true;
}

TEST(test_init_and_empty) {
    struct ds_skip_list list;
    ds_skip_list_init(&list);
    TEST_ASSERT(list.head.level == DS_SKIP_LIST_MAX_LEVEL);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.level == 1);
    TEST_ASSERT(list.head.next[0] == nullptr);
    TEST_ASSERT(skip_list_valid(&list));

    int32_t out = -1;
    TEST_ASSERT(!ds_skip_list_get(&list, 1, &out));
    TEST_ASSERT(out == -1);
    TEST_ASSERT(!ds_skip_list_remove(&list, 1));

    ds_skip_list_clear(&list);
    TEST_ASSERT(list.len == 0);
    ds_skip_list_free(&list);
    TEST_ASSERT(list.len == 0);
    ds_skip_list_free(&list);
}

TEST(test_set_get_replace_and_remove) {
    struct ds_skip_list list;
    ds_skip_list_init(&list);
    int32_t keys[] = { 50, 30, 70, 20, 40, 60, 80 };
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_skip_list_set(&list, keys[i], keys[i] + 1) == DS_OK);
        TEST_ASSERT(skip_list_valid(&list));
    }
    TEST_ASSERT(list.len == 7);

    int32_t out = 0;
    for (size_t i = 0; i < 7; i++) {
        TEST_ASSERT(ds_skip_list_get(&list, keys[i], &out));
        TEST_ASSERT(out == keys[i] + 1);
    }
    TEST_ASSERT(!ds_skip_list_get(&list, 99, &out));

    TEST_ASSERT(ds_skip_list_set(&list, 40, 400) == DS_OK);
    TEST_ASSERT(list.len == 7);
    TEST_ASSERT(ds_skip_list_get(&list, 40, &out));
    TEST_ASSERT(out == 400);

    TEST_ASSERT(ds_skip_list_set(&list, INT32_MIN, 1) == DS_OK);
    TEST_ASSERT(ds_skip_list_set(&list, INT32_MAX, 2) == DS_OK);
    TEST_ASSERT(skip_list_valid(&list));
    TEST_ASSERT(ds_skip_list_get(&list, INT32_MIN, &out));
    TEST_ASSERT(out == 1);
    TEST_ASSERT(ds_skip_list_get(&list, INT32_MAX, &out));
    TEST_ASSERT(out == 2);

    TEST_ASSERT(ds_skip_list_remove(&list, 20));
    TEST_ASSERT(!ds_skip_list_get(&list, 20, &out));
    TEST_ASSERT(ds_skip_list_remove(&list, 30));
    TEST_ASSERT(!ds_skip_list_get(&list, 30, &out));
    TEST_ASSERT(ds_skip_list_remove(&list, 50));
    TEST_ASSERT(!ds_skip_list_get(&list, 50, &out));
    TEST_ASSERT(skip_list_valid(&list));
    TEST_ASSERT(!ds_skip_list_remove(&list, 99));

    TEST_ASSERT(ds_skip_list_remove(&list, INT32_MIN));
    TEST_ASSERT(ds_skip_list_remove(&list, INT32_MAX));
    ds_skip_list_clear(&list);
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.level == 1);
    TEST_ASSERT(skip_list_valid(&list));
    TEST_ASSERT(ds_skip_list_set(&list, 7, 70) == DS_OK);
    TEST_ASSERT(ds_skip_list_get(&list, 7, &out));
    TEST_ASSERT(out == 70);
    ds_skip_list_free(&list);
}

TEST(test_many_keys) {
    struct ds_skip_list list;
    ds_skip_list_init(&list);
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_skip_list_set(&list, i, i * 2) == DS_OK);
        TEST_ASSERT(skip_list_valid(&list));
    }
    TEST_ASSERT(list.len == 100);

    int32_t out = 0;
    for (int32_t i = 0; i < 100; i++) {
        TEST_ASSERT(ds_skip_list_get(&list, i, &out));
        TEST_ASSERT(out == i * 2);
    }
    for (int32_t i = 0; i < 100; i += 3) {
        TEST_ASSERT(ds_skip_list_remove(&list, i));
        TEST_ASSERT(skip_list_valid(&list));
    }
    for (int32_t i = 0; i < 100; i++) {
        bool found = ds_skip_list_get(&list, i, &out);
        TEST_ASSERT(found == (i % 3 != 0));
    }
    for (int32_t i = 0; i < 100; i++) {
        if (i % 3 != 0) {
            TEST_ASSERT(ds_skip_list_remove(&list, i));
            TEST_ASSERT(skip_list_valid(&list));
        }
    }
    TEST_ASSERT(list.len == 0);
    TEST_ASSERT(list.level == 1);
    ds_skip_list_free(&list);
}

int main(void) {
    struct test_state state = { 0 };
    printf("skip_list tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_set_get_replace_and_remove);
    RUN_TEST(&state, test_many_keys);
    TEST_SUMMARY(&state);
}
