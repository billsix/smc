# Building 2010-era SMC on a 2026 toolchain — what had to change, and why

**Status:** reference (durable). Written 2026-09-23 by the agent for the maintainer
(William Emerison Six <billsix@gmail.com>) from the work in
`tasks/archive/2026/09/23/smc-container-build.md`. States what is TRUE of the build
after that task; the task doc holds the chronology.

## In one paragraph

The game at HEAD (`smc/`, autotools until its 2026-11-07 CMake port, last upstream
commit 2014) targets SDL 1.2, CEGUI 0.7 and a Boost of its day. Getting it to build on
Fedora 44 (GCC 16, Boost 1.90, SDL 2.32 via `sdl2-compat`) took three things:
**vendoring CEGUI 0.7.9** (no distribution packages the 0.7 API any more; Fedora 44 has
only `cegui06`, the incompatible 0.6.2) and building it into the image; **porting the
game from SDL 1.2 to SDL 2** (16 files, ~260 lines each way, applied by one exact-match
script so the port is reproducible and reviewable); and **one Boost include** (the
umbrella header replaces the removed `filesystem/convenience.hpp`). The game's own C++
compiled under GCC 16 with no other change. CEGUI 0.7.9 compiled unpatched. On
2026-12-12 the game moved to **CEGUI 0.8.7** (vendored the same way, with three patches;
Fedora retired its `cegui` package after Fedora 37, so there is nothing to depend on
instead): the section below describes that build.

## The dependencies, and where each comes from

| Need (from the game's build: `smc/configure.ac`, now `smc/CMakeLists.txt`) | Fedora 45 package | Note |
| -- | -- | -- |
| `sdl2 >= 2.0.0` (was `sdl >= 1.2.10`) | `SDL2-devel` (provided by `sdl2-compat-devel` 2.32) | the port, below |
| SDL2_image / SDL2_mixer / SDL2_ttf | `SDL2_image-devel`, `SDL2_mixer-devel`, `SDL2_ttf-devel` | same call names as the 1.2 libs |
| libpng, GL/GLU, X11 | `libpng-devel`, `mesa-libGL-devel`, `mesa-libGLU-devel` |  |
| Boost filesystem/thread/system | `boost-devel` (1.90) | one include renamed, below |
| `CEGUI-0-OPENGL >= 0.8.7` | **vendored** `third_party/cegui/` | built at image-build into `/usr/local` (libraries in `lib64`) |
| CEGUI's own deps | `freetype-devel`, `expat-devel`, `freeimage-devel`, `glew-devel`, `glm-devel` | only the modules the game uses are built |
| gettext (`AM_GNU_GETTEXT`) | `gettext-devel` |  |

The full list, host-runnable, is `entrypoint/01-install-base.sh`; X11/Mesa client
libraries for on-screen runs are `entrypoint/02-install-graphics.sh` (`USE_GRAPHICS`,
default on from `make`).

## CEGUI 0.8.7 — vendored, built once per image

- Source: github.com/cegui/cegui at tag `v0-8-7`, MIT (`third_party/cegui/COPYING`),
  re-vendored by `make update-cegui CEGUI_REF=v0-8-7` (`tools/update-cegui.sh`), which
  applies the series in `patches/cegui/`: CMake 3.5 or newer (CMake 4 refuses older
  minimums and the old `get_target_property` existence probes), the regex matcher
  reimplemented on `std::regex` (PCRE1 is gone from Fedora 45; it validates the same
  way, `MS_VALID` or `MS_INVALID`, which is all the game's editboxes ask), and a
  `.clang-format` that turns formatting off. Provenance in `third_party/README.md`.
- Configured by `entrypoint/build.sh cegui` (CMake + Ninja) with exactly the modules the
  game needs: the old fixed-function OpenGL renderer (it calls `glewInit`, hence GLX and
  X11 only, see the `Makefile`), the expat XML parser, the FreeImage codec and the core
  window renderers. Every other renderer, parser and codec, Lua/Python, samples, tests,
  minizip and fribidi are named OFF so a dependency the image happens to have cannot
  switch a module on.
- CEGUI's CMake installs into `$PREFIX/lib64` whenever that directory exists (it does on
  Fedora), whatever `CMAKE_INSTALL_LIBDIR` says; `build.sh` registers both
  `/usr/local/lib` and `/usr/local/lib64` with `ld.so`, and its skip check looks for
  `lib64/pkgconfig/CEGUI-0-OPENGL.pc`.
- The game no longer links a Null renderer: it was only there for a fake CEGUI system
  that parsed the preferences file, and the game's XML now goes through pugixml
  (`core/xml.h`).
- The GUI data under `smc/data/gui` is in the 0.8 formats (layout 4, imageset 2, font 3,
  scheme 5, looknfeel 7), converted mechanically by CEGUI's own upgrade rules (CEED's
  compatibility layers) plus one rename they miss, `MaxEditTextLength` ->
  `MaxTextLength`. The 0.7 XSD schemas that sat beside the files are gone; expat does
  not validate.

