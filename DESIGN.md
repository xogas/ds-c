# DESIGN

## Architecture

- The library has two layers. datastruct manages storage, layout, and invariants; algorithms contains algorithms and algorithm-specific structures that may consume datastruct. Only the forward dependency is allowed.
- Public headers live in `include/`; implementations live in `src/`; both layers build into build/libdsa.a.
- Containers own backing storage; elements are copied bytewise; resources referenced by elements remain caller-owned.
- Storage uses malloc, realloc, and free directly. Failures return ds_status and leave the object unchanged. There is no allocator abstraction.
- Generic containers expose runtime byte APIs; typed handle macros wrap them where defined. The heap is runtime-only.
- Low-level containers are independent; higher-level structures and algorithms may compose them. Dependencies are acyclic.
- The heap will compose vector when it is reworked.

## Tradeoffs

- No allocator interface: smaller API and test surface; allocation-failure injection is not part of the test strategy.
- One archive contains both layers; algorithms are not shipped as a separate library.

## C23 Usage

- nullptr, bool as a keyword, static_assert, and typeof_unqual in typed-container macros.
- Checked arithmetic from `<stdckdint.h>` (ckd_add, ckd_mul).
- C23 only; GCC strict build; no GNU extensions.
