#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ds-c/graph.h"
#include "ds-c/status.h"
#include "test.h"

static bool graph_valid(const struct ds_graph *graph) {
    if (graph->vertex_count == 0) {
        return graph->adjacency == nullptr && graph->edge_count == 0;
    }
    if (graph->adjacency == nullptr) {
        return false;
    }
    size_t records = 0;
    size_t self_loops = 0;
    for (size_t from = 0; from < graph->vertex_count; from++) {
        for (const struct ds_graph_edge *edge = graph->adjacency[from]; edge != nullptr; edge = edge->next) {
            if (edge->to >= graph->vertex_count) {
                return false;
            }
            for (const struct ds_graph_edge *other = edge->next; other != nullptr; other = other->next) {
                if (other->to == edge->to) {
                    return false;
                }
            }
            if (!graph->directed && from == edge->to) {
                self_loops++;
            }
            if (!graph->directed && from != edge->to) {
                bool found = false;
                for (const struct ds_graph_edge *reverse = graph->adjacency[edge->to]; reverse != nullptr;
                     reverse = reverse->next) {
                    if (reverse->to == from) {
                        found = reverse->weight == edge->weight;
                        break;
                    }
                }
                if (!found) {
                    return false;
                }
            }
            records++;
        }
    }
    size_t expected = graph->directed ? graph->edge_count : 2 * graph->edge_count - self_loops;
    return records == expected;
}

static bool order_is_permutation(const size_t *order, size_t count, size_t vertex_count) {
    for (size_t i = 0; i < count; i++) {
        if (order[i] >= vertex_count) {
            return false;
        }
        for (size_t j = i + 1; j < count; j++) {
            if (order[i] == order[j]) {
                return false;
            }
        }
    }
    return true;
}

static bool order_contains(const size_t *order, size_t count, size_t vertex) {
    for (size_t i = 0; i < count; i++) {
        if (order[i] == vertex) {
            return true;
        }
    }
    return false;
}

TEST(test_init_and_empty) {
    struct ds_graph graph = { .adjacency = nullptr, .vertex_count = 0, .edge_count = 0, .directed = false };
    TEST_ASSERT(ds_graph_init(&graph, SIZE_MAX, false) == DS_ERR_OVERFLOW);
    TEST_ASSERT(graph.adjacency == nullptr);
    TEST_ASSERT(ds_graph_init(&graph, 0, false) == DS_OK);
    TEST_ASSERT(graph.adjacency == nullptr);
    TEST_ASSERT(graph.vertex_count == 0);
    TEST_ASSERT(graph.edge_count == 0);
    TEST_ASSERT(graph_valid(&graph));
    ds_graph_free(&graph);
    ds_graph_free(&graph);

    TEST_ASSERT(ds_graph_init(&graph, 3, false) == DS_OK);
    TEST_ASSERT(graph.adjacency != nullptr);
    TEST_ASSERT(graph.vertex_count == 3);
    TEST_ASSERT(graph.edge_count == 0);
    TEST_ASSERT(!graph.directed);
    int32_t weight = 0;
    TEST_ASSERT(!ds_graph_get_edge(&graph, 0, 1, &weight));
    TEST_ASSERT(!ds_graph_remove_edge(&graph, 0, 1));
    TEST_ASSERT(graph_valid(&graph));
    ds_graph_clear(&graph);
    TEST_ASSERT(graph.vertex_count == 3);
    TEST_ASSERT(graph.edge_count == 0);
    ds_graph_free(&graph);
}

TEST(test_directed_edges) {
    struct ds_graph graph;
    TEST_ASSERT(ds_graph_init(&graph, 4, true) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 1, 5) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 1, 2, 7) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 1, 9) == DS_OK);
    TEST_ASSERT(graph.edge_count == 2);
    TEST_ASSERT(graph_valid(&graph));

    int32_t weight = 0;
    TEST_ASSERT(ds_graph_get_edge(&graph, 0, 1, &weight));
    TEST_ASSERT(weight == 9);
    TEST_ASSERT(ds_graph_get_edge(&graph, 1, 2, &weight));
    TEST_ASSERT(weight == 7);
    TEST_ASSERT(!ds_graph_get_edge(&graph, 1, 0, &weight));
    TEST_ASSERT(!ds_graph_get_edge(&graph, 2, 1, &weight));

    TEST_ASSERT(ds_graph_add_edge(&graph, 2, 2, 11) == DS_OK);
    TEST_ASSERT(graph.edge_count == 3);
    TEST_ASSERT(ds_graph_get_edge(&graph, 2, 2, &weight));
    TEST_ASSERT(weight == 11);
    TEST_ASSERT(graph_valid(&graph));

    TEST_ASSERT(ds_graph_remove_edge(&graph, 0, 1));
    TEST_ASSERT(!ds_graph_remove_edge(&graph, 0, 1));
    TEST_ASSERT(!ds_graph_get_edge(&graph, 0, 1, &weight));
    TEST_ASSERT(ds_graph_remove_edge(&graph, 2, 2));
    TEST_ASSERT(!ds_graph_get_edge(&graph, 2, 2, &weight));
    TEST_ASSERT(graph.edge_count == 1);
    TEST_ASSERT(graph_valid(&graph));
    ds_graph_free(&graph);
}

