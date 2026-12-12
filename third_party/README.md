# third_party — vendored dependencies

- `cegui-0.7.9/` — Crazy Eddie's GUI System 0.7.9, the GUI toolkit the game was written against
  (`CEGUI-OPENGL >= 0.7.2`). Source of github.com/cegui/cegui at tag `v0-7-9` (MIT licence:
  `cegui-0.7.9/COPYING`), vendored 2026-09-23 because no current distribution packages the 0.7
  API (Fedora shipped the incompatible 0.8.7 until Fedora 37 and has since retired CEGUI
  altogether). Everything as tagged (`Samples/` is referenced by
  `configure.ac`, so it stays even though the samples are not built). Built by
  `entrypoint/build.sh cegui` into `/usr/local` at image-build time. **It is not pristine:** for
  Fedora 45, which removed PCRE1, its regex matcher was reimplemented with `std::regex`
  (`cegui/src/CEGUIPCRERegexMatcher.cpp`, `cegui/include/CEGUIPCRERegexMatcher.h`, and the
  `CEGUI_CHECK_PCRE` macro in `acinclude.m4`). `tasks/add-dep-update-target-cegui.md` turns that
  into a re-applicable patch series.
- `pugixml-1.16/` — pugixml 1.16 (github.com/zeux/pugixml, tag `v1.16`, commit
  `c8033ce9d039e7f9d134877c363397b3cfe20816`; MIT licence: `pugixml-1.16/LICENSE.md`), vendored
  2026-12-12 so the game's own files (levels, worlds, savegames, preferences, campaigns,
  editor item lists) are read without CEGUI's XML layer. Only `src/`, `LICENSE.md` and
  `readme.txt` of the release tarball `pugixml-1.16.tar.gz` (sha256
  `4cee1ca4aad395170f4c7a07824f3bdd41f28316c6e1e1090a1425b278ec0b4b`), unmodified;
  `pugixml.cpp` is compiled into the `smc` target as a system include, so its warnings do not
  count against the `-Werror` gate.
