# datastruct-c

## Scope

- `SPEC.md` is the only authoritative source of scope. Do not add data structures, APIs, or variants that are not listed there.
- Unimplemented variants belong in documentation, not code.
- Prefer composition over duplicated storage when SPEC allows it.
- include/ and src/ are the library; algorithm code lives in algorithms/ and benchmarks live in benchmarks/.

## Project Conventions

- Prefix public symbols and macros with `ds_`; internal helpers remain static and unexported.
- Public APIs report recoverable failures with `ds_status`; place output parameters last. A failed operation leaves the object unchanged.
- Library code uses `malloc`, `realloc`, and `free` directly. Do not introduce an allocator abstraction or allocation-failure test hooks.

## Tests

- Place required container tests in `tests/test_<container>.c`.
- Use the existing `tests/test_common.h` harness (`TEST`, `CHECK`, `RUN_TEST`, `TEST_SUMMARY`); do not introduce an external test framework.
- Required checks for a completed change: `make test` and `make sanitize`; run `make run` when examples change.

## Commits

- English Conventional Commits: `type: subject`; types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
- GPG-sign every commit (`git commit -S`).
- Subject is imperative, starts lowercase, has no trailing period, and is at most 72 characters.
- No body: the message is the subject line only.
- One logical change per commit.
- Stage files explicitly (no `git add -A`) and check `git diff --cached` before committing.
- Do not push, tag, amend pushed commits, or force-push.
