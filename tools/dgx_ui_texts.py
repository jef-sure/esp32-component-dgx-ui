#!/usr/bin/env python3
"""
dgx_ui_texts.py <font> <texts file> <stamp> [--icons] {-p <page> [-a <appearance> [-an <its names file>]] | -s <script>}...:
the texts of the pages drawn in one font, for a need of DGX, dgx_font_need(... TEXTS <texts file>). DGX takes every string of a JSON, the
names and the words of a description too; which of them are shown, and in which font, is dgx-ui's to know.

A page is a description of dgx_ui_load.h, and a text is the "text" of a widget. Its style is its "style", or, when it
names none, the first of the page's appearance; it is drawn in the fonts of that style. A font of an appearance is the
need of its name, or, when the appearance has a names file, of the C that file gives it, dgx_font_<need>.

A text whose fonts are not known here goes to every font: one of a page with no appearance, or of a style the appearance
has not, the program's. So does every text to a font no style of the appearances has, the program's to use.

A script of Tcl, -s, makes its widgets and their texts when it runs, so which font draws a text is not known here: each
line of it goes to every font, its comments left out (a line that begins with #, and what follows ;#). It asks for more
letters than are drawn, the names of its commands and variables, and never for fewer.

A font of icons, --icons, takes of those texts their icons alone, the characters of Unicode's private use areas, where
the icons of a font lie: a letter a style draws in another of its fonts, or a text of a style the appearance has not, is
none of its.

The texts file is written only when it changes, so that a page moved about makes no font again; the stamp always. Run
by the rule dgx_ui_texts() of project_include.cmake makes. Its refusals begin with "dgx_ui_texts.py:".
"""
import json
import os
import re
import sys

NEED = re.compile(r"&?dgx_font_([A-Za-z_][A-Za-z0-9_]*)")


def fail(text):
    sys.exit("dgx_ui_texts.py: " + text)


def read_json(path):
    try:
        with open(path, encoding="utf-8-sig") as source:
            value = json.load(source)
    except (OSError, ValueError, RecursionError) as error:
        fail(f"{path}: {error}")
    if not isinstance(value, dict):
        fail(f"{path}: not an object")
    return value


def fonts_named(path):
    """The fonts of an appearance's names file: {the name: its C}, a line `font <name> [<C>]`."""
    fonts = {}
    if path:
        try:
            with open(path, encoding="utf-8-sig") as source:
                lines = source.read().splitlines()
        except (OSError, ValueError) as error:
            fail(f"{path}: {error}")
        for line in lines:
            words = line.split("#")[0].split()
            if len(words) >= 2 and words[0] == "font":
                fonts[words[1]] = words[2] if len(words) > 2 else f"dgx_font_{words[1]}"
    return fonts


def styles_of(appearance, names):
    """The styles of an appearance: {the name: the needs of its fonts}; None among them, a font of other C."""
    styles = {}
    for name, style in (appearance.get("styles") or {}).items() if isinstance(appearance.get("styles"), dict) else ():
        variants = style.get("fonts") if isinstance(style, dict) else None
        needs = set()
        for variant in variants if isinstance(variants, list) else ():
            font = variant.get("font") if isinstance(variant, dict) else variant
            if isinstance(font, str):
                need = NEED.fullmatch(names.get(font, f"dgx_font_{font}"))
                needs.add(need.group(1) if need else None)
        styles[name] = needs
    return styles


def texts_of(node):
    """The texts of a widget and of those in it: (the text, the style it names or None)."""
    if isinstance(node, dict):
        if isinstance(node.get("text"), str):
            style = node.get("style")
            yield node["text"], style if isinstance(style, str) else None
        children = node.get("children")
        for child in children if isinstance(children, list) else ():
            yield from texts_of(child)


def texts_in_font(font, pages):
    """The texts of the pages, [(a page, the styles of its appearance)], that go to the font, in their order."""
    used = any(font in needs for _, styles in pages for needs in styles.values())
    texts = []
    for page, styles in pages:
        first = next(iter(styles), None)
        for text, style in texts_of(page.get("tree")):
            needs = styles.get(first if style is None else style)
            if not used or needs is None or font in needs or None in needs:
                texts.append(text)
    return texts


# the private use areas of Unicode, where the icons of a font lie
PRIVATE = re.compile("[\ue000-\uf8ff\U000f0000-\U000ffffd\U00100000-\U0010fffd]")


def script_lines(path):
    """The lines of a script of Tcl but its comments and the empty ones."""
    try:
        with open(path, encoding="utf-8-sig") as source:
            lines = source.read().splitlines()
    except (OSError, ValueError) as error:
        fail(f"{path}: {error}")
    kept = []
    for line in lines:
        if line.lstrip().startswith("#"):
            continue
        line = line.split(";#")[0]
        if line.strip():
            kept.append(line.strip())
    return kept


def icons_of(texts):
    """Of each text its icons alone, the texts of none left out."""
    return [icons for icons in ("".join(PRIVATE.findall(text)) for text in texts) if icons]


def main(args):
    if len(args) < 3:
        fail("dgx_ui_texts.py <font> <texts file> <stamp> [--icons] {-p <page> [-a <appearance> [-an <its names file>]] | -s <script>}...")
    font, out, stamp, words = args[0], args[1], args[2], args[3:]
    icons = words[:1] == ["--icons"]
    words = words[1:] if icons else words
    asked = []
    for option, value in zip(words[::2], words[1::2]):
        if option in ("-p", "-s"):
            asked.append({option: value})
        elif option in ("-a", "-an") and asked:
            asked[-1][option] = value
        else:
            fail(f"{option}: not understood")
    if len(words) % 2:
        fail(f"{words[-1]}: an option with no value")
    pages, lines = [], []
    for one in asked:
        if "-s" in one:
            lines += script_lines(one["-s"])
            continue
        styles = styles_of(read_json(one["-a"]), fonts_named(one.get("-an"))) if "-a" in one else {}
        pages.append((read_json(one["-p"]), styles))
    texts = texts_in_font(font, pages) + lines  # the pages' texts, then the scripts' lines
    made = "".join(text + "\n" for text in (icons_of(texts) if icons else texts)).encode("utf-8", "replace")
    old = None
    if os.path.exists(out):
        with open(out, "rb") as source:
            old = source.read()
    if made != old:
        with open(out, "wb") as target:
            target.write(made)
    with open(stamp, "wb"):
        pass
    os.utime(stamp)


if __name__ == "__main__":
    main(sys.argv[1:])
