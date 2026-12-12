"""Convert smc/data/gui from CEGUI 0.7's file formats to CEGUI 0.8's.

    python3 tasks/adhoc/smc-cegui-0.8-port/convert_gui_data.py

The rules are the ones CEGUI's editor CEED applies in its compatibility layers
(ceed/compatibility/*/cegui.py, GPLv3, read at github.com/kdavison/ceed-mirror commit
1949842): layout 3 -> 4, imageset 1 -> 2, font 2 -> 3, scheme 4 -> 5 and looknfeel
6 -> 7. They are written out here rather than run from CEED, which is Python 2 and
imports its Qt editor around them. Where a layer had a bug (the imageset layer deletes
"xOffset" after renaming "XOffset") this does what the layer meant.

Comments in the files are kept; layout and indentation become CEED's (four spaces).
A file whose root element already carries its 0.8 version is left alone, so a second
run changes nothing.
"""

import pathlib
import subprocess
from collections.abc import Callable
from xml.etree import ElementTree

GUI: pathlib.Path = (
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
    / "data"
    / "gui"
)

# 0.7 property names that 0.8 renamed (layouts and looknfeels alike)
PROPERTY_RENAMES: dict[str, str] = {
    "ZOrderChangeEnabled": "ZOrderingEnabled",
    "MouseButtonDownAutoRepeat": "MouseAutoRepeatEnabled",
    "CustomTooltipType": "TooltipType",
    "Tooltip": "TooltipText",
    "RiseOnClick": "RiseOnClickEnabled",
    "UnifiedAreaRect": "Area",
    "UnifiedPosition": "Position",
    "UnifiedXPosition": "XPosition",
    "UnifiedYPosition": "YPosition",
    "UnifiedSize": "Size",
    "UnifiedWidth": "Width",
    "UnifiedHeight": "Height",
    "UnifiedMinSize": "MinSize",
    "UnifiedMaxSize": "MaxSize",
    # not in CEED's list; 0.8's Editbox and MultiLineEditbox call it MaxTextLength
    "MaxEditTextLength": "MaxTextLength",
}


def lower_first(element: ElementTree.Element, *names: str) -> None:
    """Rename each attribute Name to name (0.8 attributes start lower-case).

    Args:
        element: The element whose attributes to rename.
        *names: The attribute names, spelled with their 0.8 (lower-case) initial.
    """
    for name in names:
        old: str = name[0].upper() + name[1:]
        if old in element.attrib:
            element.set(name, element.attrib.pop(old))


def image_name(value: str) -> str:
    """Turn a 0.7 image reference into a 0.8 image name.

    Args:
        value: "set:Imageset image:Image".

    Returns:
        "Imageset/Image".

    Raises:
        ValueError: If the value is not a 0.7 image reference.
    """
    imageset, separator, image = value.partition("image:")
    if not separator or not imageset.strip().startswith("set:"):
        raise ValueError(f"not a 0.7 image reference: {value!r}")
    return f"{imageset.strip()[4:].strip()}/{image.strip()}"


def transform_properties(
    element: ElementTree.Element,
    window_type: str,
    name_attribute: str,
    value_attribute: str,
) -> None:
    """Rename an element's Property children and convert image-valued ones.

    Args:
        element: A Window, WidgetLook or Child.
        window_type: Its widget type (decides which properties are images).
        name_attribute: The attribute holding a property's name.
        value_attribute: The attribute holding a property's value.
    """
    for prop in element.findall("Property"):
        name: str = PROPERTY_RENAMES.get(
            prop.get(name_attribute, ""), prop.get(name_attribute, "")
        )
        if name:
            prop.set(name_attribute, name)
        explicit: dict[str, set[str]] = {
            "StaticImage": {"Image"},
            "ImageButton": {"NormalImage", "HoverImage", "PushedImage"},
            "ListHeaderSegment": {"MovingCursorImage", "SizingCursorImage"},
        }
        kind: str | None = next(
            (kind for kind in explicit if window_type.endswith(kind)), None
        )
        value: str | None = prop.get(value_attribute, prop.text)
        match kind:
            case str() if name in explicit[kind] and value is not None:
                prop.set(value_attribute, image_name(value))
            case None if (
                window_type.endswith("FrameWindow")
                and name.endswith("SizingCursorImage")
                and value is not None
            ):
                prop.set(value_attribute, image_name(value))
            case None if (
                not window_type.endswith("FrameWindow")
                and name.endswith("Image")
                and value is not None
            ):
                # a guess, as CEED makes it: a property named *Image is likely one
                try:
                    prop.set(value_attribute, image_name(value))
                except ValueError:
                    pass
            case _:
                pass


