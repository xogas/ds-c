#include <stddef.h>
#include <stdio.h>

#include "ds/ilist.h"

struct task {
    int id;
    ds_ilist_node node;
};

static void init_task(struct task *task, int id) {
    task->id = id;
    ds_ilist_node_init(&task->node);
}

static void print_tasks(ds_ilist *ilist) {
    printf("tasks (%zu):", ds_ilist_len(ilist));
    for (ds_ilist_node *node = ilist->head.next; node != &ilist->head; node = node->next) {
        struct task *task = DS_ILIST_ENTRY(node, struct task, node);
        printf(" %d", task->id);
    }
    printf("\n");
}

int main(void) {
    ds_ilist tasks;
    ds_ilist_init(&tasks);

    struct task one;
    struct task two;
    struct task three;
    struct task four;
    init_task(&one, 1);
    init_task(&two, 2);
    init_task(&three, 3);
    init_task(&four, 4);

    ds_ilist_push_back(&tasks, &one.node);
    ds_ilist_push_back(&tasks, &two.node);
    ds_ilist_push_front(&tasks, &three.node);
    ds_ilist_insert_before(&tasks, &one.node, &four.node);
    print_tasks(&tasks);

    ds_ilist_remove(&tasks, &two.node);
    printf("removed task %d\n", two.id);
    print_tasks(&tasks);

    return 0;
}
