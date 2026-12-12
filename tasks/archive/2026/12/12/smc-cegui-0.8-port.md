# Port smc from vendored CEGUI 0.7.9 to CEGUI 0.8.7

**Status:** done 2026-12-12 on branch `overnight-2026-12-12`: the game runs on a
vendored CEGUI 0.8.7 and the vendored 0.7.9 is gone. Play-tests on a real display are
owed (end of this record).

## What was done

The game moved from the CEGUI 0.7.9 it was written against to CEGUI 0.8.7, the last
upstream release (2016). It took two steps: first the game's own file I/O came off
CEGUI's XML classes, then the GUI code and data were ported.

**Step 1, the XML I/O (`7a6c70d`, `a47b038`).** The game had read and written its own
files (levels, worlds, savegames, preferences, campaigns, editor item lists) through
CEGUI's `XMLParser`/`XMLHandler`/`XMLAttributes`/`XMLSerializer`. Following the
maintainer's 2026-11-07 decision (option (b): move it to pugixml or tinyxml2, as the
port's first step), pugixml 1.16 was vendored at `third_party/pugixml/` and
`smc/src/core/xml.{h,cpp}` reproduce the three classes as `cXml_Attributes`,
`cXml_Handler` + `Parse_Xml_File` and `cXml_Serializer`, with CEGUI's method names,
conversions and output bytes. pugixml won over tinyxml2 because its DOM maps onto the
attribute reads. The fake CEGUI system `main.cpp` started only to parse the preferences
went with it.

- Proof: a parity harness built against both layers ran over all 144 shipped levels,
  worlds, campaigns and editor lists (550,111 elements, 889,796 attributes) and found
  identical element events, identical integer, float (bit for bit) and bool conversions,
  byte-identical serializer output and a clean round trip.
- A bug fixed on the way: 0.7.9's `String(const std::string&)` read each byte as a
  Latin-1 code point, so every save double-encoded non-ASCII values (a level's author,
  for one). `cXml_Serializer` writes the UTF-8 bytes unchanged.

**The target.** Fedora retired its `cegui` package after Fedora 37 (rawhide holds a
`dead.package`; `dnf repoquery 'cegui*'` in the Fedora 45 image finds nothing), so the
first plan, building against Fedora's `cegui-devel`, could not happen. The maintainer
chose (William Emerison Six <billsix@gmail.com>, 2026-12-12, option (a)) to vendor 0.8.7
in place of 0.7.9 and port the game to it on this branch.

**Step 2, the port (`6b68b86`, `a8d7652`).**

- Vendoring: `third_party/cegui/` is a `git archive` of tag `v0-8-7` plus
  `patches/cegui/`. The patches raise the CMake minimum to 3.5 and replace the old
  target probes, reimplement the regex matcher on `std::regex` (PCRE1 is gone from
  Fedora 45, and 0.8.7 has no native std matcher), and add a formatting-off
  `.clang-format`. `make update-cegui CEGUI_REF=v0-8-7` re-vendors it.
- Build: `entrypoint/build.sh cegui` is a CMake build that names every module the game
  does not use OFF. `glm-devel` joined the image. The game links `CEGUI-0-OPENGL` and no
  Null renderer.
- Code, three passes: `port_includes.py` (the 0.8 headers; the OpenGL renderer header
  first, and only in `video.cpp` and `editor.cpp`, because it includes `GL/glew.h`),
  `port_api.py` (renames needing no judgment), then about 40 sites by hand from the
  compiler's list.
- Window lookup: 0.7's `getWindow(name)` found any window by its globally unique name;
  0.8 resolves paths below a parent. The game's layouts use flat unique names and look
  windows up before they are attached, so `gui/gui_window.h` (`Gui_Window`,
  `Gui_Window_Exists`) searches CEGUI's window registry by name. That kept 214 call
  sites as they were instead of threading parent paths through them.
- Editor thumbnails: a `CEGUI::BasicImage` over an `OpenGLTexture` subclass. The
  subclass clears its handle before the base destructor deletes it, since the GL texture
  belongs to the game's image cache.
- Data: `convert_gui_data.py` converted the 25 GUI files (layouts, imageset, fonts,
  scheme, looknfeel) by CEGUI's own upgrade rules. Those are CEED's compatibility layers
  (github.com/kdavison/ceed-mirror commit 1949842), written out in the script rather
  than run, because CEED is Python 2 and third-party code. One rename CEED misses was
  added: `MaxEditTextLength` -> `MaxTextLength`. The 0.7 XSDs were deleted.
- Proof of the mechanical part: re-running the three scripts on a clean checkout of
  `6b68b86` reproduced the committed GUI data byte for byte. In `smc/src`, 790 changed
  lines separate the scripts' output from the commit: the hand fixes plus clang-format's
  reflow.

**Found by driving the game, and fixed.**

- 0.8's `ListboxTextItem` has no font without an owner window (0.7 fell back to the
  default font), so the editor's item names did not draw. The inner text item now gets
  the listbox as owner (`a8d7652`).
- `e44461f`: the text dialog's event loop (`Box_Text_Input`: load a level, a savegame's
  description, the editor's camera goto and image filename) handed SDL 2's
  `SDL_TEXTINPUT` events to the mouse handler. Nothing typed reached the editbox. This
  predates the CEGUI port and dates from the SDL 2 port.

**Verification (2026-12-12).**

- Gates: the image built fresh without the layer cache, and the gcc and clang `-Werror`
  builds have zero warnings. The format gate is clean, and the headless smoke passes at
  the menu and in `cave_1`.
- Driving: the game was driven under Xvfb with xdotool and screenshotted. The tools were
  installed only in the throwaway dev container.
- Screens checked:
  - the loading screen, the main menu, and all six Options tabs;
  - the Start menu's Campaign, World and Level tabs, and the Load and Save menus;
  - a level with the HUD and the debug overlay, and the in-game text box;
  - the level editor: its menu, item thumbnails and names, object settings (combobox,
    multi-line editbox, typing, an open dropdown), F1 help, the save question, and
    Ctrl+L load-level typing;
  - level settings (three tabs and Apply);
  - the overworld and its editor.
- Errors: the game's output had no CEGUI exception after the property rename.

**Left as they were.**

- The level-settings "Preview" area stays empty, as it was under 0.7: no code draws it.
- Editbox text wraps a little differently under 0.8's renderer.
- Leaving the editor asks "Save <level>?" even with no edits. Not investigated; it is
  game logic, not CEGUI.

**Durable knowledge** went to `tasks/reference/building-2010-era-smc-today.md` (the
CEGUI 0.8.7 section) and a "Changed since this snapshot" note in
`tasks/reference/smc/README.md`. `third_party/README.md`, `CLAUDE.md`, `README.md`, the
`Makefile` comments and three open tasks were updated for 0.8.7.

## Play-tests owed (maintainer, real display)

- Every menu screen listed above, with a mouse and the keyboard.
- The editor: place, move, copy and delete objects; double-click settings; level
  settings Apply; save and reload a level. A level with a non-ASCII author or
  description also shows the step 1 encoding fix.
- Typing in the Load-a-Level, savegame-description and camera-goto dialogs.
- A savegame, the preferences (change one, quit, restart) and a campaign.
- Joystick menu navigation, which the sandbox has no device for.
