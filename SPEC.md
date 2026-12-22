# SPEC

## Purpose

dsa-c is a long-lived personal C23 library of storage data structures and algorithms. It is not production software: thread safety, serialization, ABI stability, and production performance are non-goals.

## Layers

- datastruct is the storage layer: structures that decide how data is stored, laid out, and kept invariant. It must not depend on algorithms.
- algorithms is the upper layer: algorithms and algorithm-specific structures that operate on stored data. It may depend on datastruct. Graph representation and helpers such as union_find are algorithm-layer code.
- Public headers live in include/datastruct/ and include/algorithms/; implementations mirror them in src/.
- One static library, build/libdsa.a, contains both layers.
- Datastruct public symbols and macros use the `ds_` and `DS_` prefixes. Algorithm public symbols and macros use the `dsa_` and `DSA_` prefixes.
- The dependency direction is one-way: algorithms -> datastruct. Datastruct code must not include algorithm headers.

## Admission Criteria

Data structures in the datastruct layer must meet all:

1. Teach a low-level technique not yet covered by the layer, such as pointer manipulation, memory alignment, state machines, balancing rotations, probing, or tombstones.
2. Have direct reference or reuse value.
3. Not be merely an API wrapper or a small variant of an existing structure.

Algorithms in the algorithms layer may be any correct algorithm or algorithm-specific structure. Each addition must be tested, and its public contract and complexity must be documented. Duplicates and thin wrappers need a distinct reason.

The library is open-ended: there is no closed module list and no fixed completion target.

## Starting Direction

Data structures: vector, ring_buffer, list (intrusive), hash_map (separate chaining), open_hash_map (linear probing with tombstones), heap, rbtree, trie.

Algorithms: union_find, graph representation, BFS/DFS, topological sort, cycle detection, Dijkstra, Kruskal.

These are starting points, not limits.

## Layout and Build

- Tests live under tests/datastruct/ and tests/algorithms/.
- Benchmarks live under benchmarks/ and cover both layers.
- Benchmark sources are standalone programs with main(); make benchmarks builds and runs them.
- Supported targets: make lib, make test, make sanitize, make benchmarks, make clean.
- Benchmarks are informational, excluded from make test and make sanitize, and timed in normal optimized builds.
- Strict C23 only; no GNU extensions.

## Lifecycle

- The repository is maintained long term; there is no final archive or feature freeze.
- Every addition must keep make test and make sanitize passing.

## Non-Goals

- Standalone stack or queue modules; stack and queue are usage patterns over storage structures.
- An examples/ layer.
- Allocator abstraction, failure injection, arena, pool, slab, and thread-safe allocators.
- Thread safety, serialization, production performance guarantees, and ABI stability.

## Soft Code Limit

include/datastruct/ plus src/datastruct/ has a soft limit of 6000 lines, excluding tests/ and benchmarks/. The algorithms layer is open-ended. Exceeding the datastruct limit requires cutting or simplifying structures, not extending the architecture.
