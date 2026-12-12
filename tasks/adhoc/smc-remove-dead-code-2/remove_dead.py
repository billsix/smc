"""Remove the dead code re-verified on 2026-12-12, one area per run.

    python3 tasks/adhoc/smc-remove-dead-code-2/remove_dead.py <area>

Areas: video, math, audio, gui, level. Each edit names exact text, or a block found by
the regex of its first line and ended by its matching brace; the comment lines directly
above a removed block go with it. An edit whose text is already gone is skipped, so a
second run of an area changes nothing (the idempotency check). discover.sh holds the
grep that proved each symbol dead.
"""

import pathlib
import re
import subprocess
import sys
from collections.abc import Callable

SRC: pathlib.Path = (
    pathlib.Path(
        subprocess.run(
            ["git", "rev-parse", "--show-toplevel"],
            capture_output=True,
            text=True,
            check=True,
            cwd=pathlib.Path(__file__).parent,
        ).stdout.strip(),
    )
    / "smc"
    / "src"
)


def drop_text(name: str, old: str, new: str = "") -> None:
    """Replace one exact passage, or do nothing if it is already gone.

    Args:
        name: Path under ``smc/src``.
        old: Text that must occur at most once.
        new: Replacement.
    """
    path: pathlib.Path = SRC / name
    text: str = path.read_text()
    count: int = text.count(old)
    match count:
        case 0:
            print(f"  already gone in {name}: {old.strip()[:60]!r}")
        case 1:
            path.write_text(text.replace(old, new))
            print(f"  edited {name}")
        case _:
            raise SystemExit(f"{name}: {old[:60]!r} occurs {count} times")


def drop_block(name: str, first_line: str) -> None:
    """Remove a brace-delimited block and the comment lines directly above it.

    Args:
        name: Path under ``smc/src``.
        first_line: Regex matching the block's first line, at most once.
    """
    path: pathlib.Path = SRC / name
    lines: list[str] = path.read_text().splitlines(keepends=True)
    hits: list[int] = [i for i, line in enumerate(lines) if re.search(first_line, line)]
    match hits:
        case []:
            print(f"  already gone in {name}: {first_line}")
            return
        case [start]:
            pass
        case _:
            raise SystemExit(f"{name}: {first_line} matches {len(hits)} lines")
    depth: int = 0
    seen_brace: bool = False
    end: int = start
    for end in range(start, len(lines)):
        depth += lines[end].count("{") - lines[end].count("}")
        seen_brace = seen_brace or "{" in lines[end]
        if seen_brace and depth == 0:
            break
    while start > 0 and lines[start - 1].lstrip().startswith("//"):
        start -= 1
    # one blank line separates what was on either side
    if (
        start > 0
        and not lines[start - 1].strip()
        and end + 1 < len(lines)
        and not lines[end + 1].strip()
    ):
        end += 1
    path.write_text("".join(lines[:start] + lines[end + 1 :]))
    print(f"  dropped {end - start + 1} lines in {name}")


def area_video() -> None:
    """``cVideo::Render_Finish`` (empty) and every call; ``m_default_buffer``."""
    drop_text(
        "video/video.cpp",
        "// No-op since the threaded renderer (boost::thread, never enabled) was removed."
        " Kept so its\n// call sites still compile; they are dead cruft to sweep in a later"
        " cleanup.\nvoid cVideo::Render_Finish(void) {}\n\n",
    )
    drop_text(
        "video/video.h",
        "  // No-op left from the removed threaded renderer (kept so call sites still"
        " compile)\n  void Render_Finish(void);\n",
    )
    drop_text(
        "video/video.cpp",
        "  /* todo : Make this a render request because it forces an early thread render"
        " finish as opengl commands are used directly.\n\t * Reduces performance if the"
        " render thread is on. It's usually called from the text rendering in"
        " cTimeDisplay::Update.\n\t*/\n  pVideo->Render_Finish();\n\n",
    )
    for name in ["video/video.cpp", "gui/generic.cpp"]:
        path: pathlib.Path = SRC / name
        text: str = path.read_text()
        cleaned: str = re.sub(
            r"\n  (?:pVideo->)?Render_Finish\(\);\n(\n)?",
            lambda m: "\n" + ("" if m.group(1) is None else "\n"),
            text,
        )
        if cleaned != text:
            path.write_text(cleaned)
            print(f"  removed Render_Finish calls in {name}")
    drop_text(
        "core/main.cpp",
        "  if (Game_Action != GA_NONE) {\n    pVideo->Render_Finish();\n  }\n\n",
    )
    drop_text(
        "video/video.cpp",
        "  // remember default buffer\n  glGetIntegerv(GL_DRAW_BUFFER,"
        " &m_default_buffer);\n",
    )
    drop_text("video/video.cpp", "  m_default_buffer = GL_BACK;\n")
    drop_text(
        "video/video.h",
        "  // default drawing buffer\n  GLint m_default_buffer;\n",
    )
    drop_text(
        "core/global_basic.h",
        "\n/* uncomment to enable experimental rendering in a thread\n* still randomly"
        " crashes because gl functions are called while the render thread is active\n*/\n"
        "//#define SMC_RENDER_THREAD_TEST\n",
    )


