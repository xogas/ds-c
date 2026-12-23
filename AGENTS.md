# ds-c

## Scope

- `SPEC.md` defines the layer boundaries, admission criteria, and build shape. Additions are open-ended within those rules; it is not a closed module list.
- ds is the concrete storage layer and must not depend on adt. adt may depend on ds.
- Public headers live in `include/ds/` and `include/adt/`; implementations mirror them in `src/`. Shared public headers used by both layers live directly under `include/` and are included by bare name, for example `status.h`. The build produces one static library, `build/libds.a`.
- Examples are standalone programs under `examples/`; make examples builds and runs them.

## Project Conventions

- All data-structure public symbols and macros use the `ds_` / `DS_` prefixes. Shared types such as `ds_status` keep their `ds_` names. Internal helpers remain static and unexported.
- Include layer public headers with their layer path, for example `#include "ds/vector.h"`. Include shared public headers by bare name, for example `#include "status.h"`.
- Public APIs report recoverable resource failures with `ds_status`; expected logical outcomes such as empty, found, or inserted use `bool` or output flags. Place output parameters last. A failed operation leaves the object unchanged.
- Library code uses `malloc`, `realloc`, and `free` directly. Do not introduce an allocator abstraction or allocation-failure test hooks.

## Tests

- Place concrete data-structure tests in `tests/ds/test_<container>.c` and abstract data-structure tests in `tests/adt/test_<name>.c`.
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
