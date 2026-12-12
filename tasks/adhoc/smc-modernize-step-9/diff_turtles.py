"""Compare the method bodies cTurtle and cTurtleBoss share by name.

    python3 tasks/adhoc/smc-modernize-step-9/diff_turtles.py

Prints, for every method both classes define, whether the bodies are identical once
the class name and the state-enum prefix are normalised (TURTLEBOSS_ -> TURTLE_), and
how many lines differ otherwise. Read-only.
"""

import difflib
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


def methods(path: pathlib.Path, cls: str) -> dict[str, str]:
    """Return each out-of-line method body of a class, keyed by method name.

    Args:
        path: The .cpp file.
        cls: The class name.

    Returns:
        Method name to its text from the signature to the closing brace.
    """
    text: str = path.read_text()
    found: dict[str, str] = {}
    for match in re.finditer(rf"^[^\n]*\b{cls}::(~?\w+)\(", text, re.MULTILINE):
        start: int = match.start()
        brace: int = text.index("{", match.end())
        depth: int = 0
        end: int = brace
        for end in range(brace, len(text)):
            depth += {"{": 1, "}": -1}.get(text[end], 0)
            if depth == 0:
                break
        found[match.group(1)] = text[start : end + 1]
    return found


def normalised(body: str) -> list[str]:
    """Return a body's lines with the class-specific names made equal.

    Args:
        body: A method's text.

    Returns:
        Its lines, normalised.
    """
    for old, new in [("cTurtleBoss", "cTurtle"), ("TURTLEBOSS_", "TURTLE_")]:
        body = body.replace(old, new)
    return body.splitlines()


turtle: dict[str, str] = methods(SRC / "enemies/turtle.cpp", "cTurtle")
boss: dict[str, str] = methods(SRC / "enemies/bosses/turtle_boss.cpp", "cTurtleBoss")
for name in sorted(set(turtle) & set(boss)):
    a: list[str] = normalised(turtle[name])
    b: list[str] = normalised(boss[name])
    changed: int = sum(
        1
        for line in difflib.unified_diff(a, b, lineterm="", n=0)
        if line[:1] in "+-" and not line.startswith(("+++", "---"))
    )
    print(f"{'IDENTICAL' if a == b else f'{changed:4d} lines differ'}  {name}")
