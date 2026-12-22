# SPEC

## Purpose

C23 data-structure library for practicing and reusing low-level implementation techniques. It is not a complete data-structure catalog. Production performance, thread safety, serialization, and ABI stability are non-goals.

## Selection Criteria

Implement a structure only when all hold:

1. It teaches a low-level technique not yet covered by the library, such as pointer manipulation, memory alignment, state machines, balancing rotations, probing, or tombstones.
2. It has direct reference or reuse value in later projects.
3. It is not merely an API wrapper or a small variant of an existing structure.

Implement in increasing complexity. Document rejected ideas; do not code them.

A new structure enters implementation only after its API, contract, and acceptance criteria are added to this file.

## Architecture

- No allocator abstraction. Containers call malloc, realloc, and free directly; recoverable failures return ds_status and leave the object unchanged.
- Layered composition is allowed: low-level storage is independent; higher-level structures and algorithms may compose it. Dependencies form a DAG recorded in DESIGN.md.
- Only include/ and src/ form the library. Algorithm code lives in top-level algorithms/ and benchmark code in benchmarks/. Those modules may include the library; the library never includes them.
- stack and queue are usage patterns, not modules: stack is vector push/pop; queue is ring_buffer push/pop.
- Graphs are not library containers. Graph representation and algorithms live in algorithms/ and compose library structures.
- One header and one source per data structure. Tests live in `tests/test_<name>.c`; examples live in `examples/`.
- Standard C23 only; no GNU extensions.

## Target Scope

Low-level data structures:

- vector
- ring_buffer: growable circular buffer
- list: intrusive doubly linked list, Linux list_head style
- hash_map: separate chaining
- open_hash_map: linear probing with tombstones
- heap: binary heap
- rbtree: red-black tree
- trie: uncompressed byte trie

Algorithms (algorithms/):

- union_find helper for Kruskal
- adjacency-list graph representation
- BFS/DFS, topological sort, cycle detection
- Dijkstra
- Kruskal

Benchmarks (benchmarks/):

- chained vs open-addressing hash benchmark

## Exclusions

- Standalone stack or queue modules.
- string, string_view, deque, slist, hash_set, bitset.
- Owning sentinel list; fixed-capacity ring.
- AVL tree; red-black tree is the balanced-search-tree choice.
- Robin Hood probing; linear probing with tombstones is the open-addressing choice.
- Compressed radix tree; the trie is uncompressed.
- ordered_set; use a map when needed.
- Graph container; graph representation and algorithms live in algorithms/.
- union_find and other algorithm-specific helpers as library modules; they live in algorithms/.
- Allocator abstraction, failure injection, arena, pool, slab, thread-safe allocators.
- Thread safety, serialization, production performance guarantees.
- Other graph algorithms, B-tree, LRU cache, bloom filter, consistent hash ring, node pool.

The hash benchmark is informational, not a performance gate.

## Acceptance

- Run make test and make sanitize; run make run when examples change.
- Archive when all documents exist, make test and make sanitize pass, and at least one end-to-end example runs. Tag toy-v1. After archive, accept bug fixes only.
- Track cross-repository status in the external TOTAL_PLAN.md.

## Soft Code Limit

src/ plus include/ has a soft limit of 6000 lines, excluding tests/, examples/, algorithms/, and benchmarks/. Exceeding the limit requires cutting a structure or variant, not extending the architecture.
