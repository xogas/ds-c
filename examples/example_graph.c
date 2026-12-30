#include <stddef.h>
#include <stdio.h>

#include "ds-c/graph.h"
#include "ds-c/status.h"

int main() {
    struct ds_graph graph;
    if (ds_graph_init(&graph, 5, false) != DS_OK) {
        return 1;
    }

#define TRY(expr)              \
    do {                       \
        if ((expr) != DS_OK) { \
            goto fail;         \
        }                      \
    } while (0)

    TRY(ds_graph_add_edge(&graph, 0, 1, 1));
    TRY(ds_graph_add_edge(&graph, 0, 2, 1));
    TRY(ds_graph_add_edge(&graph, 1, 3, 1));
    TRY(ds_graph_add_edge(&graph, 2, 4, 1));

#undef TRY

    size_t order[8];
    size_t count = 0;
    if (ds_graph_bfs(&graph, 0, order, &count) != DS_OK) {
        ds_graph_free(&graph);
        return 1;
    }
    printf("graph (%zu vertices, %zu edges), bfs from 0:", graph.vertex_count, graph.edge_count);
    for (size_t i = 0; i < count; i++) {
        printf(" %zu", order[i]);
    }
    printf("\n");
    if (ds_graph_dfs(&graph, 0, order, &count) != DS_OK) {
        ds_graph_free(&graph);
        return 1;
    }
    printf("dfs from 0:");
    for (size_t i = 0; i < count; i++) {
        printf(" %zu", order[i]);
    }
    printf("\n");
    ds_graph_free(&graph);
    return 0;

fail:
    ds_graph_free(&graph);
    return 1;
}