def convert_window(window: ElementTree.Element) -> None:
    """Convert one layout Window (and its children) to layout version 4.

    Args:
        window: A Window or AutoWindow element.
    """
    for layout_import in window.findall("LayoutImport"):
        lower_first(layout_import, "filename", "resourceGroup")
        layout_import.attrib.pop("Prefix", None)
    transform_properties(window, window.get("Type", ""), "Name", "Value")
    for prop in window.findall("Property"):
        lower_first(prop, "name", "value")
    for event in window.findall("Event"):
        lower_first(event, "name", "function")
    for child in window.findall("Window"):
        convert_window(child)
    for auto_window in window.iter("AutoWindow"):
        if "NameSuffix" in auto_window.attrib:
            auto_window.set("namePath", auto_window.attrib.pop("NameSuffix"))
    for auto_window in window.findall("AutoWindow"):
        convert_window(auto_window)
    lower_first(window, "name", "type")


def relative_names(window: ElementTree.Element, leading: str = "") -> None:
    """Make window names relative to their parent (0.8 forbids "/" in a name).

    Args:
        window: A Window element.
        leading: The parent's full 0.7 name.
    """
    name: str = window.get("Name", "")
    full: str = name
    if leading and name.startswith(leading + "/"):
        name = name[len(leading) + 1 :]
        full = leading + "/" + name
    for child in window.findall("Window"):
        relative_names(child, full)
    window.set("Name", name.rpartition("/")[2])


def layout(root: ElementTree.Element) -> None:
    """Convert a layout to version 4.

    Args:
        root: The GUILayout element.
    """
    root.set("version", "4")
    root.attrib.pop("Parent", None)
    for window in root.findall("Window"):
        relative_names(window)
        convert_window(window)


def imageset(root: ElementTree.Element) -> None:
    """Convert an imageset to version 2.

    Args:
        root: The Imageset element.
    """
    root.set("version", "2")
    lower_first(
        root,
        "imagefile",
        "resourceGroup",
        "name",
        "nativeHorzRes",
        "nativeVertRes",
        "autoScaled",
    )
    for image in root.findall("Image"):
        lower_first(
            image, "name", "xPos", "yPos", "width", "height", "xOffset", "yOffset"
        )


def font(root: ElementTree.Element) -> None:
    """Convert a font to version 3.

    Args:
        root: The Font element.
    """
    root.set("version", "3")
    lower_first(
        root,
        "name",
        "filename",
        "resourceGroup",
        "type",
        "size",
        "nativeHorzRes",
        "nativeVertRes",
        "autoScaled",
        "antiAlias",
        "lineScaling",
    )
    for mapping in root.findall("Mapping"):
        lower_first(mapping, "codepoint", "image", "horzAdvance")


def scheme(root: ElementTree.Element) -> None:
    """Convert a scheme to version 5.

    Args:
        root: The GUIScheme element.
    """
    root.set("version", "5")
    lower_first(root, "name")
    for tag in ("Imageset", "ImagesetFromFile", "Font", "LookNFeel"):
        for element in root.findall(tag):
            lower_first(element, "name", "filename", "resourceGroup")
    for window_set in root.findall("WindowSet"):
        lower_first(window_set, "filename")
        for factory in window_set.findall("WindowFactory"):
            lower_first(factory, "name")
    for renderer_set in root.findall("WindowRendererSet"):
        lower_first(renderer_set, "filename")
        if renderer_set.get("filename") == "CEGUIFalagardWRBase":
            renderer_set.set("filename", "CEGUICoreWindowRendererSet")
        for factory in renderer_set.findall("WindowRendererFactory"):
            lower_first(factory, "name")
    for alias in root.findall("WindowAlias"):
        lower_first(alias, "alias", "target")
        if alias.get("target") == "CEGUI/Checkbox":
            alias.set("target", "CEGUI/ToggleButton")
    for mapping in root.findall("FalagardMapping"):
        lower_first(
            mapping, "windowType", "targetType", "renderer", "lookNFeel", "renderEffect"
        )
        if mapping.get("targetType") == "CEGUI/Checkbox":
            mapping.set("targetType", "CEGUI/ToggleButton")
        renderer: str | None = mapping.get("renderer")
        if renderer == "Falagard/SystemButton":
            # 0.8 has no SystemButton renderer
            renderer = "Falagard/Button"
        if renderer is not None and renderer.startswith("Falagard/"):
            mapping.set("renderer", "Core/" + renderer.removeprefix("Falagard/"))


