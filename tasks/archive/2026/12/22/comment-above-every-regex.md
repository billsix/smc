# A comment above every regular expression

**Completed:** 2026-12-22, on branch `regex-comments-2026-12-22` (William Emerison Six
<billsix@gmail.com>, 2026-12-22: approved the fan-out,
`tasks/archive/2026/12/22/comment-above-every-regex-fan-out.md` in
github.com/billsix/runClaudeInContainer).

## What was done

Every regular expression in this repository's own code got a plain-words comment above
it, per "A regular expression gets a comment above it" in
github.com/billsix/runClaudeInContainer `tasks/reference/code-style-conventions.md`.
`tasks/adhoc/comment-above-every-regex/discover.sh` (the fan-out's discovery script,
plus `--extended-regexp` and the C, JavaScript and Emacs Lisp idioms) listed 32 sites in
`data/regex-sites.txt`; 21 comments were added. The script and its list were removed
when this task was archived; they are in the work commit.

- `Makefile`: the `help` target's `grep --extended-regexp` (which lists each target with
  a `## description` comment) got its comment above `.PHONY: help`, outside the recipe.
- `tools/compiler_gate.sh` and `tools/smoke_headless.sh`, and the kept import and sweep
  records under `tasks/adhoc/` (`history-import/sf_versions.sh` and its embedded Python,
  `modernize/`, `smc-const-double-const-sweep/`, `smc-const-sweep-and-warning-gate/`,
  `smc-sign-conversion-sweep/`), got comments. In `modernize/debug_doublefree.sh` the
  comment went above the whole `gdb` command, since its `grep -vE` sits on a
  continuation line.
- Already commented: `IMPL`, `DECL` (`fix_copy_clone.py`), `RET` (`fix_copy_returns.py`)
  and `LOOP` (`fix_objects_loops.py`).
- Not commented (false positives): `std::regex` named in prose comments of
  `entrypoint/01-install-base.sh`, `entrypoint/build.sh` and `tools/update-cegui.sh`,
  and `grep -E` in two logged `configure` outputs under
  `tasks/adhoc/smc-const-sweep-and-warning-gate/data/`.
- `tools/update_dep_common.sh` was left as is: a shared vendored copy, identical to the
  canonical in github.com/billsix/runClaudeInContainer `tasks/reference/`, whose pattern
  is a parameter described above the function.
- Excluded beyond the fan-out's standing exclusions: `third_party/` and `patches/cegui/`
  (third-party, never formatted). `src/` has no regular expressions, so no follow-up
  task was needed.
- This repository's `CLAUDE.md` says commits are the maintainer's; these three were made
  unsigned under the maintainer's go-ahead for the fan-out batch.

## Verification

`make help` still prints the target list. `bash -n` passes on every changed shell
script, and shellcheck reports the same findings on each as on `master`; the embedded
Python in `sf_versions.sh` parses. `python3 -m py_compile` and `ruff format --check`
pass on the two changed Python scripts.
