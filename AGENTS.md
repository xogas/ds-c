# datastruct-c

## Comments

- Explain what and why, not how.
- Public functions get a one-line contract in the header covering behavior, parameter constraints, return value, and ownership; do not repeat it in the implementation.
- No comments that restate code; no commented-out dead code.
- Comment lines must not exceed 80 columns.

## Commits

- English Conventional Commits: `type: subject`; types are `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`, `revert`.
- GPG-sign every commit (`git commit -S`).
- Subject is imperative, starts lowercase, has no trailing period, and is at most 72 characters.
- No body: the message is the subject line only.
- One logical change per commit.
- Stage files explicitly (no `git add -A`) and check `git diff --cached` before committing.
- Do not push, tag, amend pushed commits, or force-push.