def operator_dim(dim: ElementTree.Element) -> ElementTree.Element:
    """Turn "dim with a DimOperator tail" into an OperatorDim tree.

    Looknfeel 6 writes x + y as <X><DimOperator op="Add"><Y/></DimOperator></X>;
    looknfeel 7 writes it as <OperatorDim op="Add"><X/><Y/></OperatorDim>.

    Args:
        dim: A dimension element, possibly holding a DimOperator.

    Returns:
        The element to put in dim's place.
    """
    operator: ElementTree.Element | None = dim.find("DimOperator")
    if operator is None:
        return dim
    dim.remove(operator)
    dim.text = None
    tail: ElementTree.Element | None = operator[-1] if len(operator) else None
    result: ElementTree.Element = ElementTree.Element("OperatorDim", operator.attrib)
    result.tail = dim.tail
    result.append(dim)
    if tail is not None:
        result.append(operator_dim(tail))
    return result


def replace_operator_dims(element: ElementTree.Element) -> None:
    """Replace, below element, every dimension holding a DimOperator.

    Args:
        element: The subtree to rewrite in place.
    """
    for index, child in enumerate(list(element)):
        if child.find("DimOperator") is not None:
            element[index] = operator_dim(child)
        replace_operator_dims(element[index])


def looknfeel(root: ElementTree.Element) -> None:
    """Convert a looknfeel to version 7.

    Args:
        root: The Falagard element.
    """
    root.set("version", "7")
    for element in [*root.iter("Image"), *root.iter("ImageDim")]:
        element.set(
            "name", element.attrib.pop("imageset") + "/" + element.attrib.pop("image")
        )
    for element in root.iter("Image"):
        if "type" in element.attrib:
            element.set("component", element.attrib.pop("type"))
    replace_operator_dims(root)
    for section in root.iter("ImagerySection"):
        if section.get("name") == "Carat":
            section.set("name", "Caret")
    for widget in root.iter("WidgetLook"):
        transform_properties(widget, widget.get("name", ""), "name", "value")
        for child in widget.iter("Child"):
            transform_properties(child, child.get("type", ""), "name", "value")


CONVERTERS: dict[str, tuple[str, Callable[[ElementTree.Element], None]]] = {
    ".layout": ("4", layout),
    ".imageset": ("2", imageset),
    ".font": ("3", font),
    ".scheme": ("5", scheme),
    ".looknfeel": ("7", looknfeel),
}


def indent(element: ElementTree.Element, level: int = 0) -> None:
    """Indent an element tree in place by four spaces a level, as CEED does.

    Args:
        element: The element to indent.
        level: Its depth in the tree.
    """
    newline: str = "\n" + level * "    "
    if len(element):
        if not element.text or not element.text.strip():
            element.text = newline + "    "
        for child in element:
            indent(child, level + 1)
            if not child.tail or not child.tail.strip():
                child.tail = newline + "    "
        if not element[-1].tail or not element[-1].tail.strip():
            element[-1].tail = newline
    elif level and (not element.tail or not element.tail.strip()):
        element.tail = newline


def main() -> None:
    """Convert every GUI data file not already in its 0.8 format."""
    for path in sorted(GUI.rglob("*")):
        if path.suffix not in CONVERTERS:
            continue
        version, convert = CONVERTERS[path.suffix]
        parser: ElementTree.XMLParser = ElementTree.XMLParser(
            target=ElementTree.TreeBuilder(insert_comments=True)
        )
        root: ElementTree.Element = ElementTree.fromstring(
            path.read_bytes(), parser=parser
        )
        if root.get("version") == version:
            continue
        convert(root)
        indent(root)
        ElementTree.ElementTree(root).write(
            path, encoding="UTF-8", xml_declaration=True
        )
        with path.open("a", encoding="utf-8") as out:
            out.write("\n")
        print("converted", path.relative_to(GUI))


if __name__ == "__main__":
    main()
