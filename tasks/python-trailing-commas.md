# Python: wrapped calls stack one argument per line (trailing commas)

**Status:** in progress (overnight batch, 2026-12-04)

**Priority:** 3

**Difficulty:** 2

**Created:** 2026-12-04 (William Emerison Six <billsix@gmail.com>)

## BLUF

The shared Python coding standard says a wrapped call, signature or display stacks its
items one per line, by a trailing comma after the last item
(github.com/billsix/runClaudeInContainer `tasks/reference/python-coding-standard.md`, "A
wrapped call stacks its arguments one per line"). Add those commas with the shared tool
`add_trailing_commas.py` (same repository, `tasks/reference/`), then `ruff format`. Done
means a second run of the tool adds nothing and the gates pass.

## Scope

the four `tasks/adhoc/modernize/` scripts, the only Python of this repository's own (the
vendored `third_party/` is left out), at ruff's defaults with the sandbox's ruff 0.17.6
(no ruff configuration, no Python format gate).

## Progress

- [x] `ruff format` on the 4 file(s) that had drifted from the pinned ruff (commit
  `9993011`).
- [x] The tool added 2 commas in 1 files (this commit).
- [ ] `ruff format`, then the gates.
