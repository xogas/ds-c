# ds-c

## Scope

- Keep each data structure readable: clear implementation, documentation in comments, and focused tests.
- Avoid general-purpose library machinery (type erasure, macro-generated containers, allocator/ABI work) unless explicitly requested.

## Build and test

- `make test` builds and runs the tests.
- `make sanitize` runs tests with AddressSanitizer and UndefinedBehaviorSanitizer.
- `make examples` builds and runs the examples.
- Keep the strict C23 build (`-std=c23 -pedantic-errors`) clean.

## Commits

- English Conventional Commits: `type: subject`; types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
- GPG-sign every commit (`git commit -S`).
- Subject is imperative, starts lowercase, has no trailing period, and is at most 72 characters.
- No body: the message is the subject line only.
- One logical change per commit.
- Stage files explicitly (no `git add -A`) and check `git diff --cached` before committing.
- Do not push, tag, amend pushed commits, or force-push.
