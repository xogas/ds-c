# datastruct-c

C23 data-structure library for practicing and reusing low-level implementation techniques. Scope, selection criteria, and exclusions are in [SPEC.md](./SPEC.md).

## Build

Requires GCC and make.

```sh
make test      # run tests (normal build)
make sanitize  # run tests under ASan/UBSan
make run       # run examples
make lib       # build build/libds-c.a
make clean
```

Containers use malloc, realloc, and free directly; there is no allocator abstraction.

## Layout

- include/ds-c/: public headers
- src/: implementations
- tests/: behavioral tests
- examples/: executable examples
- SPEC.md, DESIGN.md, POSTMORTEM.md, AGENTS.md: project documents

## Documentation

- [SPEC.md](./SPEC.md): scope, selection criteria, acceptance
- [DESIGN.md](./DESIGN.md): architecture, decisions, C23 usage
- [POSTMORTEM.md](./POSTMORTEM.md): scope-reset retrospective
- [AGENTS.md](./AGENTS.md): project conventions, tests, commits

## License

MIT -- see [LICENSE](./LICENSE) for details.
