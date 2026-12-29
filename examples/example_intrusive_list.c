#include <stddef.h>
#include <stdio.h>

#include "ds-c/intrusive_list.h"

struct task {
    int id;
    struct ds_intrusive_list_node node;
};

static void init_task(struct task *task, int id) {
    task->id = id;
    ds_intrusive_list_node_init(&task->node);
}

static void print_tasks(struct ds_intrusive_list *intrusive_list) {
    printf("tasks (%zu):", ds_intrusive_list_len(intrusive_list));
    for (struct ds_intrusive_list_node *node = intrusive_list->head.next; node != &intrusive_list->head;
         node = node->next) {
        struct task *task = DS_INTRUSIVE_LIST_ENTRY(node, struct task, node);
        printf(" %d", task->id);
    }
    printf("\n");
}

int main() {
    struct ds_intrusive_list tasks;
    ds_intrusive_list_init(&tasks);

    struct task one;
    struct task two;
    struct task three;
    struct task four;
    init_task(&one, 1);
    init_task(&two, 2);
    init_task(&three, 3);
    init_task(&four, 4);

    ds_intrusive_list_push_back(&tasks, &one.node);
    ds_intrusive_list_push_back(&tasks, &two.node);
    ds_intrusive_list_push_front(&tasks, &three.node);
    ds_intrusive_list_insert_before(&tasks, &one.node, &four.node);
    print_tasks(&tasks);

    ds_intrusive_list_remove(&tasks, &two.node);
    printf("removed task %d\n", two.id);
    print_tasks(&tasks);

    return 0;
}
