# ds-c

A learning project for understanding data structures clearly in C23.

- Keep each data structure readable: clear implementation, documentation in comments, and focused tests.
- Generalization (type erasure, macro-generated containers, allocator/ABI work) is out of scope.
- To keep implementations and explanations clear, concrete data structures use `int32_t` elements from `<stdint.h>`.

## Build and test

- `make test` builds and runs the tests.
- `make sanitize` runs tests with AddressSanitizer and UndefinedBehaviorSanitizer.
- `make examples` builds and runs the examples.

## License

MIT -- see [LICENSE](./LICENSE) for details.