## The SDL 1.2 → SDL 2 port

Applied by one exact-match, idempotent script, `patch_sdl2.py`, removed once the port
was committed (read it with
`git show d438165:tasks/adhoc/container-build/patch_sdl2.py`; the port itself is the
`smc/` diff of that commit). The mapping, so a reader of the diff knows why each hunk
exists:

| SDL 1.2 | SDL 2 in this port |
| -- | -- |
| `SDL_SetVideoMode` / `SDL_WM_SetCaption` / `SDL_WM_SetIcon` / `SDL_GL_SwapBuffers` | one `SDL_Window *screen` + `SDL_GLContext` created once in `cVideo::Init_Video`, then `SDL_SetWindowSize`/`SDL_SetWindowFullscreen`; `SDL_SetWindowIcon`; `SDL_GL_SwapWindow( screen )` |
| `SDL_ListModes` / `SDL_VideoModeOK` | `SDL_GetNumDisplayModes` / `SDL_GetDisplayMode`; `Test_Video` reports the bpp it was asked for |
| `SDL_GL_SWAP_CONTROL` attribute | `SDL_GL_SetSwapInterval` / `SDL_GL_GetSwapInterval` (a context property, not a GL attribute) |
| `SDL_GetKeyState()` indexed by `SDLKey` | `SDL_GetKeyboardState()` is scancode-indexed; `cKey_State` in `keyboard.h` keeps the keysym-indexed interface by translating with `SDL_GetScancodeFromKey`, so the ~30 key checks stay as written |
| `SDL_EnableUNICODE` + `keysym.unicode` | `SDL_StartTextInput`; `SDL_TEXTINPUT` events → `cKeyboard::Text_Input` (UTF-8 → `CEGUI::utf32` → `injectChar`) |
| `SDL_ACTIVEEVENT`, `SDL_VIDEORESIZE` | `SDL_WINDOWEVENT` (`SIZE_CHANGED` → `notifyDisplaySizeChanged`; `FOCUS_LOST` → the old pause-music-and-wait path) |
| wheel as buttons 4/5 | `SDL_MOUSEWHEEL`, mapped back to the two button constants in `cMouseCursor::Handle_Event` so every `Mouse_Down` handler keeps its wheel cases |
| `SDL_WarpMouse`, `SDL_PeepEvents(…, SDL_EVENTMASK(...))` | `SDL_WarpMouseInWindow( screen, …)`, `SDL_PeepEvents(…, SDL_MOUSEMOTION, SDL_MOUSEMOTION)` |
| `SDL_JoystickName( index )` | `SDL_JoystickNameForIndex( index )` (the SDL 2 `SDL_JoystickName` takes an opened joystick) |
| `SDL_GetWMInfo` clipboard code (X11 selection by hand) | `SDL_GetClipboardText` / `SDL_SetClipboardText` |
| `SDL_SetAlpha( surface, 0, 0 )` | `SDL_SetSurfaceBlendMode( surface, SDL_BLENDMODE_NONE )` |
| `SDLK_KP0..9`, `SDLK_PRINT`, `SDLK_LSUPER/RSUPER`, `SDLK_SCROLLOCK`, `SDLK_NUMLOCK`; `val <= SDLK_LAST` | `SDLK_KP_0..9`, `SDLK_PRINTSCREEN`, `SDLK_LGUI/RGUI`, `SDLK_SCROLLLOCK`, `SDLK_NUMLOCKCLEAR`; the upper-bound checks dropped (`SDL_Keycode` is sparse); `typedef SDL_Keycode SDLKey` in `global_basic.h` keeps the game's spelling |
| `char *e = SDL_GetError()` | `const char *` |