def area_math() -> None:
    """Unused geometry helpers and ``cCamera::Get_Rect``."""
    drop_block("core/camera.cpp", r"^GL_rect cCamera::Get_Rect\(void\) const \{")
    drop_text(
        "core/camera.h", "  // get camera rect\n  GL_rect Get_Rect(void) const;\n"
    )
    drop_block("core/math/rect.h", r"inline SDL_Rect Get_Rect\(void\) const \{")
    drop_block("core/math/rect.h", r"SDL_Rect Get_Rect_pos\(float posx")
    drop_block("core/math/line.h", r"GL_point Get_Intersection\(GL_line\* line2\)")
    drop_block("core/math/line.h", r"float Distance_to_Line\(float x, float y\)")
    drop_block("core/math/point.h", r"GL_point rotate3d\(float angle,")
    drop_text(
        "core/math/size.h",
        "/* *** *** *** *** *** *** *** cSize_Float *** *** *** *** *** *** *** *** ***"
        " *** */\n\n",
    )
    drop_block("core/math/size.h", r"^class cSize_Float \{")
    drop_text("core/global_game.h", "class cSize_Float;\n")


def area_audio() -> None:
    """``cSound_Cache::m_load_count``, written and never read."""
    drop_text(
        "audio/sound_manager.h",
        "  // sounds loaded since initialization\n  unsigned int m_load_count;\n",
    )
    drop_text(
        "audio/sound_manager.cpp",
        "cSound_Cache::cSound_Cache(void) { m_load_count = 0; }",
        "cSound_Cache::cSound_Cache(void) {}",
    )
    drop_text("audio/sound_manager.cpp", "  m_load_count++;\n")


def area_gui() -> None:
    """``m_is_quit``, ``cMenu_Start::Level_Select``, ``cMenu_Options::Change_*``."""
    drop_text("gui/menu.h", "  // if this item quits the menu\n  bool m_is_quit;\n")
    drop_text("gui/menu.cpp", "  m_is_quit = false;\n")
    drop_text("gui/menu.cpp", "  temp_item->m_is_quit = is_quit;\n")
    drop_text(
        "gui/menu.cpp",
        "                                                 float ypos /* = 0 */,\n"
        "                                                 bool is_quit /* = 0 */) {",
        "                                                 float ypos /* = 0 */) {",
    )
    drop_text(
        "gui/menu.h",
        "      float ypos = 0,\n      bool is_quit = false);",
        "      float ypos = 0);",
    )
    drop_text(
        "gui/menu_data.cpp",
        'Auto_Menu("quit.png", "", m_menu_pos_y, true);',
        'Auto_Menu("quit.png", "", m_menu_pos_y);',
    )
    path: pathlib.Path = SRC / "gui/menu_data.cpp"
    text: str = path.read_text()
    cleaned: str = text.replace("  temp_item->m_is_quit = true;\n", "")
    if cleaned != text:
        path.write_text(cleaned)
        print("  removed m_is_quit writes in gui/menu_data.cpp")
    drop_text(
        "gui/menu_data.cpp",
        "  listbox_levels->subscribeEvent(\n"
        "      CEGUI::Listbox::EventSelectionChanged,\n"
        "      CEGUI::Event::Subscriber(&cMenu_Start::Level_Select, this));\n",
    )
    drop_block("gui/menu_data.cpp", r"^bool cMenu_Start::Level_Select\(const")
    drop_text(
        "gui/menu_data.h",
        "  // level selected event\n"
        "  bool Level_Select(const CEGUI::EventArgs& event);\n",
    )
    drop_text(
        "gui/menu_data.cpp",
        "\n  // todo : use this functionality again\n"
        "  Change_Game_Setting(pMenuCore->m_handler.m_active);\n"
        "  Change_Video_Setting(pMenuCore->m_handler.m_active);\n"
        "  Change_Audio_Setting(pMenuCore->m_handler.m_active);\n"
        "  Change_Keyboard_Setting(pMenuCore->m_handler.m_active);\n"
        "  Change_Joystick_Setting(pMenuCore->m_handler.m_active);\n"
        "  Change_Editor_Setting(pMenuCore->m_handler.m_active);\n",
    )
    for kind in ["Game", "Video", "Audio", "Keyboard", "Joystick", "Editor"]:
        drop_block(
            "gui/menu_data.cpp",
            rf"^void cMenu_Options::Change_{kind}_Setting\(int setting\)",
        )
        drop_text("gui/menu_data.h", f"  void Change_{kind}_Setting(int setting);\n")