TEST(test_undirected_edges) {
    struct ds_graph graph;
    TEST_ASSERT(ds_graph_init(&graph, 4, false) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 1, 3) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 2, 3, 4) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 1, 8) == DS_OK);
    TEST_ASSERT(graph.edge_count == 2);
    TEST_ASSERT(graph_valid(&graph));

    int32_t weight = 0;
    TEST_ASSERT(ds_graph_get_edge(&graph, 0, 1, &weight));
    TEST_ASSERT(weight == 8);
    TEST_ASSERT(ds_graph_get_edge(&graph, 1, 0, &weight));
    TEST_ASSERT(weight == 8);
    TEST_ASSERT(ds_graph_get_edge(&graph, 2, 3, &weight));
    TEST_ASSERT(weight == 4);

    TEST_ASSERT(ds_graph_remove_edge(&graph, 0, 1));
    TEST_ASSERT(!ds_graph_get_edge(&graph, 0, 1, &weight));
    TEST_ASSERT(!ds_graph_get_edge(&graph, 1, 0, &weight));
    TEST_ASSERT(graph.edge_count == 1);
    TEST_ASSERT(ds_graph_add_edge(&graph, 2, 2, 5) == DS_OK);
    TEST_ASSERT(graph.edge_count == 2);
    TEST_ASSERT(ds_graph_get_edge(&graph, 2, 2, &weight));
    TEST_ASSERT(weight == 5);
    TEST_ASSERT(graph_valid(&graph));
    TEST_ASSERT(ds_graph_remove_edge(&graph, 2, 2));
    TEST_ASSERT(graph.edge_count == 1);
    TEST_ASSERT(graph_valid(&graph));
    ds_graph_free(&graph);
}

TEST(test_traversals) {
    struct ds_graph graph;
    TEST_ASSERT(ds_graph_init(&graph, 6, false) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 1, 1) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 0, 2, 1) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 1, 3, 1) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&graph, 2, 4, 1) == DS_OK);

    size_t order[8];
    size_t count = 0;
    TEST_ASSERT(ds_graph_bfs(&graph, 0, order, &count) == DS_OK);
    TEST_ASSERT(count == 5);
    TEST_ASSERT(order[0] == 0);
    TEST_ASSERT(order_is_permutation(order, count, 6));
    for (size_t v = 0; v < 5; v++) {
        TEST_ASSERT(order_contains(order, count, v));
    }
    TEST_ASSERT(!order_contains(order, count, 5));

    size_t dfs_count = 0;
    TEST_ASSERT(ds_graph_dfs(&graph, 0, order, &dfs_count) == DS_OK);
    TEST_ASSERT(dfs_count == 5);
    TEST_ASSERT(order[0] == 0);
    TEST_ASSERT(order_is_permutation(order, dfs_count, 6));
    for (size_t v = 0; v < 5; v++) {
        TEST_ASSERT(order_contains(order, dfs_count, v));
    }
    TEST_ASSERT(!order_contains(order, dfs_count, 5));

    TEST_ASSERT(ds_graph_bfs(&graph, 5, order, &count) == DS_OK);
    TEST_ASSERT(count == 1);
    TEST_ASSERT(order[0] == 5);
    ds_graph_free(&graph);

    struct ds_graph directed;
    TEST_ASSERT(ds_graph_init(&directed, 4, true) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&directed, 0, 1, 1) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&directed, 0, 2, 1) == DS_OK);
    TEST_ASSERT(ds_graph_add_edge(&directed, 1, 3, 1) == DS_OK);
    TEST_ASSERT(ds_graph_bfs(&directed, 0, order, &count) == DS_OK);
    TEST_ASSERT(count == 4);
    TEST_ASSERT(ds_graph_bfs(&directed, 3, order, &count) == DS_OK);
    TEST_ASSERT(count == 1);
    TEST_ASSERT(ds_graph_dfs(&directed, 0, order, &count) == DS_OK);
    TEST_ASSERT(count == 4);
    ds_graph_free(&directed);
}

int main(void) {
    struct test_state state = { 0 };
    printf("graph tests:\n");
    RUN_TEST(&state, test_init_and_empty);
    RUN_TEST(&state, test_directed_edges);
    RUN_TEST(&state, test_undirected_edges);
    RUN_TEST(&state, test_traversals);
    TEST_SUMMARY(&state);
}
