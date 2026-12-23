# ds-c

C23 library of concrete and abstract data structures for long-term personal use.

## Build

Requires GCC, make, and ar.

```sh
make lib        # build build/libds.a
make test       # run tests (normal build)
make sanitize   # run tests under ASan/UBSan
make examples   # build and run example programs
make clean
```

The library has two layers:

- ds manages how data is stored and laid out;
- adt defines abstract data structures over concrete storage and may depend on ds.

## License

MIT -- see [LICENSE](./LICENSE) for details.
