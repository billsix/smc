# Apply the naming and scope rules, per language (Python, C++, C, bash)

**Completed:** 2026-12-23 (William Emerison Six <billsix@gmail.com>), by the agent in an
overnight batch. Created 2026-11-25 (William Emerison Six <billsix@gmail.com>: "make a
task in all of my repos for my projects in /mnt/sda1 to apply them, per language").

**Source:** github.com/billsix/towersofhanoi
`tasks/apply-naming-and-scope-rules-per-language-across-repositories.md` (the fleet task
that wrote this one).

## The rules

Five naming and scope rules, written per language in the coding standards of
github.com/billsix/runClaudeInContainer `tasks/reference/` (`cpp-coding-standard.md`,
"Locals and helpers"; `shell-and-gate-scripts.md`, "Names and scope in bash"): inline a
binding used once; a binding used twice does not automatically earn a name; declare at
the point of use; keep a one-caller helper next to its caller; shadow deliberately where
the language allows it (not in C++ or bash).

## Decisions

The maintainer left open questions to the agent's discretion (William Emerison Six
<billsix@gmail.com>, 2026-12-23).

1. **Whose code.** Most of `smc/src` is Florian Richter's, so no file of his was swept
   whole. A lead was in scope when `git blame -w` with `.git-blame-ignore-revs` gave its
   line to the maintainer **and** he wrote or rewrote the code around it. A line he only
   const-qualified or respelled (`nullptr`, bool literals, renamed classes,
   reformatting) stayed with its original author.
2. **In scope:** the files he added (`core/owning_vector.h`, `core/sprite_handle.*`,
   `core/xml.*`, `gui/gui_window.*`), the functions he rewrote, the range-for loops
   written by his 2026-09-24 conversion (`c85dd8f`), and `tools/*.sh`.
3. **Out of scope:** `third_party/`; `smc/optipng.sh` (upstream's);
   `tools/update_dep_common.sh` (a byte-identical vendored copy whose canonical is in
   github.com/billsix/runClaudeInContainer); `entrypoint/*.sh` (surveyed in the
   2026-11-26 fleet pass); the scripts of finished tasks under `tasks/adhoc/`, which
   hold all four Python files.

## What was done

The survey (`survey_names_and_scope.py` from runClaudeInContainer's `tasks/reference/`,
with `third_party/`, `elpa`, `tasks/`, `entrypoint/` and `makefiles` excluded) listed
about 680 leads; blame gave 173 of those lines to the maintainer. A second search looked
for locals that only copy a range-for variable, which the survey misses when the copy is
read more than once.

**Changed, C++:**

- **Copies of a loop variable (13).** The conversion from iterator loops turned
  `std::string filename = (*itr);` into `std::string const filename = image_file;`, a
  second name (and a copy) for the element. The loops now use the element:
  `cCampaign_Manager::Load`, `cEditor::Load_Image_Items`, `Preload_Images`,
  `Preload_Sounds`, `cDebugDisplay::Draw_Performance_Debug_Mode`,
  `cMenu_Options::Init_GUI_Video` and `Build_Shortcut_List`, `cPath::Draw`,
  `cOverworld_Manager::Load_Dir`, and four in `user/savegame.cpp`.
- **`cCampaign_Manager::Load`:** `user_dir` and `game_dir` are passed to
  `Get_Directory_Files`, which repeated their expressions, and the two `int` lengths,
  each used once in a loop below, became `user_dir.length() + 1` and
  `game_dir.length() + 1` at the `erase`.
- **`cSprite::Set_Image` (the owning overload):** the single-use `view` is
  `owned_image.get()` in the call.

**Changed, bash:** `tools/compiler_gate.sh` (`here` and `src`) and
`tools/smoke_headless.sh` (`here`): the script-relative path goes into the one command
that uses it.

**Left alone:**

- **Copies that the loop then edits** (`user_name`, `game_name`, `lvl_name`, the
  language and image-cache `filename`s).
- **Files he added:** no change. `owned` (`owning_vector.h`) moves the object out before
  the `erase`, `name` in `cXml_Serializer::closeTag` is read before the `pop_back`, and
  the one-caller functions are public API or named steps.
- **Values saved before their source changes:** `rp` and `logger` in `~cVideo`, `added`
  in `cMenuHandler::Add_Menu_Item`, `owned` in `cSprite_Store`.
- **Named steps in code he wrote:** `below` in `parse_number` and `source_row` in
  `cVideo::Save_Surface`, where inlining makes a longer condition or index; `row_id`, a
  call made for its effect.
- **Lines he only const-qualified or respelled** in the original author's functions:
  `file_count`, `sdlcolor`, `dir_length`, the `color` aliases of `blackalpha128`, the
  enemy and player `*_old` and `*_orig` positions, and the like.
- **One-caller functions in Richter's classes:** event handlers registered by address
  and named steps of the game.
- **C:** the survey counts `.h` files as C, but every header here is C++; its leads
  there were default arguments, type aliases and class members.

## Verification

- `make image`, nested, on the final tree: built, which compiles the game under
  `-Werror` with the default compiler and installs it. The nested store's `smc` image is
  now that build.
- `tools/compiler_gate.sh` (the changed script) with `CXX=g++` and `CXX=clang++`: both
  OK with 0 warnings, in the older `smc` image after installing the current packages and
  CEGUI 0.8.7 in the container.
- `clang-format --dry-run -Werror` over `smc/src` in the new image: clean.
- `tools/smoke_headless.sh` (the changed script) in the new image, once at the menu and
  once with `SMC_ARGS="--level lvl_1"`: the game was still running at the 30-second
  deadline both times, and no process was left behind. No screenshot was taken (the
  image has no ImageMagick).
- `bash -n` clean and shellcheck's findings unchanged for the two scripts; their
  executable bits are kept.
- **Not exercised by a run:** the options menu's resolution and shortcut lists, drawing
  a path in the editor, loading the editor's image items, saving and loading a game, and
  the performance debug display. The changes there substitute the loop element for a
  `const` copy of it.
