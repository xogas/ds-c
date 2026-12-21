# datastruct-c

## Code Style

### Naming

- Use `snake_case` for functions, variables, and types; `UPPER_SNAKE_CASE` for macros and enum constants.
- Prefix public symbols and macros with the library prefix; static helpers use only their module prefix.
- Do not use identifiers starting with `_` or containing `__`.
- Header guards use a unique name derived from the header path.

### Includes

- Include only headers the file uses directly; no unused or transitive includes.
- Each header must be self-contained.
- Use a unique include guard; do not define mutable global state or non-static functions in headers.

### Types

- Use `size_t` for lengths, indices, and capacities; `ptrdiff_t` for pointer differences.
- Use `bool` for truth values and `nullptr` instead of `NULL` or `0` for null pointers.
- Check multiplication and size arithmetic for overflow before allocating; do not rely on wraparound.
- Avoid signed/unsigned mixing and implicit narrowing; keep `-Wconversion` warning-free.

### Functions

- Mark read-only pointer parameters and read-only accessors `const`; do not cast away `const`.
- Place output parameters last; return a status code for recoverable failures.
- Use `static` for internal helpers; keep the exported symbol set minimal.
- Avoid VLA and `alloca`; library code must not call `malloc`/`free` directly, route allocations through a configurable allocator interface.
- Document ownership for every pointer parameter and return value; do not take ownership of caller-provided values unless documented.

### Macros

- Parenthesize macro parameters and the whole macro result.
- Evaluate each macro parameter at most once; prefer `static inline` functions, `enum`, or `constexpr` over macros.
- Wrap multi-statement macros in `do { ... } while (0)`.
- Use a collision-resistant prefix for local variables inside macros.

### Errors

- Use `assert` only for programmer errors and invariants; assert expressions must have no side effects.
- Return a status code for recoverable errors and leave state unchanged on failure.
- Check return values; never ignore a function that may fail.
- Library code must not call `exit` or `abort`.

### Control Flow

- Always use braces for control statements (`if`, `for`, `while`, `switch`).
- Every `switch` must have a `default`; mark intentional fallthrough explicitly.
- Prefer early returns to deep nesting; use `goto` only for a shared cleanup path, if at all.

### Portability

- Do not use GNU extensions; code must compile with `-std=c23 -pedantic-errors`.
- Do not type-pun through pointer casts; use `memcpy` for byte-wise access and respect alignment and aliasing.
- Avoid undefined behavior: signed overflow, out-of-range shifts, null pointer arithmetic, and unspecified evaluation order.
- Do not depend on struct padding or byte order for serialization.

### Comments

- Explain what and why, not how.
- Public functions get a one-line contract in the header covering behavior, parameter constraints, return value, and ownership; do not repeat it in the implementation.
- No comments that restate code; no commented-out dead code.
- Comment lines must not exceed 80 columns.

## Tests

- Cover basic public API behavior and empty, single-element, capacity, and overflow boundaries for each container.
- For each public operation that can allocate, test allocation failure and verify the documented failure status, unchanged length, capacity, contents, and ownership, and no leaks.
- Group related assertions into a TEST function by behavior or scenario; do not create a separate function for every assertion or boundary.
- Prefer tests through public headers and APIs. A few white-box tests are allowed, but tests of test helpers are not required.
- Place required container tests in `tests/test_<container>.c`.
- Use the existing `tests/test_common.h` harness (`TEST`, `CHECK`, `RUN_TEST`, `TEST_SUMMARY`); do not introduce an external test framework.
- Required checks for a completed change: `make test` (runs normal and sanitizer builds).

## Commits

- English Conventional Commits: `type: subject`; types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
- GPG-sign every commit (`git commit -S`).
- Subject is imperative, starts lowercase, has no trailing period, and is at most 72 characters.
- No body: the message is the subject line only.
- One logical change per commit.
- Stage files explicitly (no `git add -A`) and check `git diff --cached` before committing.
- Do not push, tag, amend pushed commits, or force-push.
