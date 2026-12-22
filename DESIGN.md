# DESIGN

## Architecture

- Containers own backing storage; elements are copied bytewise; resources referenced by elements remain caller-owned.
- Storage uses malloc, realloc, and free directly. Failures return ds_status and leave the object unchanged. There is no allocator abstraction.
- Generic containers expose runtime byte APIs; typed handle macros wrap them where defined. The heap is runtime-only.
- The library exports storage structures only. Algorithm code lives in top-level algorithms/ and benchmark code in benchmarks/; they may include the library, and the library never includes them.
- Low-level containers are independent; higher-level structures and algorithms may compose them. Dependencies are acyclic.
- The heap will compose vector when it is reworked.

## Structure Choices

- list: intrusive doubly linked list (Linux list_head style); no owning sentinel list.
- ring_buffer: growable; covers queue; no fixed-capacity variant.
- hash: separate-chaining hash_map and linear-probing open_hash_map with tombstones, plus a comparison benchmark.
- tree: red-black tree; no AVL tree.
- trie: uncompressed byte trie; no compressed radix tree.
- graph: algorithms in algorithms/; no library container.
- algorithm-specific helpers, such as union_find for Kruskal, live in algorithms/ and are not library modules.
- stack and queue: usage patterns, not modules.

## Tradeoffs

- No allocator interface: smaller API and test surface; deterministic allocation-failure injection is lost, so NOMEM paths are not injection-tested.
- Unchosen variants are listed in SPEC.md.

## C23 Usage

- nullptr, bool as a keyword, static_assert, and typeof_unqual in typed-container macros.
- Checked arithmetic from `<stdckdint.h>` (ckd_add, ckd_mul).
- C23 only; GCC strict build; no GNU extensions.

## Build and Tests

- make test runs tests with the normal build.
- make sanitize runs tests with ASan/UBSan.
- make run runs examples.
- Tests use tests/test_common.h; one test file per container.

## Dependencies

    algorithms/ -> vector, list, ring_buffer, heap
    benchmarks/ -> hash_map, open_hash_map
    heap -> vector (when reworked)
