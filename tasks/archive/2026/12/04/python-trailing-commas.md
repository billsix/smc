# Python: wrapped calls stack one argument per line (trailing commas)

**Created:** 2026-12-04 (William Emerison Six <billsix@gmail.com>). **Done:**
2026-12-04, overnight batch, branch `overnight-2026-12-04`.

## What was done

The shared Python coding standard says a wrapped call, signature or display stacks its
items one per line, by a trailing comma after the last item
(github.com/billsix/runClaudeInContainer
`tasks/reference/coding-standards/python-coding-standard.md`, "A wrapped call stacks its
arguments one per line"). The shared tool `add_trailing_commas.py` (same repository,
`tasks/reference/`) added the commas, and `ruff format` stacked them.

- **Scope:** the four `tasks/adhoc/modernize/` scripts, the only Python of this
  repository's own (the vendored `third_party/` is left out), at ruff's defaults with
  the sandbox's ruff 0.17.6 (no ruff configuration, no Python format gate).
- **Baseline:** 4 file(s) had drifted from the pinned ruff; commit `9993011` formatted
  them first.
- **Commits:** 2 commas in 1 files, then `ruff format` (`e577055`). A second run of the
  tool added nothing. The format commits are in `.git-blame-ignore-revs`.
- **Gates:** no Python gate exists here; each file's AST is identical before and after
  the three commits (a layout-only change), and `ruff format --check` is clean.
