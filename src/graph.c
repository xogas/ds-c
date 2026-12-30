#include "ds-c/graph.h"

#include <assert.h>
#include <stdckdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "ds-c/status.h"

static size_t graph_vertex_limit(void) {
    size_t size_limit = SIZE_MAX / sizeof(struct ds_graph_edge *);
    size_t ptrdiff_limit = (size_t)PTRDIFF_MAX / sizeof(struct ds_graph_edge *);
    return size_limit < ptrdiff_limit ? size_limit : ptrdiff_limit;
}

static struct ds_graph_edge *graph_edge_new(size_t to, int32_t weight) {
    struct ds_graph_edge *edge = malloc(sizeof(*edge));
    if (edge == nullptr) {
        return nullptr;
    }
    edge->to = to;
    edge->weight = weight;
    edge->next = nullptr;
    return edge;
}

static struct ds_graph_edge *graph_find_edge(struct ds_graph *graph, size_t from, size_t to) {
    for (struct ds_graph_edge *edge = graph->adjacency[from]; edge != nullptr; edge = edge->next) {
        if (edge->to == to) {
            return edge;
        }
    }
    return nullptr;
}

static const struct ds_graph_edge *graph_find_const_edge(const struct ds_graph *graph, size_t from, size_t to) {
    for (const struct ds_graph_edge *edge = graph->adjacency[from]; edge != nullptr; edge = edge->next) {
        if (edge->to == to) {
            return edge;
        }
    }
    return nullptr;
}

static bool graph_unlink_edge(struct ds_graph *graph, size_t from, size_t to) {
    struct ds_graph_edge **link = &graph->adjacency[from];
    while (*link != nullptr) {
        struct ds_graph_edge *edge = *link;
        if (edge->to == to) {
            *link = edge->next;
            free(edge);
            return true;
        }
        link = &edge->next;
    }
    return false;
}

enum ds_status ds_graph_init(struct ds_graph *graph, size_t vertex_count, bool directed) {
    assert(graph != nullptr);
    if (vertex_count > graph_vertex_limit()) {
        return DS_ERR_OVERFLOW;
    }
    size_t bytes = 0;
    if (ckd_mul(&bytes, vertex_count, sizeof(*graph->adjacency))) {
        return DS_ERR_OVERFLOW;
    }

    struct ds_graph_edge **adjacency = nullptr;
    if (vertex_count > 0) {
        adjacency = malloc(bytes);
        if (adjacency == nullptr) {
            return DS_ERR_NOMEM;
        }
        for (size_t i = 0; i < vertex_count; i++) {
            adjacency[i] = nullptr;
        }
    }
    graph->adjacency = adjacency;
    graph->vertex_count = vertex_count;
    graph->edge_count = 0;
    graph->directed = directed;
    return DS_OK;
}

void ds_graph_clear(struct ds_graph *graph) {
    assert(graph != nullptr);
    for (size_t from = 0; from < graph->vertex_count; from++) {
        struct ds_graph_edge *edge = graph->adjacency[from];
        while (edge != nullptr) {
            struct ds_graph_edge *next = edge->next;
            free(edge);
            edge = next;
        }
        graph->adjacency[from] = nullptr;
    }
    graph->edge_count = 0;
}

void ds_graph_free(struct ds_graph *graph) {
    assert(graph != nullptr);
    ds_graph_clear(graph);
    free(graph->adjacency);
    *graph = (struct ds_graph){ .adjacency = nullptr, .vertex_count = 0, .edge_count = 0, .directed = false };
}

enum ds_status ds_graph_add_edge(struct ds_graph *graph, size_t from, size_t to, int32_t weight) {
    assert(graph != nullptr);
    assert(from < graph->vertex_count);
    assert(to < graph->vertex_count);

    if (graph->directed || from == to) {
        struct ds_graph_edge *existing = graph_find_edge(graph, from, to);
        if (existing != nullptr) {
            existing->weight = weight;
            return DS_OK;
        }
        size_t new_edge_count = 0;
        if (ckd_add(&new_edge_count, graph->edge_count, 1)) {
            return DS_ERR_OVERFLOW;
        }
        struct ds_graph_edge *edge = graph_edge_new(to, weight);
        if (edge == nullptr) {
            return DS_ERR_NOMEM;
        }
        edge->next = graph->adjacency[from];
        graph->adjacency[from] = edge;
        graph->edge_count = new_edge_count;
        return DS_OK;
    }

