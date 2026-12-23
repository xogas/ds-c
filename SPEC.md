# SPEC

## Purpose

ds-c is a long-lived personal C23 library of data structures. It is not production software.

## Layers

- ds is the concrete storage layer: structures that decide how data is stored, laid out, and kept invariant.
- adt is the abstract layer: abstract data structures that define access disciplines over concrete storage.
- Operations intrinsic to a data structure, such as insert, find, erase, push, and pop, live with that data structure.
- Public headers live in `include/ds/` and `include/adt/`; implementations mirror them in `src/`.
- Shared public headers used by both layers live directly under `include/` and are included by bare name, for example `#include "status.h"`.
- One static library, build/libds.a, contains both layers.
- Public symbols and macros in both layers use the `ds_` and `DS_` prefixes.
- The dependency direction is one-way: adt -> ds. ds code must not include adt headers.
- This repository has no algorithms layer. Standalone algorithms belong in separate repositories.

## Admission Criteria

Data structures in the ds layer must meet all:

1. Teach a low-level technique not yet covered by the layer, such as pointer manipulation, memory alignment, state machines, balancing rotations, probing, or tombstones.
2. Have direct reference or reuse value.
3. Not be merely an API wrapper or a small variant of an existing structure.

Abstract data structures in the adt layer must:

1. Define a distinct access discipline over concrete storage.
2. Compose ds containers rather than duplicate their storage implementation.
3. Be tested and document their public contract and complexity.

The library is open-ended: there is no closed module list and no fixed completion target.

## Layout and Build

- Tests live under `tests/ds/` and `tests/adt/`.
- Examples live under `examples/` and cover both layers.
- Example sources are standalone programs with main(); make examples builds and runs them.
- Supported targets: `make lib`, `make test`, `make sanitize`, `make examples`, `make clean`.
- Examples are excluded from make test and make sanitize.
- Strict C23 only; no GNU extensions.

## Lifecycle

- The repository is maintained long term; there is no final archive or feature freeze.
- Every addition must keep make test and make sanitize passing.

## Non-Goals

- Standalone algorithms and an algorithms layer; algorithms belong in separate repositories.
- Allocator abstraction, failure injection, arena, pool, slab, and thread-safe allocators.
- Thread safety, serialization, production performance guarantees, and ABI stability.
