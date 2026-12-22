# benchmarks

Benchmarks for the datastruct and algorithms layers. Not part of the library. Scope is in [SPEC.md](../SPEC.md).

Each `.c` file under this directory, or one subdirectory below it, is a standalone benchmark program with `main()`. Build and run them with:

```sh
make benchmarks
```

Benchmarks are informational and excluded from `make test` and `make sanitize`.