    struct ds_graph_edge *forward = graph_find_edge(graph, from, to);
    if (forward != nullptr) {
        struct ds_graph_edge *reverse = graph_find_edge(graph, to, from);
        forward->weight = weight;
        if (reverse != nullptr) {
            reverse->weight = weight;
        }
        return DS_OK;
    }
    size_t new_edge_count = 0;
    if (ckd_add(&new_edge_count, graph->edge_count, 1)) {
        return DS_ERR_OVERFLOW;
    }
    forward = graph_edge_new(to, weight);
    if (forward == nullptr) {
        return DS_ERR_NOMEM;
    }
    struct ds_graph_edge *reverse = graph_edge_new(from, weight);
    if (reverse == nullptr) {
        free(forward);
        return DS_ERR_NOMEM;
    }
    forward->next = graph->adjacency[from];
    graph->adjacency[from] = forward;
    reverse->next = graph->adjacency[to];
    graph->adjacency[to] = reverse;
    graph->edge_count = new_edge_count;
    return DS_OK;
}

bool ds_graph_remove_edge(struct ds_graph *graph, size_t from, size_t to) {
    assert(graph != nullptr);
    assert(from < graph->vertex_count);
    assert(to < graph->vertex_count);
    if (!graph_unlink_edge(graph, from, to)) {
        return false;
    }
    if (!graph->directed && from != to) {
        bool removed_reverse = graph_unlink_edge(graph, to, from);
        assert(removed_reverse);
        (void)removed_reverse;
    }
    graph->edge_count--;
    return true;
}

bool ds_graph_get_edge(const struct ds_graph *graph, size_t from, size_t to, int32_t *out_weight) {
    assert(graph != nullptr);
    assert(from < graph->vertex_count);
    assert(to < graph->vertex_count);
    assert(out_weight != nullptr);
    const struct ds_graph_edge *edge = graph_find_const_edge(graph, from, to);
    if (edge == nullptr) {
        return false;
    }
    *out_weight = edge->weight;
    return true;
}

enum ds_status ds_graph_bfs(const struct ds_graph *graph, size_t start, size_t *order, size_t *out_count) {
    assert(graph != nullptr);
    assert(start < graph->vertex_count);
    assert(order != nullptr);
    assert(out_count != nullptr);
    unsigned char *visited = malloc(graph->vertex_count);
    if (visited == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < graph->vertex_count; i++) {
        visited[i] = 0;
    }

    size_t count = 0;
    size_t head = 0;
    visited[start] = 1;
    order[count++] = start;
    while (head < count) {
        size_t vertex = order[head++];
        for (const struct ds_graph_edge *edge = graph->adjacency[vertex]; edge != nullptr; edge = edge->next) {
            if (!visited[edge->to]) {
                visited[edge->to] = 1;
                order[count++] = edge->to;
            }
        }
    }
    free(visited);
    *out_count = count;
    return DS_OK;
}

static void graph_dfs_visit(
    const struct ds_graph *graph, size_t vertex, unsigned char *visited, size_t *order, size_t *count
) {
    visited[vertex] = 1;
    order[*count] = vertex;
    (*count)++;
    for (const struct ds_graph_edge *edge = graph->adjacency[vertex]; edge != nullptr; edge = edge->next) {
        if (!visited[edge->to]) {
            graph_dfs_visit(graph, edge->to, visited, order, count);
        }
    }
}

enum ds_status ds_graph_dfs(const struct ds_graph *graph, size_t start, size_t *order, size_t *out_count) {
    assert(graph != nullptr);
    assert(start < graph->vertex_count);
    assert(order != nullptr);
    assert(out_count != nullptr);
    unsigned char *visited = malloc(graph->vertex_count);
    if (visited == nullptr) {
        return DS_ERR_NOMEM;
    }
    for (size_t i = 0; i < graph->vertex_count; i++) {
        visited[i] = 0;
    }

    size_t count = 0;
    graph_dfs_visit(graph, start, visited, order, &count);
    free(visited);
    *out_count = count;
    return DS_OK;
}
