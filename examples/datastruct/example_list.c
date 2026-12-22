#include <stddef.h>
#include <stdio.h>

#include "datastruct/list.h"

struct task {
    int id;
    ds_list_node node;
};

static void init_task(struct task *task, int id) {
    task->id = id;
    ds_list_node_init(&task->node);
}

static void print_tasks(ds_list *list) {
    printf("tasks (%zu):", ds_list_len(list));
    for (ds_list_node *node = list->head.next; node != &list->head; node = node->next) {
        struct task *task = DS_LIST_ENTRY(node, struct task, node);
        printf(" %d", task->id);
    }
    printf("\n");
}

int main(void) {
    ds_list tasks;
    ds_list_init(&tasks);

    struct task one;
    struct task two;
    struct task three;
    struct task four;
    init_task(&one, 1);
    init_task(&two, 2);
    init_task(&three, 3);
    init_task(&four, 4);

    ds_list_push_back(&tasks, &one.node);
    ds_list_push_back(&tasks, &two.node);
    ds_list_push_front(&tasks, &three.node);
    ds_list_insert_before(&tasks, &one.node, &four.node);
    print_tasks(&tasks);

    ds_list_remove(&tasks, &two.node);
    printf("removed task %d\n", two.id);
    print_tasks(&tasks);

    return 0;
}
