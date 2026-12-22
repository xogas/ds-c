# POSTMORTEM

## Scope Drift

- A small core library grew to 13 containers or variants.
- Near-duplicate implementations accumulated: stack and queue wrappers, list and slist, hash_map and hash_set, ring and deque.
- Domain-specific structures such as string entered a general data-structure library.
- Algorithm-specific helpers such as union_find were treated as datastruct-layer modules.
- Allocator plumbing and failure-injection tests added API and test overhead.
- Progress became catalog completion rather than reusable technique practice.

## Causes

- No frozen SPEC or layer boundary before coding.
- Structure count treated as learning progress.
- Variants treated as first-class structures.
- Documentation and repository templates written after implementation.
- An allocator abstraction introduced for testability, then drove API and test complexity.

## Corrections

- Removed the allocator interface and failure-injection tests.
- Removed string/string_view, deque, slist, hash_set, bitset, standalone stack/queue, fixed ring, and the owning list implementation.
- Removed union_find from the datastruct layer; algorithm-specific helpers belong in the algorithms layer.
- Removed the examples/ layer.
- Kept vector, hash_map, heap.
- Added SPEC, README, DESIGN, and this POSTMORTEM.
- Kept make test and make sanitize as required gates; benchmarks remain informational.

## Lessons

- Write layer boundaries, admission criteria, and quality gates before coding.
- Prefer one strong representative per structure family; add a variant only when it teaches a distinct technique.
- Do not add global abstractions for test convenience.
- Thin wrappers are usage patterns, not modules.
- Graph representation and graph algorithms belong in the algorithms layer.
- Benchmarks are a separate measurement layer for both library layers, not part of the API.
- Let the repository grow as a living library while keeping the layer dependency direction and admission criteria.

## Residual Risks

- Open-ended scope can drift; enforce layer boundaries, admission criteria, and the datastruct soft limit.
- Without an allocator abstraction, NOMEM paths rely on code review.
