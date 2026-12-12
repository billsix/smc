# third_party — vendored dependencies

- `cegui/` — CEGUI 0.8.7 (github.com/cegui/cegui, tag `v0-8-7`, commit
  `e6c5f755efe499051fd59ad7edf0a6f83c475c5a`, the last 0.8 release; MIT licence:
  `cegui/COPYING`), vendored 2026-12-12 when the game moved off the 0.7.9 it was written
  against. Fedora packaged 0.8.7 up to Fedora 37 and has since retired CEGUI. Built by
  `entrypoint/build.sh cegui` into `/usr/local` at image-build time. A `git archive` of the tag plus the `patches/cegui/` series: CMake 3.5 or
  newer (today's CMake refuses the 2.8 minimum and two OLD policies), the `std::regex`
  matcher (no PCRE1 on Fedora 45; it needs `-std=c++11`, so the patch raises CEGUI's
  `-std=c++03`), and the `.clang-format`.
- `pugixml/` — pugixml 1.16 (github.com/zeux/pugixml, tag `v1.16`, commit
  `c8033ce9d039e7f9d134877c363397b3cfe20816`; MIT licence: `pugixml/LICENSE.md`), vendored
  2026-12-12 so the game's own files (levels, worlds, savegames, preferences, campaigns,
  editor item lists) are read without CEGUI's XML layer. Only `src/`, `LICENSE.md` and
  `readme.txt`, unmodified and byte-identical to the release tarball `pugixml-1.16.tar.gz`
  (sha256 `4cee1ca4aad395170f4c7a07824f3bdd41f28316c6e1e1090a1425b278ec0b4b`); the folder
  name carries no version so a bump changes no paths. Compiled into a static library whose
  include directory is SYSTEM, so its warnings do not count against the `-Werror` gate.

**Re-vendoring.** `make update-cegui CEGUI_REF=v0-8-7` and
`make update-pugixml PUGIXML_REF=v1.16` (host; git and bash) fetch each tree from its upstream
(`tools/update-cegui.sh`, `tools/update-pugixml.sh`, sharing the vendored
`tools/update_dep_common.sh`). CEGUI is a `git archive` of the ref with the `patches/cegui/`
series applied in order. Re-vendoring either current pin leaves `git diff third_party` empty.
Commit a bump as `cegui <ref>` or `pugixml <ref>`; the commit subject is the pin's record.