def area_level() -> None:
    """``cLevel::Process_Input``, the delayed unload, ``Action_Stop_Shoot``."""
    drop_block("level/level.cpp", r"^void cLevel::Process_Input\(void\) \{")
    drop_text(
        "level/level.h",
        "  // Function : Process_Input\n  // static input handler\n"
        "  void Process_Input(void);\n",
    )
    drop_text("level/level_manager.cpp", "  pActive_Level->Process_Input();\n")
    drop_text(
        "level/level.h",
        "  /* Unload the current Level\n\t * if delayed is given unloads the on the next"
        " update\n\t*/\n  void Unload(bool delayed = false);\n",
        "  // Unload the current Level\n  void Unload(void);\n",
    )
    drop_text(
        "level/level.cpp",
        "void cLevel::Unload(bool delayed /* = 0 */) {\n  if (delayed) {\n"
        "    m_delayed_unload = true;\n    return;\n  } else {\n"
        "    m_delayed_unload = false;\n  }\n\n",
        "void cLevel::Unload(void) {\n",
    )
    drop_text(
        "level/level.cpp",
        "  if (m_delayed_unload) {\n    Unload();\n    return;\n  }\n\n"
        "  if (!m_next_level_filename.empty()) {\n"
        "    Load(m_next_level_filename);\n  }\n\n",
    )
    drop_text("level/level.cpp", "\n  m_delayed_unload = false;\n")
    drop_text("level/level.cpp", "  m_next_level_filename.clear();\n\n")
    drop_text(
        "level/level.h",
        "  // if a new level should be loaded this is the next level filename\n"
        "  std::string m_next_level_filename;\n",
    )
    drop_text(
        "level/level.h",
        "\n  // unload the level on the next update\n  bool m_delayed_unload;\n",
    )
    drop_text(
        "level/level_player.cpp",
        "  // Shoot\n  else if (key_type == INP_SHOOT) {\n    Action_Stop_Shoot();\n  }\n",
    )
    drop_block("level/level_player.cpp", r"^void cLevel_Player::Action_Stop_Shoot\(")
    drop_text(
        "level/level_player.h",
        "  // Stop Shoot action\n  void Action_Stop_Shoot(void);\n",
    )


AREAS: dict[str, Callable[[], None]] = {
    "video": area_video,
    "math": area_math,
    "audio": area_audio,
    "gui": area_gui,
    "level": area_level,
}


def area_managers() -> None:
    """The managers' unused ``operator[]``s and the empty ``cLevel_Manager::Init``."""
    drop_text(
        "audio/sound_manager.h",
        "  cSound* operator[](unsigned int identifier) const {\n"
        "    return Borrow_At(m_objects, identifier);\n  }\n\n"
        "  cSound* operator[](const std::string& path) const {\n"
        "    return Get_Pointer(path);\n  }\n\n",
    )
    drop_text(
        "core/sprite_manager.h",
        "  // Return object pointer if found\n"
        "  cSprite* operator[](unsigned int identifier) {\n"
        "    return Get_Pointer(identifier);\n  }\n\n",
    )
    drop_text(
        "video/img_manager.h",
        "  cGL_Surface* operator[](unsigned int identifier) {\n"
        "    return Borrow_At(m_objects, identifier);\n  }\n\n"
        "  cGL_Surface* operator[](const std::string& path)"
        " { return Get_Pointer(path); }\n\n",
    )
    drop_text("level/level_manager.cpp", "void cLevel_Manager::Init(void) {}\n\n")
    drop_text("core/main.cpp", "  pLevel_Manager->Init();\n")
    drop_text(
        "level/level_manager.h",
        "  // Load level descriptions\n  void Init(void);\n",
    )


AREAS["managers"] = area_managers


if __name__ == "__main__":
    for area in sys.argv[1:]:
        print(area)
        AREAS[area]()
