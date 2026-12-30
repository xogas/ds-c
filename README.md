# ds-c

A learning project for understanding data structures clearly in C23.

- Keep each data structure readable: clear implementation, documentation in comments, and focused tests.
- Generalization (type erasure, macro-generated containers, allocator/ABI work) is out of scope.
- To keep implementations and explanations clear, element containers use `int32_t` elements from `<stdint.h>`; the bitset uses `uint32_t` words, the trie maps byte-string keys to `int32_t` values, and the graph uses `size_t` vertex ids with `int32_t` weights.

## Conventions

- Containers are not thread-safe.
- Operations returning `enum ds_status` return `DS_OK`, `DS_ERR_NOMEM`, or `DS_ERR_OVERFLOW`; a failed operation leaves the container unchanged.
- Containers allocate with `malloc`/`realloc`/`free` directly and own their backing storage or nodes.
- Public struct fields are for inspection only; modifying them directly breaks the invariants.

## Build and test

- `make test` builds and runs the tests.
- `make sanitize` runs tests with AddressSanitizer and UndefinedBehaviorSanitizer.
- `make examples` builds and runs the examples.

## License

MIT -- see [LICENSE](./LICENSE) for details.
