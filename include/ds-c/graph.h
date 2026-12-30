#ifndef DS_C_GRAPH_H
#define DS_C_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#include "status.h"

/*
 * Invariants:
 *   adjacency is nullptr when vertex_count == 0; otherwise it points to
 *   vertex_count adjacency-list heads.
 *   Each edge record lives in adjacency[from], has 0 <= to < vertex_count,
 *   and at most one record exists for each ordered pair.
 *   edge_count is the number of logical edges. A directed edge is one record;
 *   an undirected non-self edge is two records with equal weights, one at
 *   each endpoint; an undirected self-loop is one record.
 */
struct ds_graph_edge {
    size_t to;
    int32_t weight;
    struct ds_graph_edge *next;
};

struct ds_graph {
    struct ds_graph_edge **adjacency;
    size_t vertex_count;
    size_t edge_count;
    bool directed;
};

enum ds_status ds_graph_init(struct ds_graph *graph, size_t vertex_count, bool directed);

void ds_graph_free(struct ds_graph *graph);

void ds_graph_clear(struct ds_graph *graph);

enum ds_status ds_graph_add_edge(struct ds_graph *graph, size_t from, size_t to, int32_t weight);

bool ds_graph_remove_edge(struct ds_graph *graph, size_t from, size_t to);

bool ds_graph_get_edge(const struct ds_graph *graph, size_t from, size_t to, int32_t *out_weight);

enum ds_status ds_graph_bfs(const struct ds_graph *graph, size_t start, size_t *order, size_t *out_count);

enum ds_status ds_graph_dfs(const struct ds_graph *graph, size_t start, size_t *order, size_t *out_count);

#endif /* DS_C_GRAPH_H */