The build asks for `sdl2` and the `SDL2_*` libraries; SDL2_image/mixer/ttf kept their
1.2 function names, so no call sites changed for them.

## Boost 1.90

`boost/filesystem/convenience.hpp` was removed (Boost ≥ 1.86); `filesystem.cpp` includes
the umbrella `boost/filesystem.hpp` instead. `boost::filesystem` v3 path semantics,
`boost::thread`: no change needed.

## Verifying a change

`make image` (nested or on the host) is the build gate;
`make shell-exec SCRIPT=tools/smoke_headless.sh` is the run gate — Xvfb, the installed
`/usr/local/bin/smc` for 30 s, hard-kill, `ps` audit; pass = still alive at the
deadline, nothing left behind. The game's reference frame (main menu, sandbox build,
2026-09-23): `tasks/adhoc/container-build/data/main-menu-sdl2-xvfb-sandbox.png`.

## Run-time notes

- CEGUI and the game both install into `/usr/local` at image-build time (maintainer's
  choice, 2026-09-23: the same layout as gltron, binary on `PATH`):
  `/usr/local/bin/smc`, `/usr/local/share/smc` (`DATA_DIR`, compiled in by
  `configure --prefix`), `/usr/local/lib/ libCEGUI*.so` (registered via
  `/etc/ld.so.conf.d/usr-local.conf` + `ldconfig` in `build.sh`, because Fedora's ld.so
  does not search `/usr/local/lib`). Nothing is installed under the repo path, so the
  `make shell` bind-mount hides no build product; a rebuild from the mounted tree
  (`build.sh game`) reinstalls over `/usr/local` in that container only.
  `entrypoint/run.sh` runs `/usr/local/bin/smc`. Saves, config and cache go to `~/.smc`.
- **Display from the container — X11 only.** SDL here is `sdl2-compat` over SDL3 and
  prefers X11; X11 needs the session's auth cookie, or Xlib says "Authorization
  required, but no authorization protocol specified" and SDL reports "x11 not
  available". The `Makefile` therefore mounts `$XAUTHORITY` (or `~/.Xauthority`)
  read-only at `/root/.Xauthority`. **Do not switch SDL to Wayland**
  (`SDL_VIDEODRIVER=wayland`): SDL then opens a window, but CEGUI's OpenGL renderer
  calls `glewInit()`, which needs a GLX display, and under Wayland/EGL the game dies at
  "OpenGLRenderer failed to initialise the GLEW library" (proven with CEGUI 0.7.9 on
  2026-09-23 from the sandbox; 0.8.7's `RendererBase.cpp` calls `glewInit` the same
  way). On a Wayland desktop the game runs on XWayland. Fallback if X11 still refuses:
  `xhost +SI:localuser:root` on the host.
- **Gamepads:** `make run`/`make shell` bind-mount `/dev/input` with
  `--group-add keep-groups` (the runClaudeInContainer recipe), so SDL sees the host's
  evdev/js nodes; the game's `cJoystick` enumerates at startup, so plug in before
  launching. `USE_CONTROLLER=0` skips it.
- **"Can't move at the start of the overworld" is the game, not the port** (checked
  2026-09-23): in world 1 Maryo starts standing on level 1's waypoint and the next
  waypoint is locked until that level is beaten, so the arrows do nothing; Return/Space
  (joystick button 2) enters the level. Overworld arrows are hard-wired to the cursor
  keys (`cOverworld::Key_Down`), the joystick synthesises them from the axes/hat;
  Esc/Backspace (joystick button 4) exits to the menu.
- Headless (Xvfb) the only complaint is SDL's "Time out elapsed after mode switch on
  display … no window becoming fullscreen; reverting" — Xvfb has no mode switching; the
  game carries on windowed. `SDL_AUDIODRIVER=dummy` and `LIBGL_ALWAYS_SOFTWARE=1` make a
  display-less container run possible for smoke tests.
