# dsa-c

C23 library of storage data structures and algorithms for long-term personal use.

## Build

Requires GCC, make, and ar.

```sh
make lib        # build build/libdsa.a
make test       # run tests (normal build)
make sanitize   # run tests under ASan/UBSan
make benchmarks # build and run benchmark programs
make examples   # build and run example programs
make clean
```

The library has two layers:

- datastruct manages how data is stored and laid out;
- algorithms contains algorithms and algorithm-specific structures that may depend on datastruct.

## License

MIT -- see [LICENSE](./LICENSE) for details.
