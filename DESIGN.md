# DESIGN

## Architecture

- The library has two data-structure layers. ds manages storage, layout, and invariants; adt defines abstract data structures over concrete storage. Only the forward dependency adt -> ds is allowed. Algorithms are not part of this repository.
- Operations intrinsic to a data structure, such as insert, find, erase, push, and pop, are implemented with that data structure.
- Public headers live in `include/`; implementations live in `src/`; both layers build into build/libds.a.
- Resources referenced by elements remain caller-owned.
- Storage uses malloc, realloc, and free directly. Failures return ds_status and leave the object unchanged. There is no allocator abstraction.
- Generic containers expose runtime byte APIs; typed handle macros wrap them where defined.
- Inline node layouts are computed by shared internal helpers that use checked arithmetic and align each key and value section up to alignof(max_align_t).
- Abstract data structures compose concrete containers rather than duplicating storage; dependencies are acyclic.

## Tradeoffs

- No allocator interface: smaller API and test surface; allocation-failure injection is not part of the test strategy.
- One archive contains both data layers. There is no separate algorithms layer or algorithm archive.

## C23 Usage

- nullptr, bool as a keyword, alignas, alignof, static_assert, and typeof_unqual in typed-container macros.
- Checked arithmetic from `<stdckdint.h>` (ckd_add, ckd_mul).
- C23 only; GCC strict build; no GNU extensions.
