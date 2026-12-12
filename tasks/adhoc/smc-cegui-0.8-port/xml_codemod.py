"""Move smc/src from CEGUI's XML classes to the game's own (core/xml.h).

    python3 tasks/adhoc/smc-cegui-0.8-port/xml_codemod.py

Rewrites, in every .cpp and .h under smc/src:

- the types: CEGUI::XMLAttributes -> cXml_Attributes, CEGUI::XMLSerializer ->
  cXml_Serializer, CEGUI::XMLHandler -> cXml_Handler;
- the handler overrides' element parameter, const CEGUI::String& -> const
  std::string&;
- each parseXMLFile call -> Parse_Xml_File(*this, <file>), dropping the schema
  argument (the expat parser never read it) and collapsing the _WIN32 copy, whose
  only difference was a utf8 cast that Parse_Xml_File now does itself;
- the four CEGUIXML*.h includes -> one #include of core/xml.h.

The residue (CEGUI::String values passed where std::string is now wanted, the catch
blocks) is fixed by hand, from the compiler's list. A second run changes nothing.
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

TYPES: list[tuple[str, str]] = [
    ("CEGUI::XMLAttributes", "cXml_Attributes"),
    ("CEGUI::XMLSerializer", "cXml_Serializer"),
    ("CEGUI::XMLHandler", "cXml_Handler"),
]
ELEMENT_PARAMETER: re.Pattern[str] = re.compile(
    r"(element(?:Start|End)\(\s*)const CEGUI::String& element"
)
PARSE_CALL: re.Pattern[str] = re.compile(
    r"CEGUI::System::getSingleton\(\)\.getXMLParser\(\)->parseXMLFile\(\s*"
    r"\*this,\s*(?:\(const CEGUI::utf8\*\))?([^,]+?),[^;]*?\);"
)
FIXME: str = (
    "// fixme : Workaround for std::string to CEGUI::String utf8 conversion. "
    "Check again if CEGUI 0.8 works with std::string utf8\n"
)
WINDOWS_COPY: re.Pattern[str] = re.compile(
    r"#ifdef _WIN32\n([ \t]*)(Parse_Xml_File\([^;]*;)\n#else\n[ \t]*\2\n#endif\n"
)
XML_INCLUDE: re.Pattern[str] = re.compile(
    r'#include "CEGUIXML(?:Attributes|Handler|Parser|Serializer)\.h"\n'
)


def rewrite(text: str, include: str) -> str:
    """Rewrite one file.

    Args:
        text: The file's text.
        include: The #include line for core/xml.h, relative to the file.

    Returns:
        The rewritten text.
    """
    for old, new in TYPES:
        text = text.replace(old, new)
    text = ELEMENT_PARAMETER.sub(r"\1const std::string& element", text)
    text = PARSE_CALL.sub(r"Parse_Xml_File(*this, \1);", text)
    text = WINDOWS_COPY.sub(r"\1\2\n", text)
    if "Parse_Xml_File(" in text:
        text = text.replace(FIXME, "")
    first: re.Match[str] | None = XML_INCLUDE.search(text)
    if first is not None:
        text = (
            text[: first.start()] + include + XML_INCLUDE.sub("", text[first.start() :])
        )
    return text


def main() -> None:
    """Rewrite every file under smc/src except core/xml.*."""
    for path in sorted([*SRC.rglob("*.cpp"), *SRC.rglob("*.h")]):
        if path.parent == SRC / "core" and path.stem == "xml":
            continue
        relative: str = os.path.relpath(SRC / "core" / "xml.h", path.parent)
        text: str = path.read_text()
        new: str = rewrite(text, f'#include "{relative}"\n')
        if new != text:
            path.write_text(new)
            print("rewrote", path.relative_to(SRC))


if __name__ == "__main__":
    main()
