# smc — Secret Maryo Chronicles, history reassembled

This repository is the maintainer's reconstruction of Secret Maryo Chronicles' history:
one linear `master` from the 2006 `0.98 Beta 1` release to the last GitHub commit in
2014\. **The history's provenance is the whole point of the repo — read
`tasks/reference/history-provenance.md` before touching it.** In short: 12 release
commits (from Debian's orig tarballs and two Wayback-recovered SourceForge archives,
dated by SourceForge's release dates, tagged `v<version>`), then the 211 commits of
github.com/FluXy/SMC grafted onto `v1.9` (pristine SHAs at tag
`import/github-fluxy-master`, remote `github-fluxy`).

- The game itself is under `smc/` (CMake, `smc/CMakeLists.txt`, since 2026-11-07;
  `smc/docs/` has the upstream build notes, which still describe the original autotools
  build); `drafts/` are the author's 2010 design drafts.
- **Building and running:** the container-per-project template (`Dockerfile`,
  `Makefile`, `entrypoint/`). `make image` builds a Fedora 45 image that compiles the
  vendored CEGUI 0.8.7 (`third_party/cegui`, patched by `patches/cegui/`) and the game
  into `/usr/local` at image-build time; `make run` runs `/usr/local/bin/smc` on the
  host display; `make shell` bind-mounts the checkout over `/smc` (`build.sh game`
  rebuilds from the mount, `run.sh` runs it). The game is **ported to SDL 2** (the 1.2 →
  2 mapping and every other change a 2026 toolchain forced:
  `tasks/reference/building-2010-era-smc-today.md` — read it before touching `video/`,
  `input/` or the build). Verification is the nested `make image` plus the headless
  smoke run `tools/smoke_headless.sh` (`make shell-exec SCRIPT=tools/smoke_headless.sh`;
  hard-kill + `ps` audit — never leave a GUI process behind).
- **Understanding the code:** the verified source reference set is
  `tasks/reference/smc/` (`README.md` is the map — a live/dead ledger plus six
  cross-cutting docs and ten subsystem docs). Read it before working on a subsystem; it
  holds what owns what, the type-tag dispatch, and the known bugs. The three ideas it
  opens with: identity is a runtime `m_type` tag (not the C++ type), there are 24
  hand-ordered global singletons, and there are zero `override` keywords. (The last two
  describe the pre-modernization code; the `modernize-cpp-3` branch replaced the
  singletons with a `cApplication` that owns them — now through a `cOwned<T>` wrapper
  destroyed in reverse declaration order, after the 2026-10-15 coding-standard pass —
  and added `override` throughout — see `tasks/reference/refactoring-to-modern-cpp.md`.)
- **`smc/src` is clang-format google style**, one argument per line when a call or
  declaration does not fit (`smc/.clang-format`; `make format` maintains it).
  `third_party/` is never formatted (each vendored tree, `cegui/` and `pugixml/`, has a
  `.clang-format` holding `DisableFormat: true`; `make update-cegui CEGUI_REF=` and
  `make update-pugixml PUGIXML_REF=` re-vendor them, `third_party/README.md`). The
  whole-tree reformat commit is listed in `.git-blame-ignore-revs`, so run
  `git config blame.ignoreRevsFile .git-blame-ignore-revs` once per clone and
  `git blame` skips it to the real author (GitHub does this automatically). The C++
  modernization is DONE on the `modernize-cpp-3` branch (umbrella archived at
  `tasks/archive/2026/09/24/smc-modernize-cpp.md`; worked example in
  `tasks/reference/refactoring-to-modern-cpp.md`); its deferred pieces (steps 7 to 9)
  were done or measured and closed on 2026-12-12:
  `tasks/archive/2026/12/12/smc-modernize-step-{7-enums-dispatch,8-strings-input,9-dedup-cegui}.md`.
- **The build is a `-Werror` warning gate (2026-10-18), green under gcc AND clang.**
  `smc/CMakeLists.txt` sets the raised fleet set on the `smc` target
  (`-Wall -Wextra -Wpedantic -Wshadow -Wvla -Wformat=2 -Wsign-conversion`,
  `-Wno-unused-parameter`) plus `-Werror` (option `SMC_WERROR`, default ON). A warning
  you introduce fails the build — fix it at the source. Third-party (SDL, CEGUI, the
  vendored pugixml) come in through imported or SYSTEM include directories, which CMake
  passes as `-isystem`, so their warnings don't count. The default build type is
  RelWithDebInfo **without `-DNDEBUG`** (`-O2 -g`, asserts live, as the game was always
  built). `entrypoint/build.sh game` builds out of tree in `/opt/smc-build`; the other
  compiler's gate is `tools/compiler_gate.sh` (`CXX=g++|clang++`). **Iterate fast with
  one long-lived container** instead of a `podman run` per build:
  `podman run -d --name smcdev --cgroups=disabled --entrypoint /bin/bash -v "$PWD":/smc/:Z smc -c 'sleep infinity'`,
  then `podman exec smcdev bash -c 'cd /opt/smc-build && ninja -k 0'`, which is an
  incremental rebuild (about 16 s for a full rebuild; `-k 0` lists every error);
  `podman rm -f smcdev` when done. `-Woverloaded-virtual` is on with 15 reasoned
  per-site suppressions for the hierarchy's deliberate virtual-narrowing (gcc attributes
  the warning to the base method, clang to the derived, so both are wrapped). The four
  gate sweeps are archived under `tasks/archive/2026/10/18/` (warning gate, const,
  sign-conversion, overloaded-virtual).
- **The C++ style is the shared cross-project standard**
  (`github.com/billsix/runClaudeInContainer:tasks/reference/coding-standards/cpp-coding-standard.md`,
  mirrored from runClaudeInContainer). A follow-up pass applied it to smc
  (`tasks/archive/2026/10/15/smc-apply-cpp-coding-standard.md`): ownership now goes
  through the manager APIs (`Add(std::unique_ptr<T>)` returning a borrowed `T*`),
  always-present non-polymorphic subobjects are value members rather than `unique_ptr`,
  and the global singletons are owned by `cApplication` through a `cOwned<T>` wrapper
  and destroyed in reverse declaration order (so the teardown needs no ordering code;
  the CEGUI system dies in `~cVideo`). A third pass (2026-11-07) made each manager's
  storage a private `Owning_Vector<T>` (`core/owning_vector.h`; iterate `Objects()`),
  named the survivors for their invariant (`cSprite_Store`, `cTexture_Cache`,
  `cSound_Cache`), and made the sprite pointers that can outlive their target
  `cSprite_Handle`s (`core/sprite_handle.h`; `nullptr` once freed) — store a
  `cSprite_Handle`, not a `cSprite*`, for any new member that points at another sprite.
  **Error strategy:** exceptions appear only around startup and the CEGUI boundary;
  everywhere else a function reports failure with a `nullptr` or `bool` return, so don't
  add exception machinery to the game loop or object code. The migration method (both
  passes) is
  `github.com/billsix/runClaudeInContainer:tasks/reference/cpp-ownership-migration.md`.
- **Do not rewrite `master` casually** — but note it *will* be rewritten once more if
  the six missing SourceForge releases (or the CVS) turn up:
  `tasks/smc-history-import.md`.
- Layout follows the maintainer's conventions: `tasks/` (task docs), `tasks/reference/`
  (durable knowledge), `tasks/adhoc/` (the one-shot import scripts, kept as the record
  of how `master` was made — relative paths, driven by `SMC_WORK`).
- Commits are the maintainer's (signed, made on the host); the imported history commits
  were made unsigned by the agent as the reconstruction itself.
