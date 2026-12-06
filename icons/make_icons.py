#!/usr/bin/env python3
"""
make_icons.py <MaterialSymbolsRounded[FILL,GRAD,opsz,wght].ttf> <its .codepoints>: the icons of dgx-ui made of the
variable font of Material Symbols Rounded, as google/material-design-icons gives it in variablefont/.

It writes, beside this file:
- MaterialSymbolsRounded-Fill.ttf: the instance of FILL 1, wght 400, GRAD 0, opsz 48, a static font of the filled
  icons; its glyphs taken by their codepoints alone, the ligatures (GSUB) and the hinting left out, as DGX draws a glyph
  by its code; the license written into the names 13 and 14 of its name table, which the variable font has not;
- material_symbols.codepoints: "<name> <hex>" of every icon the font has, as the source names them;
and include/dgx_ui_icons.h of the component: DGX_UI_ICON_<NAME>, the UTF-8 of each icon, for a program's texts.

Needs fontTools (pip install fonttools). Run it again when the source font changes, and say its commit in README.md.
"""
import os
import re
import sys

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

HERE = os.path.dirname(os.path.abspath(__file__))
HEADER = os.path.join(HERE, "..", "include", "dgx_ui_icons.h")
FONT = os.path.join(HERE, "MaterialSymbolsRounded-Fill.ttf")
NAMES = os.path.join(HERE, "material_symbols.codepoints")
AXES = {"FILL": 1, "wght": 400, "GRAD": 0, "opsz": 48}
LICENSE = "Licensed under the Apache License, Version 2.0"
LICENSE_URL = "https://www.apache.org/licenses/LICENSE-2.0"
CHANGED = ("Made by make_icons.py of dgx-ui from the variable font of Material Symbols Rounded: the instance FILL 1, "
           "wght 400, GRAD 0, opsz 48; the ligatures and the hinting left out; the license written into the names.")


def icons_of(path):
    """The icons the source names: [(name, code)], in its order."""
    found = []
    with open(path, encoding="utf-8") as lines:
        for line in lines:
            words = line.split()
            if len(words) == 2 and re.fullmatch(r"[a-z0-9_]+", words[0]) and re.fullmatch(r"[0-9a-f]{4,5}", words[1]):
                found.append((words[0], int(words[1], 16)))
    return found


def font_of(source):
    """The static font of the filled icons, its glyphs by codepoint alone, its license in its names."""
    font = instancer.instantiateVariableFont(TTFont(source), AXES)
    options = subset.Options()
    options.layout_features = []
    options.hinting = False
    options.notdef_outline = True
    options.name_IDs = ["*"]
    options.name_languages = ["*"]
    options.name_legacy = True
    cutter = subset.Subsetter(options)
    cutter.populate(unicodes=font.getBestCmap().keys())
    cutter.subset(font)
    names = font["name"]
    for platform, encoding, language in ((3, 1, 0x409), (1, 0, 0)):
        names.setName(LICENSE, 13, platform, encoding, language)
        names.setName(LICENSE_URL, 14, platform, encoding, language)
        names.setName(CHANGED, 10, platform, encoding, language)
    return font


def utf8_of(code):
    """The bytes of a code in UTF-8, as a string of C."""
    return "".join(f"\\x{byte:02x}" for byte in chr(code).encode("utf-8"))


def header_of(icons):
    """include/dgx_ui_icons.h."""
    lines = ["#pragma once",
             "/*",
             " * dgx_ui_icons.h",
             " *",
             " *  The icons of Material Symbols Rounded, filled, that dgx-ui brings in icons/: each a character of the",
             " *  font, its UTF-8 here by the name the source gives it. A text in a style whose font is made of",
             " *  DGX_UI_ICONS_FONT draws it: dgx_ui_text_set(ui, i, DGX_UI_ICON_WIFI). Made by icons/make_icons.py:",
             " *  do not edit.",
             " *",
             " *  Material Symbols: Copyright Google LLC, licensed under the Apache License, Version 2.0 (icons/LICENSE).",
             " */",
             ""]
    seen = set()
    for name, code in icons:
        macro = "DGX_UI_ICON_" + name.upper()
        if macro in seen:
            continue
        seen.add(macro)
        lines.append(f'#define {macro} "{utf8_of(code)}"')
    return "\n".join(lines) + "\n"


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    font = font_of(sys.argv[1])
    held = set(font.getBestCmap())
    icons = [(name, code) for name, code in icons_of(sys.argv[2]) if code in held]
    font.save(FONT)
    with open(NAMES, "w", encoding="utf-8", newline="\n") as out:
        out.writelines(f"{name} {code:x}\n" for name, code in icons)
    with open(HEADER, "w", encoding="utf-8", newline="\n") as out:
        out.write(header_of(icons))
    print(f"{len(icons)} icons; {os.path.getsize(FONT)} bytes of font")


if __name__ == "__main__":
    main()
