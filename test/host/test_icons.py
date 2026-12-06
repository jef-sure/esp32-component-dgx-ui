#!/usr/bin/env python3
"""
test_icons.py: the icons dgx-ui brings, icons/ and include/dgx_ui_icons.h. Every name of material_symbols.codepoints has
its DGX_UI_ICON_<NAME>, the UTF-8 of its code, and the header no other; the font has every code, by fontconfig's
fc-query; its license is in the font's names, in LICENSE and in README.md, which names the source's commit; the header
compiles in C under -Wall -Werror, its strings those of the codes; DGX_UI_ICONS_FONT of project_include.cmake names the font,
and its dgx_ui_icons() writes the icons named in UTF-8 and refuses a name of no icon.
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
ICONS = os.path.join(ROOT, "icons")
FONT = os.path.join(ICONS, "MaterialSymbolsRounded-Fill.ttf")
checks = failures = 0


def check(held, what):
    global checks, failures
    checks += 1
    if not held:
        failures += 1
        print("  failed: " + what, file=sys.stderr)


names = []
with open(os.path.join(ICONS, "material_symbols.codepoints"), encoding="utf-8") as lines:
    for line in lines:
        name, code = line.split()
        names.append((name, int(code, 16)))
check(len(names) > 4000 and len({name for name, _ in names}) == len(names), f"the names of the icons, each once: {len(names)}")

with open(os.path.join(ROOT, "include", "dgx_ui_icons.h"), encoding="utf-8") as source:
    header = source.read()
macros = dict(re.findall(r'^#define (DGX_UI_ICON_[A-Z0-9_]+) "((?:\\x[0-9a-f]{2})+)"$', header, re.M))
utf8 = lambda code: "".join(f"\\x{byte:02x}" for byte in chr(code).encode("utf-8"))
wrong = [name for name, code in names if macros.get("DGX_UI_ICON_" + name.upper()) != utf8(code)]
check(not wrong, f"each name its macro, the UTF-8 of its code: {wrong[:5]}")
check(len(macros) == len(names) and header.count("#define ") == len(names), f"the header no other macro: {len(macros)} of {len(names)}")

said = subprocess.run(["fc-query", "--format", "%{charset}\n%{license}\n", FONT], capture_output=True, text=True, timeout=60)
points = set()
for part in said.stdout.split("\n")[0].split():
    first, _, last = part.partition("-")
    points.update(range(int(first, 16), int(last or first, 16) + 1))
missing = [name for name, code in names if code not in points]
check(said.returncode == 0 and not missing, f"the font has every code: {missing[:5]}")
with open(FONT, "rb") as font:
    data = font.read()
check("Apache License, Version 2.0".encode("utf-16-be") in data, "the license in the font's names")
with open(os.path.join(ICONS, "LICENSE"), encoding="utf-8") as text:
    check("Apache License" in text.read(), "LICENSE: the Apache License")
with open(os.path.join(ICONS, "README.md"), encoding="utf-8") as text:
    readme = text.read()
check(re.search(r"commit\s+`[0-9a-f]{40}`", readme) and "What was changed" in readme, "README.md: the source's commit and what was changed")
with open(os.path.join(ROOT, "project_include.cmake"), encoding="utf-8") as text:
    check('set(DGX_UI_ICONS_FONT "${COMPONENT_DIR}/icons/MaterialSymbolsRounded-Fill.ttf")' in text.read(), "DGX_UI_ICONS_FONT names the font")

with tempfile.TemporaryDirectory(prefix="dgx-ui-icons-") as work:
    # dgx_ui_icons() of project_include.cmake, run by cmake -P: a file of the icons named, in UTF-8; a name of no icon refused
    with open(os.path.join(ROOT, "project_include.cmake"), encoding="utf-8") as text:
        cmake = text.read()
    function = cmake[cmake.index("function(dgx_ui_icons"):]
    function = function[:function.index("endfunction()") + len("endfunction()")]
    def icons_call(*names):
        script = os.path.join(work, "icons.cmake")
        with open(script, "w", encoding="utf-8") as out:
            out.write(f'set(DGX_UI_COMPONENT_DIR "{ROOT}")\nset(CMAKE_BINARY_DIR "{work}")\n{function}\n'
                      f'dgx_ui_icons(more {" ".join(names)})\nmessage(STATUS "made ${{more}}")\n')
        return subprocess.run(["cmake", "-P", script], capture_output=True, text=True, timeout=60)
    made = icons_call("wifi", "device_thermostat", "settings")
    with open(os.path.join(work, "dgx_ui_icons", "more.txt"), "rb") as text:
        check(made.returncode == 0 and text.read() == "\ue63e\ue1ff\ue8b8\n".encode(), f"dgx_ui_icons(): the icons named, in UTF-8: {made.stderr[:300]}")
    refused = icons_call("wifi", "no_such_icon")
    check(refused.returncode != 0 and "no_such_icon: no icon of that name" in refused.stderr, f"dgx_ui_icons(): a name of no icon refused: {refused.stderr[:300]}")

    program = os.path.join(work, "icons.c")
    with open(program, "w") as out:
        out.write('#include <stdio.h>\n#include <string.h>\n#include "dgx_ui_icons.h"\n'
                  'int main(void) { return strcmp(DGX_UI_ICON_WIFI, "\\xee\\x98\\xbe") || strcmp(DGX_UI_ICON_DEVICE_THERMOSTAT "!", "\\xee\\x87\\xbf!"); }\n')
    built = subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", os.path.join(ROOT, "include"), program,
                            "-o", os.path.join(work, "icons")], capture_output=True, text=True, timeout=120)
    check(built.returncode == 0, f"the header compiles: {built.stderr[:300]}")
    ran = subprocess.run([os.path.join(work, "icons")], timeout=30) if built.returncode == 0 else None
    check(ran is not None and ran.returncode == 0, "the strings of the header those of the codes, a string literal among others")

if failures:
    sys.exit(f"test_icons.py: {failures} of {checks} checks failed")
print(f"test_icons.py: {checks} checks held")
