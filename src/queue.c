#include "ds-c/queue.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static struct ds_queue_node *queue_node_new(int32_t value) {
    struct ds_queue_node *node = malloc(sizeof(*node));
    if (node == nullptr) {
        return nullptr;
    }
    node->value = value;
    node->next = nullptr;
    return node;
}

void ds_queue_init(struct ds_queue *queue) {
    assert(queue != nullptr);
    queue->head = nullptr;
    queue->tail = nullptr;
    queue->len = 0;
}

void ds_queue_clear(struct ds_queue *queue) {
    assert(queue != nullptr);
    struct ds_queue_node *node = queue->head;
    while (node != nullptr) {
        struct ds_queue_node *next = node->next;
        free(node);
        node = next;
    }
    queue->head = nullptr;
    queue->tail = nullptr;
    queue->len = 0;
}

void ds_queue_free(struct ds_queue *queue) {
    assert(queue != nullptr);
    ds_queue_clear(queue);
}

enum ds_status ds_queue_push(struct ds_queue *queue, int32_t value) {
    assert(queue != nullptr);
    size_t new_len = 0;
    if (ckd_add(&new_len, queue->len, 1)) {
        return DS_ERR_OVERFLOW;
    }
    struct ds_queue_node *node = queue_node_new(value);
    if (node == nullptr) {
        return DS_ERR_NOMEM;
    }

    if (queue->tail == nullptr) {
        queue->head = node;
    } else {
        queue->tail->next = node;
    }
    queue->tail = node;
    queue->len = new_len;
    return DS_OK;
}

bool ds_queue_pop(struct ds_queue *queue, int32_t *out) {
    assert(queue != nullptr);
    assert(out != nullptr);
    if (queue->head == nullptr) {
        return false;
    }

    struct ds_queue_node *node = queue->head;
    *out = node->value;
    queue->head = node->next;
    if (queue->head == nullptr) {
        queue->tail = nullptr;
    }
    free(node);
    queue->len--;
    return true;
}

bool ds_queue_peek(const struct ds_queue *queue, int32_t *out) {
    assert(queue != nullptr);
    assert(out != nullptr);
    if (queue->head == nullptr) {
        return false;
    }
    *out = queue->head->value;
    return true;
}
