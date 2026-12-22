# POSTMORTEM

## Scope Drift

- A small core library grew to 13 containers or variants.
- Near-duplicate implementations accumulated: stack and queue wrappers, list and slist, hash_map and hash_set, ring and deque.
- Domain-specific structures such as string entered a general data-structure library.
- Algorithm-specific helpers such as union_find were treated as library modules.
- Allocator plumbing and failure-injection tests added API and test overhead.
- Progress became catalog completion rather than reusable technique practice.

## Causes

- No frozen SPEC or stop line before coding.
- Structure count treated as learning progress.
- Variants treated as first-class structures.
- Documentation and repository templates written after implementation.
- An allocator abstraction introduced for testability, then drove API and test complexity.

## Corrections

- Removed the allocator interface and failure-injection tests.
- Removed string/string_view, deque, slist, hash_set, bitset, standalone stack/queue, fixed ring, and the owning list implementation.
- Removed union_find from the library; it belongs in algorithms/ as a Kruskal helper.
- Kept vector, hash_map, heap.
- Added SPEC, README, DESIGN, and this POSTMORTEM.
- Split Makefile targets into make test, make sanitize, and make run.
- New structures must pass the SPEC selection criteria and be added to SPEC before implementation.

## Lessons

- Write SPEC, stop line, and code limit first.
- Keep one representative per structure family; document variants instead of implementing them.
- Do not add global abstractions for test convenience.
- Thin wrappers are documented usage, not modules.
- Graph algorithms consume library structures; they do not justify a generic graph container.
- Library scope is storage structures only; algorithms and their helpers live in algorithms/.

## Residual Risks

- The remaining target scope is still non-trivial; enforce the SPEC gate and soft code limit.
- Without an allocator abstraction, NOMEM paths rely on code review.
