"""Replace int_to_string(x) with std::to_string(x) across smc/src.

    python3 tasks/adhoc/smc-modernize-step-8/to_string.py [--keep FILE:LINE ...]

Every call is rewritten except in core/property_helper.{h,cpp}, which define the
helper, and at the FILE:LINE sites given with --keep (calls whose argument is an enum
class, which std::to_string does not take; the compiler names them). String literals
and comments are left alone. A second run changes nothing.

Why the output is unchanged: a probe (a deleted ``template <class T> int_to_string(T)``
beside the ``int`` overload, built with ``ninja -k 0``) showed every non-int argument is
``unsigned char``, ``bool``, ``unsigned short`` (each promotes to ``int``) or one
``size_t`` (a container's size); no call passes a floating-point value, which
``std::to_string`` would print with six decimals.
"""

import pathlib
import re
import subprocess
import sys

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

SKIP: re.Pattern[str] = re.compile(
    r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/',
    re.DOTALL,
)
CALL: re.Pattern[str] = re.compile(r"(?<![\w:])int_to_string\(")
EXCLUDED: set[str] = {"core/property_helper.h", "core/property_helper.cpp"}


def rewrite(text: str, keep_lines: set[int]) -> str:
    """Rewrite the calls in one file's code, line by line.

    Args:
        text: The file's text.
        keep_lines: 1-based line numbers whose calls stay.

    Returns:
        The rewritten text.
    """
    protected: list[tuple[int, int]] = [m.span() for m in SKIP.finditer(text)]
    starts: list[int] = [0, *[m.end() for m in re.finditer("\n", text)]]

    def line_of(offset: int) -> int:
        return sum(1 for start in starts if start <= offset)

    def replace(match: re.Match[str]) -> str:
        position: int = match.start()
        inside: bool = any(a <= position < b for a, b in protected)
        if inside or line_of(position) in keep_lines:
            return match.group(0)
        return "std::to_string("

    return CALL.sub(replace, text)


def main(arguments: list[str]) -> None:
    """Rewrite every file, keeping the --keep sites.

    Args:
        arguments: The command-line arguments.
    """
    keep: dict[str, set[int]] = {}
    if arguments[:1] == ["--keep"]:
        for site in arguments[1:]:
            name, line = site.rsplit(":", 1)
            keep.setdefault(name, set()).add(int(line))
    for path in sorted([*SRC.rglob("*.cpp"), *SRC.rglob("*.h")]):
        name: str = str(path.relative_to(SRC))
        if name in EXCLUDED:
            continue
        text: str = path.read_text()
        new: str = rewrite(text, keep.get(name, set()))
        if new != text:
            path.write_text(new)
            print("rewrote", name)


if __name__ == "__main__":
    main(sys.argv[1:])
