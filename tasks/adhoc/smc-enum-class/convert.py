"""Turn unscoped enums into ``enum class``, the way the house C++ standard describes.

    python3 tasks/adhoc/smc-enum-class/convert.py ENUM [ENUM ...]

For each enum (defined at namespace scope somewhere in ``smc/src``):

1. ``enum E {`` becomes ``enum class E {``.
2. Every ``.cpp`` file that names one of its enumerators gets ``using enum E;`` after
   its first ``namespace SMC {`` line, so its call sites stay as they are (the
   standard's "``using enum E;`` keeps call sites terse inside the implementation").
3. Every header that names an enumerator outside the definition gets the name
   qualified as ``E::NAME``, since a ``using enum`` in a header would leak.

String literals and comments are left alone. The compiler then reports the sites that
relied on the implicit conversion to ``int``; those are fixed by hand with a
``static_cast``. Running it again for an enum already converted changes nothing.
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

# a string literal, a char literal, a // comment or a /* */ comment: never rewritten
SKIP: re.Pattern[str] = re.compile(
    r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/',
    re.DOTALL,
)


def find_definition(name: str) -> tuple[pathlib.Path, int, int]:
    """Return the file holding ``enum NAME {`` and the span of its body.

    Args:
        name: The enum's name.

    Returns:
        The file and the start and end offsets of the text between its braces.
    """
    pattern: re.Pattern[str] = re.compile(
        rf"^enum (?:class )?{name}\b[^{{;]*\{{", re.MULTILINE
    )
    hits: list[tuple[pathlib.Path, re.Match[str]]] = [
        (path, match)
        for path in sorted(SRC.rglob("*.h"))
        for match in [pattern.search(path.read_text())]
        if match is not None
    ]
    match hits:
        case [(path, found)]:
            text: str = path.read_text()
            return path, found.end(), text.index("}", found.end())
        case _:
            raise SystemExit(f"{name}: {len(hits)} definitions found")


def enumerators(body: str) -> list[str]:
    """Return the enumerator names in an enum body.

    Args:
        body: The text between the enum's braces.

    Returns:
        Each enumerator's name, in order.

    >>> enumerators("A = 0, // first\\n B,\\n C = 2 /* x */")
    ['A', 'B', 'C']
    """
    bare: str = SKIP.sub(" ", body)
    return [
        item.split("=")[0].strip()
        for item in bare.split(",")
        if item.split("=")[0].strip()
    ]


def rewrite_code(text: str, rewrite: re.Pattern[str], replacement: str) -> str:
    """Apply a substitution to the code of a file, skipping literals and comments.

    Args:
        text: The file's text.
        rewrite: The pattern to replace.
        replacement: Its replacement (may use groups).

    Returns:
        The rewritten text.
    """
    pieces: list[str] = []
    last: int = 0
    for skipped in SKIP.finditer(text):
        pieces.append(rewrite.sub(replacement, text[last : skipped.start()]))
        pieces.append(skipped.group(0))
        last = skipped.end()
    pieces.append(rewrite.sub(replacement, text[last:]))
    return "".join(pieces)


def convert(name: str) -> None:
    """Convert one enum and its users.

    Args:
        name: The enum's name.
    """
    definition, body_start, body_end = find_definition(name)
    text: str = definition.read_text()
    names: list[str] = enumerators(text[body_start:body_end])
    text = re.sub(
        rf"^enum {name}\b", f"enum class {name}", text, count=1, flags=re.MULTILINE
    )
    definition.write_text(text)
    uses: re.Pattern[str] = re.compile(
        rf"(?<![\w:.>])({'|'.join(map(re.escape, names))})\b",
    )
    changed: list[str] = []
    for path in sorted([*SRC.rglob("*.cpp"), *SRC.rglob("*.h")]):
        source: str = path.read_text()
        code_only: str = SKIP.sub(" ", source)
        if path == definition:
            head: int = code_only.index(f"enum class {name}")
            end: int = code_only.index("}", head)
            code_only = code_only[:head] + code_only[end:]
        if not uses.search(code_only):
            continue
        match path.suffix:
            case ".cpp":
                line: str = f"using enum {name};\n"
                if line in source:
                    continue
                anchor: re.Match[str] | None = re.search(
                    r"^namespace SMC \{\n", source, re.MULTILINE
                )
                if anchor is None:
                    raise SystemExit(f"{path}: no 'namespace SMC {{' line")
                rest: str = source[anchor.end() :].lstrip("\n")
                if rest.startswith("using enum"):
                    # join the block already there, kept in insertion order
                    block_end: int = rest.index("\n\n")
                    rest = (
                        rest[:block_end] + "\n" + line.rstrip("\n") + rest[block_end:]
                    )
                else:
                    rest = line + "\n" + rest
                source = source[: anchor.end()] + "\n" + rest
            case ".h":
                if path == definition:
                    head_text: int = source.index(f"enum class {name}")
                    body_close: int = source.index("}", head_text)
                    source = source[:body_close] + rewrite_code(
                        source[body_close:], uses, rf"{name}::\1"
                    )
                    source = (
                        rewrite_code(source[:head_text], uses, rf"{name}::\1")
                        + source[head_text:]
                    )
                else:
                    source = rewrite_code(source, uses, rf"{name}::\1")
            case _:
                raise SystemExit(f"{path}: unexpected suffix")
        path.write_text(source)
        changed.append(str(path.relative_to(SRC)))
    print(
        f"{name}: {len(names)} enumerators; {len(changed)} files: {' '.join(changed)}"
    )


if __name__ == "__main__":
    for enum_name in sys.argv[1:]:
        convert(enum_name)
