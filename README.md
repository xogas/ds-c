# dsa-c

C23 library of storage data structures and algorithms for long-term personal use. Layer boundaries and admission criteria are in [SPEC.md](./SPEC.md).

## Build

Requires GCC, make, and ar.

```sh
make lib        # build build/libdsa.a
make test       # run tests (normal build)
make sanitize   # run tests under ASan/UBSan
make benchmarks # build and run benchmark programs
make clean
```

The library has two layers: datastruct manages how data is stored and laid out, and algorithms contains algorithms and algorithm-specific structures that may depend on datastruct. Both layers compile into one static library, build/libdsa.a. Container code uses malloc, realloc, and free directly; there is no allocator abstraction.

## Layout

- include/datastruct/, include/algorithms/: public headers
- src/datastruct/, src/algorithms/: implementations
- tests/datastruct/, tests/algorithms/: behavioral tests
- benchmarks/: benchmarks for both layers
- SPEC.md, DESIGN.md, POSTMORTEM.md, AGENTS.md: project documents

## Documentation

- [SPEC.md](./SPEC.md): layers, admission criteria, layout, lifecycle
- [DESIGN.md](./DESIGN.md): architecture, decisions, C23 usage
- [POSTMORTEM.md](./POSTMORTEM.md): scope-reset retrospective
- [AGENTS.md](./AGENTS.md): project conventions, tests, commits

## License

MIT -- see [LICENSE](./LICENSE) for details.
