# dsa-c

## Scope

- `SPEC.md` defines the layer boundaries, admission criteria, and build shape. Additions are open-ended within those rules; it is not a closed module list.
- datastruct is the storage layer and must not depend on algorithms. algorithms may depend on datastruct.
- Public headers live in include/datastruct/ and include/algorithms/; implementations mirror them in src/. The build produces one static library, build/libdsa.a.
- Benchmarks are standalone programs under benchmarks/; make benchmarks builds and runs them. Prefer composition over duplicated storage when the layers allow it.
- Examples are standalone programs under examples/; make examples builds and runs them.

## Project Conventions

- Datastruct public symbols and macros use the `ds_` / `DS_` prefixes; algorithm public symbols and macros use the `dsa_` / `DSA_` prefixes. Shared types such as `ds_status` keep their datastruct names. Internal helpers remain static and unexported.
- Include public headers with their layer path, for example `#include "datastruct/vector.h"`.
- Public APIs report recoverable failures with `ds_status`; place output parameters last. A failed operation leaves the object unchanged.
- Library code uses `malloc`, `realloc`, and `free` directly. Do not introduce an allocator abstraction or allocation-failure test hooks.

## Tests

- Place data-structure tests in `tests/datastruct/test_<container>.c` and algorithm tests in `tests/algorithms/test_<name>.c`.
- Use the existing `tests/test_common.h` harness (`TEST`, `CHECK`, `RUN_TEST`, `TEST_SUMMARY`).
- Required checks for a completed change: `make test` and `make sanitize`.

## Commits

- English Conventional Commits: `type: subject`; types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
- GPG-sign every commit (`git commit -S`).
- Subject is imperative, starts lowercase, has no trailing period, and is at most 72 characters.
- No body: the message is the subject line only.
- One logical change per commit.
- Stage files explicitly (no `git add -A`) and check `git diff --cached` before committing.
- Do not push, tag, amend pushed commits, or force-push.
