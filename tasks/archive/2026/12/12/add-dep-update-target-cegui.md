# Add a vendored-dependency update target for CEGUI (like Craft's)

**Status:** done 2026-12-12 (branch `overnight-2026-12-12`, `3a88a82`)

**Created:** before 2026-12-12, deferred until after the Fedora 45 branch merged;
un-parked by the maintainer's 2026-12-12 go-ahead.

## What was done

- **Source of record, verified:** github.com/cegui/cegui, tag `v0-7-9` (commit
  `44307daff39e5966bb799b303a1a1adec32b3bbf`). A `git archive` of the tag differed from
  the vendored `third_party/cegui-0.7.9/` in exactly four paths: the three files of the
  Fedora 45 `std::regex` change (`cegui/include/CEGUIPCRERegexMatcher.h`,
  `cegui/src/CEGUIPCRERegexMatcher.cpp`, `acinclude.m4`) and smc's `.clang-format`. No
  other toolchain fixes had been made to the tree.
- **`patches/cegui/`**, three patches in `git format-patch` form (`git apply` applies
  them): the `std::regex` matcher, the PCRE configure check, the `.clang-format`.
- **`tools/update-cegui.sh` and `make update-cegui CEGUI_REF=<ref>`**: `vendor_archive`
  from `tools/update_dep_common.sh` (vendored byte-identical from
  github.com/billsix/runClaudeInContainer), with `VENDOR_ROOT=third_party`, then the
  series. The folder keeps the name `cegui-0.7.9` whatever the ref, because a move to
  0.8 is a port, not a re-vendor.
- **Also `make update-pugixml PUGIXML_REF=<ref>`**, since pugixml was vendored the same
  day (`tasks/archive/2026/12/12/smc-cegui-0.8-port.md`, step 1) and the vendoring
  convention gives every source-vendored dependency a target: `src/`, `LICENSE.md` and
  `readme.txt` of the tag, which for `v1.16` match the release tarball byte for byte.
  Its folder was renamed `pugixml-1.16/` → `pugixml/` so a bump changes no paths.
- Both scripts turn off every way git could ask for credentials (`GIT_TERMINAL_PROMPT`,
  `GIT_ASKPASS`, `credential.helper` through `GIT_CONFIG_*`), and both pass shellcheck.
- **Proof:** with the current pins, `make update-cegui CEGUI_REF=v0-7-9` and
  `make update-pugixml PUGIXML_REF=v1.16` leave `git diff third_party` empty with no
  untracked files; with no `*_REF`, each target prints its usage and exits 2.
- Where it is documented: `third_party/README.md` ("Re-vendoring") and `CLAUDE.md`.

## Decisions (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12: work on these six tasks on branch
`overnight-2026-12-12`, "use your discretion for all open questions". The agent's
answers, made under that go-ahead:

1. **Contingent on the 0.8 port.** If the port lands, the vendored 0.7.9 tree is deleted
   and this task is re-scoped to the update target for what stays vendored (pugixml). If
   it does not, the source of record for 0.7.9 is chosen from what can be fetched and
   verified to match the vendored tree (the upstream release tarball, or a git tag),
   recorded with the check that proved it.
2. **Outcome (2026-12-12):** the port did not land (Fedora has no CEGUI to port to;
   `tasks/archive/2026/12/12/smc-cegui-0.8-port.md`), so the 0.7.9 target was built, and
   pugixml got its own target as well.
