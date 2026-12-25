# ds-c

C23 library of concrete and abstract data structures for long-term personal use.

## Build

Requires GCC, make, and ar.

```sh
make lib        # build the release build/libds.a
make test       # run tests in debug (-O0) and release (-O2 -DNDEBUG) builds
make sanitize   # run tests under ASan/UBSan (-O1)
make examples   # build and run example programs
make clean
```

Pass `CI=1` to promote warnings to errors in every configuration.
Format C sources with `clang-format` 23 or later using the repository `.clang-format`.

The library has two layers:

- ds manages how data is stored and laid out;
- adt defines abstract data structures over concrete storage and may depend on ds.

## License

MIT -- see [LICENSE](./LICENSE) for details.
