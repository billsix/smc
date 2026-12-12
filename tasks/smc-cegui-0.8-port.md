# Port smc from vendored CEGUI 0.7.9 to CEGUI 0.8.7

**Status:** step 1 done 2026-12-12 (branch `overnight-2026-12-12`); the widget port is
in progress: the maintainer chose to vendor CEGUI 0.8.7, since Fedora no longer packages
CEGUI at all (see "Decision on the target").

**Priority:** 8

**Difficulty:** 8

## BLUF

If smc ever leaves the vendored CEGUI 0.7.9, the only released target is **CEGUI 0.8.7**
(2016-04-28, the last upstream release; Fedora packaged it as `cegui-devel` up to Fedora
37 and has since retired it, see "Progress"). 0.8 breaks the 0.7 API, so this is a port:
headers, renderer bootstrap, imagesets, widgets, the editor, and the XML classes the
game uses for its own files. Done = smc builds against Fedora's `cegui-devel` 0.8.7,
`third_party/cegui-0.7.9/` and its `std::regex` patch are deleted (0.8 ships a native
`StdRegexMatcher`), menus and editor are play-tested, and the smoke run is green.

## Context

- Decision record: `tasks/archive/2026/11/07/smc-vendor-newer-dependencies.md` (the
  options and research). The 0.7.9 path being kept: `make update-cegui` (reproducible
  re-vendor + `patches/cegui/`; record
  `tasks/archive/2026/12/12/add-dep-update-target-cegui.md`).
- Scale: about 350 `CEGUI::Editbox`, 200 `Combobox`, 176 `WindowManager`, 210
  `XMLAttributes`, and 78 `XMLSerializer` references in `smc/src`.
  `tasks/reference/smc/editors.md` lists 0.7-only calls.
- Precedents to mine: RPM Fusion's `smc-1.9-cegui-0.8.patch` (2014) and **TSC** (The
  Secret Chronicles of Dr. M, SMC's GPLv3 successor), which runs on CEGUI 0.8 with a
  CMake build. The CMake port (`tasks/archive/2026/11/07/smc-port-build-to-cmake.md`,
  done 2026-11-07) landed first, so this port changes only one build system.

## Step 1 — the game's XML I/O (decided here, 2026-11-07)

The game reads and writes its own files (levels, worlds, savegames, preferences,
campaigns, powerups) through **CEGUI's XML classes** (`XMLParser`, `XMLHandler`,
`XMLAttributes`, `XMLSerializer`), which also change in 0.8. ISO C++ has no XML parser,
so no `std::` swap is possible. The options weighed (originally in
`tasks/archive/2026/11/07/smc-replace-libraries-with-std.md`):

- (a) leave it on CEGUI's XML layer (expat underneath) and port it along with everything
  else;
- (b) **move the game's file I/O off CEGUI onto pugixml or tinyxml2** (small,
  permissively licensed, easy to vendor), so level/save parsing stops depending on the
  GUI library;
- (c) only switch CEGUI's own parser module to the bundled RapidXML (removes the
  `expat-devel` build dependency; changes no game code).

**Decision (William Emerison Six <billsix@gmail.com>, 2026-11-07): hold off. When this
port goes ahead, do (b) as its first step.** That separates the file-format work, which
needs save/load round-trip checks, from the widget port. It also shrinks the 0.8 diff to
GUI code only.

## Plan (when un-parked)

1. XML I/O → pugixml (or tinyxml2; pick by API fit), with a save/load round-trip test
   over the shipped levels and worlds.
2. Build a 0.7→0.8 API map from TSC's history + the RPM Fusion patch.
3. Scaffold step-tasks: headers/bootstrap → imagesets/ImageManager → widgets/menus →
   editor → delete `third_party/` and the regex patch, and switch the build to
   `cegui-devel`.

## Decisions (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12: work on these six tasks on branch
`overnight-2026-12-12`, "use your discretion for all open questions". The agent's
answers, made under that go-ahead:

