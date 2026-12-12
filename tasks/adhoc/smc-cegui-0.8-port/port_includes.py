"""Point smc/src's CEGUI #includes at CEGUI 0.8's header layout.

    python3 tasks/adhoc/smc-cegui-0.8-port/port_includes.py

0.7 headers were flat ("CEGUIWindowManager.h", "elements/CEGUICombobox.h"); 0.8's
live under CEGUI/ with new names. Every 0.7 CEGUI include in a file becomes one
#include "CEGUI/CEGUI.h" (the umbrella header, at the first such include), except the
OpenGL renderer headers, which map to their 0.8 names, and the Null renderer, which
the game no longer uses. A second run changes nothing.
"""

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

RENAMED: dict[str, str] = {
    "RendererModules/OpenGL/CEGUIOpenGLRenderer.h": (
        "CEGUI/RendererModules/OpenGL/GLRenderer.h"
    ),
    "RendererModules/OpenGL/CEGUIOpenGLTexture.h": (
        "CEGUI/RendererModules/OpenGL/Texture.h"
    ),
}
DROPPED: set[str] = {"RendererModules/Null/CEGUINullRenderer.h"}
OLD_INCLUDE: re.Pattern[str] = re.compile(
    # CEGUI(?!/): a 0.7 name such as CEGUIString.h, never 0.8's CEGUI/ paths
    r'#include "((?:elements/|falagard/)?CEGUI(?!/)[^"]*\.h|RendererModules/[^"]*)"\n'
)
UMBRELLA: str = '#include "CEGUI/CEGUI.h"\n'


def rewrite(text: str) -> str:
    """Rewrite one file's CEGUI includes.

    Args:
        text: The file's text.

    Returns:
        The rewritten text.
    """
    placed: bool = UMBRELLA in text

    def replace(match: re.Match[str]) -> str:
        nonlocal placed
        header: str = match.group(1)
        if header in RENAMED:
            return f'#include "{RENAMED[header]}"\n'
        if header in DROPPED or placed:
            return ""
        placed = True
        return UMBRELLA

    return OLD_INCLUDE.sub(replace, text)


def main() -> None:
    """Rewrite every .cpp and .h under smc/src."""
    for path in sorted([*SRC.rglob("*.cpp"), *SRC.rglob("*.h")]):
        text: str = path.read_text()
        new: str = rewrite(text)
        if new != text:
            path.write_text(new)
            print("rewrote", path.relative_to(SRC))


if __name__ == "__main__":
    main()
