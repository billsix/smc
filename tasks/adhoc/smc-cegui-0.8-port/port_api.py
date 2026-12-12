"""Apply the CEGUI 0.7 -> 0.8 renames that need no judgment, across smc/src.

    python3 tasks/adhoc/smc-cegui-0.8-port/port_api.py

Each rule is a 0.8 rename of a 0.7 name with the same meaning (CEGUI's own 0.8
porting notes and headers): the geometry types became templates (Rect -> Rectf,
Size -> Sizef, Point and Vector2 -> Vector2f), colour became Colour, Checkbox became
ToggleButton, PropertyHelper became a class template, input injection and the root
window moved from System to its default GUIContext, and so on. Window lookup by name
goes through gui/gui_window.h (Gui_Window, Gui_Window_Exists), whose #include is added
where it is used. Everything else is fixed by hand from the compiler's list. A second
run changes nothing.
"""

import os
import pathlib
import re
import subprocess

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

CONTEXT: str = "CEGUI::System::getSingleton().getDefaultGUIContext()"

RULES: list[tuple[re.Pattern[str], str]] = [
    (re.compile(r"CEGUI::WindowManager::getSingleton\(\)\.getWindow\("), "Gui_Window("),
    (re.compile(r"\bwmgr\.getWindow\("), "Gui_Window("),
    (
        re.compile(r"CEGUI::WindowManager::getSingleton\(\)\.isWindowPresent\("),
        "Gui_Window_Exists(",
    ),
    (re.compile(r"\bCEGUI::colour\b"), "CEGUI::Colour"),
    (re.compile(r"\bCEGUI::Rect\b"), "CEGUI::Rectf"),
    (re.compile(r"\bCEGUI::Size\b"), "CEGUI::Sizef"),
    (re.compile(r"\bCEGUI::(?:Point|Vector2)\b"), "CEGUI::Vector2f"),
    (re.compile(r"\bCEGUI::Checkbox\b"), "CEGUI::ToggleButton"),
    (re.compile(r"\baddChildWindow\("), "addChild("),
    (re.compile(r"\bremoveChildWindow\("), "removeChild("),
    (re.compile(r"\bloadWindowLayout\("), "loadLayoutFromFile("),
    (re.compile(r"\bEventMouseEnters\b"), "EventMouseEntersSurface"),
    (re.compile(r"\bEventMouseLeaves\b"), "EventMouseLeavesSurface"),
    (re.compile(r"\brenderGUI\(\)"), "renderAllGUIContexts()"),
    (
        re.compile(r"CEGUI::System::getSingleton\(\)\.getGUISheet\(\)"),
        f"{CONTEXT}.getRootWindow()",
    ),
    (
        re.compile(r"CEGUI::System::getSingleton\(\)\.setGUISheet\("),
        f"{CONTEXT}.setRootWindow(",
    ),
    (
        re.compile(
            r"CEGUI::System::getSingleton\(\)\.inject"
            r"(Mouse\w*|Key\w*|Char)\("
        ),
        rf"{CONTEXT}.inject\1(",
    ),
    (
        re.compile(r"CEGUI::MouseCursor::getSingleton\(\)"),
        f"{CONTEXT}.getMouseCursor()",
    ),
    (
        re.compile(r"CEGUI::PropertyHelper::floatToString\("),
        "CEGUI::PropertyHelper<float>::toString(",
    ),
    (
        re.compile(r"CEGUI::PropertyHelper::intToString\("),
        "CEGUI::PropertyHelper<int>::toString(",
    ),
    (
        re.compile(r"CEGUI::PropertyHelper::uintToString\("),
        "CEGUI::PropertyHelper<CEGUI::uint>::toString(",
    ),
    (
        re.compile(r"CEGUI::PropertyHelper::colourToString\("),
        "CEGUI::PropertyHelper<CEGUI::Colour>::toString(",
    ),
    (
        re.compile(r"CEGUI::PropertyHelper::stringToColour\("),
        "CEGUI::PropertyHelper<CEGUI::Colour>::fromString(",
    ),
    (
        re.compile(r'setSelectionBrushImage\("(\w+)",\s*"(\w+)"\)'),
        r'setSelectionBrushImage("\1/\2")',
    ),
    (
        re.compile(r"\bpGuiSystem->getGUISheet\(\)"),
        "pGuiSystem->getDefaultGUIContext().getRootWindow()",
    ),
    (
        re.compile(r"\bpGuiSystem->setGUISheet\("),
        "pGuiSystem->getDefaultGUIContext().setRootWindow(",
    ),
    (
        re.compile(
            r"\bpGuiSystem->(inject(?:Mouse\w*|Key\w*|Char)|getWindowContainingMouse)\("
        ),
        r"pGuiSystem->getDefaultGUIContext().\1(",
    ),
    (
        re.compile(r"\bpGuiSystem->setDefaultTooltip\("),
        "pGuiSystem->getDefaultGUIContext().setDefaultTooltipType(",
    ),
    (re.compile(r"\b(get|set)CaratIndex\("), r"\1CaretIndex("),
    (
        re.compile(r"ToggleButton::EventCheckStateChanged\b"),
        "ToggleButton::EventSelectStateChanged",
    ),
    (
        re.compile(r'getMouseCursor\(\)\.setImage\(\s*"(\w+)",\s*"(\w+)"\)'),
        r'getMouseCursor().setImage("\1/\2")',
    ),
]
WMGR_DECLARATION: re.Pattern[str] = re.compile(
    # an optional "// get (the CEGUI) window manager" comment line, then the binding
    r"^(?: *// get (?:the )?(?:CEGUI )?window manager\n)?"
    r" *CEGUI::WindowManager(?: const)?& wmgr = CEGUI::WindowManager::getSingleton\(\);\n",
    re.MULTILINE,
)
FIRST_INCLUDE: re.Pattern[str] = re.compile(r'^#include "[^"]*"\n', re.MULTILINE)


def rewrite(text: str, include: str) -> str:
    """Apply every rule to one file, adding the gui_window include if needed.

    Args:
        text: The file's text.
        include: The #include line for gui/gui_window.h, relative to the file.

    Returns:
        The rewritten text.
    """
    for pattern, replacement in RULES:
        text = pattern.sub(replacement, text)

    def drop_if_unused(declaration: re.Match[str]) -> str:
        # the declaration's scope ends at its function's closing brace (column 0)
        rest: str = declaration.string[declaration.end() :]
        scope_end: int = rest.find("\n}")
        used: bool = "wmgr" in rest[: scope_end if scope_end >= 0 else len(rest)]
        return declaration.group(0) if used else ""

    text = WMGR_DECLARATION.sub(drop_if_unused, text)
    uses: bool = re.search(r"\bGui_Window(?:_Exists)?\(", text) is not None
    first: re.Match[str] | None = FIRST_INCLUDE.search(text)
    if uses and include not in text and first is not None:
        text = text[: first.end()] + include + text[first.end() :]
    return text


def main() -> None:
    """Rewrite every .cpp and .h under smc/src except the gui_window files."""
    for path in sorted([*SRC.rglob("*.cpp"), *SRC.rglob("*.h")]):
        if path.parent == SRC / "gui" and path.stem == "gui_window":
            continue
        relative: str = os.path.relpath(SRC / "gui" / "gui_window.h", path.parent)
        text: str = path.read_text()
        new: str = rewrite(text, f'#include "{relative}"\n')
        if new != text:
            path.write_text(new)
            print("rewrote", path.relative_to(SRC))


if __name__ == "__main__":
    main()