- **Un-parked** by the go-ahead above. Step 1 is the 2026-11-07 decision: the game's XML
  file I/O moves to **pugixml** (chosen for its DOM API, which maps onto the current
  attribute reads), vendored under `third_party/` with its licence and a save/load
  round-trip test over every shipped level, world and campaign.
- The widget port follows against Fedora's `cegui-devel` 0.8.7. If it cannot be finished
  and verified in this run, only the completed steps are committed,
  `third_party/cegui-0.7.9/` stays, and the stopping point is written here.

## Progress (2026-12-12)

- **Step 1, done:** the game's XML file I/O is off CEGUI. pugixml 1.16 is vendored in
  `third_party/pugixml/` (`7a6c70d`, then named `pugixml-1.16/`), and
  `smc/src/core/xml.{h,cpp}` reproduce the three CEGUI classes the game used
  (`cXml_Attributes`, `cXml_Handler` + `Parse_Xml_File`, `cXml_Serializer`) with CEGUI's
  method names, conversions and output bytes; the game moved over in `a47b038`. pugixml
  won over tinyxml2 for the reason recorded on 2026-11-07 (its DOM maps onto the
  attribute reads). The fake CEGUI system that `main.cpp` started only so the
  preferences could be parsed, and the Xerces schema directory, are gone. The schema
  `.xsd` files stay in `data/schema/` as documentation; nothing ever validated against
  them (CEGUI's expat parser ignores schemas).
- **Proof:** `tasks/adhoc/smc-cegui-0.8-port/run_xml_parity.sh` (builds `xml_parity.cpp`
  against both layers in the smc container) over all 144 shipped levels, worlds,
  campaigns and editor lists: 550,111 elements and 889,796 attributes, identical element
  events, identical integer, float (bit for bit) and bool conversions, identical float
  text, byte-identical serializer output, and a clean write-then-read round trip. No
  shipped file has a newline in an attribute (both serializers write one as the two
  characters `\n`, a lossy round trip kept as it was).
- **A bug fixed on the way:** CEGUI 0.7.9's `String(const std::string&)` takes each byte
  as a Latin-1 code point, so the old `Write_Property` double-encoded every non-ASCII
  `std::string` value it saved (a level's author, for one), one more layer of mojibake
  per save. `cXml_Serializer` writes the UTF-8 bytes unchanged. One shipped value is
  non-ASCII (`data/levels/space.smclvl`, `lvl_author`); the parity harness feeds CEGUI
  correctly decoded text, so the byte comparison is of like with like.
- **Play-test owed (maintainer):** save and reload a level in the editor (one with a
  non-ASCII author or description shows the fix), a savegame, the preferences (change
  one, quit, restart), a campaign.
- **Stopped before step 2, on a finding:** Fedora retired its `cegui` package. The last
  branch on src.fedoraproject.org/rpms/cegui is `f37` (0.8.7); rawhide holds only a
  `dead.package` ("CEGUI is no longer maintained upstream and there are no packages left
  in Fedora using it"); `dnf repoquery 'cegui*'` in the Fedora 45 image finds nothing
  (rawhide has only `cegui06` 0.6.2). The plan's end state ("builds against Fedora's
  `cegui-devel`, `third_party/cegui-0.7.9/` deleted") cannot happen. Porting would mean
  vendoring 0.8.7 in place of 0.7.9: the same maintenance burden for a library that is
  just as dead upstream, plus the GUI data files (layouts, imageset, looknfeel, scheme,
  fonts) converted to 0.8's formats, about 2,500 `CEGUI::` uses in 73 files, and every
  menu and editor screen play-tested. Not started.

- **Step 2, the port (after decision (a), below):** CEGUI 0.8.7 vendored at
  `third_party/cegui/` (`6b68b86`; `patches/cegui/`: CMake 3.5 minimum and target probes,
  the regex matcher on `std::regex` since 0.8.7 has no `StdRegexMatcher` either, a
  `.clang-format`). `entrypoint/build.sh cegui` is a CMake build with every module the
  game does not use named OFF; CEGUI's CMake puts the libraries in `/usr/local/lib64`
  whenever that directory exists (it ignores `CMAKE_INSTALL_LIBDIR`), so `build.sh`
  registers `lib64` with `ld.so`. `glm-devel` joined the image (the OpenGL renderer
  needs GLM). The game links `CEGUI-0-OPENGL`; no Null renderer.
  - **Code**, in three passes: `port_includes.py` (every 0.7 CEGUI include becomes
    `CEGUI/CEGUI.h`; the OpenGL renderer header is included first, only in `video.cpp`
    and `editor.cpp`, because it pulls in `GL/glew.h`), then `port_api.py` (the renames
    with no judgment: `Rectf`/`Sizef`/`Vector2f`, `Colour`, `ToggleButton`,
    `PropertyHelper<T>`, input and the root window through `getDefaultGUIContext()`,
    "Set/Image" image names, `Caret`, and every window lookup through the new
    `gui/gui_window.h`), then the compiler's list by hand (about 40 sites).
  - **Window lookup:** 0.7 found any window by its globally unique name; 0.8 only
    resolves paths below a parent. The game's layouts use flat unique names and look
    windows up before they are attached, so `Gui_Window(name)` and
    `Gui_Window_Exists(name)` search CEGUI's window registry by name, the 0.7
    behaviour, rather than threading parent paths through 214 call sites.
  - **Editor thumbnails:** 0.7's `Imageset` over a borrowed GL texture became a
    `CEGUI::BasicImage` over an `OpenGLTexture` subclass that clears its handle before
    the base destructor deletes it (the texture belongs to the game's image cache), both
    owned by the list item.
  - **Data:** `convert_gui_data.py` converts the 25 files (layouts, imageset, fonts,
    scheme, looknfeel) by the rules of CEGUI's own upgrade path (CEED's compatibility
    layers, written out rather than run: the CEED checkout is Python 2 and third-party
    code) plus `MaxEditTextLength` -> `MaxTextLength`, which CEED misses and the first
    run showed. Every property name the game sets, in layouts and code, was then checked
    against the names 0.8 registers. The 0.7 XSD schemas are deleted.
  - **Found by driving the game:** 0.8's `ListboxTextItem` has no font without an owner
    window (0.7 fell back to the default font), so the editor's item names did not draw;
    the inner text item now gets the listbox as owner.
- **Verification (sandbox, 2026-12-12):** gcc and clang `-Werror` builds with zero
  warnings, format gate clean, and the game driven under Xvfb with xdotool and
  screenshotted (the tools installed in the throwaway dev container only): loading
  screen, main menu, all six Options tabs (lists, sliders, spinners, comboboxes), the
  Start menu's Campaign, World and Level tabs, Load and Save, a level with the HUD and
  the debug overlay, the in-game text box, the level editor (menu, item thumbnails,
  object settings with a combobox and multi-line editbox, typing, an open dropdown,
  F1 help, the save question), level settings (three tabs and Apply), and the overworld
  with its editor. No CEGUI exception in the game's output after the rename fix.

## Decision on the target (2026-12-12)

William Emerison Six <billsix@gmail.com>, 2026-12-12, answering open question 1: **(a)**
— vendor CEGUI 0.8.7 in place of 0.7.9 and port the game to it, on branch
`overnight-2026-12-12`, testing it however the sandbox allows. The plan's end state
changes accordingly: smc builds against a vendored `third_party/cegui-0.8.7/`
(re-vendored by `make update-cegui`), `third_party/cegui-0.7.9/` and its regex patch
series are deleted, and the 0.7-format GUI data files are converted to 0.8's formats.

## Open questions

None.
