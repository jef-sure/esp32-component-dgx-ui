#!/usr/bin/env python3
"""
dgx_ui_c.py <DGX directory> <directory>: dgx_ui_c built for the computer into <directory>, the one way it is built.

The tool is tools/dgx_ui_c.c, its reading of the names a description is read on in a source of its own,
tools/dgx_ui_names.c, and ten sources of dgx-ui's src/ (the tree, its text boxes, rectangles and messages, the loader
of pages and of appearances, their reader of JSON, what they share, the descriptions of the draws' parameters, and the
scrolling box's behaviour beside its description),
compiled against dgx-ui's include/ and src/ and DGX's include/ and host/stubs/, which DGX's package
carries for its build on a computer: no source of DGX, no library but C's. The words of the library's looks, which a
description may name with no names file, are read from include/dgx_ui_paint.h and include/dgx_ui_chart.h into library_looks.h; the library's
draws and the types of their parameters from src/dgx_ui_params.c and src/dgx_ui_scroll.c into library_draws.h; the
names of DGX's colours, in their order, from DGX's include/dgx_colors.h into library_colors.h, whose values the tool
takes from DGX's own macros.

The compiler is the computer's, as DGX's font2c is built: $CC unless it is a chip's, else cc (gcc on Windows), with a
PATH that does not lead to the chips' tools first. Run by the rule project_include.cmake makes once for a project, and
by tools/Makefile. Its refusals begin with "dgx_ui_c.py:", the tool's with "dgx_ui_c:".
"""
import os
import re
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
SOURCES = [os.path.join(TOOLS, "dgx_ui_c.c"), os.path.join(TOOLS, "dgx_ui_names.c")] + [os.path.join(ROOT, "src", name) for name in
                                                 ("dgx_ui.c", "dgx_ui_text.c", "dgx_ui_rect.c", "dgx_ui_msg.c", "dgx_ui_load.c", "dgx_ui_tick.c", "dgx_ui_json.c", "dgx_ui_read.c",
                                                  "dgx_ui_appearance.c", "dgx_ui_params.c", "dgx_ui_scroll.c")]


def fail(text):
    sys.exit("dgx_ui_c.py: " + text)


def library_looks():
    """LOOK(word) for each look of the library: the names of the declarations `extern const dgx_ui_look_t ...;`"""
    text = ""
    for name in ("dgx_ui_paint.h", "dgx_ui_chart.h"):  # the chart's look in its own header, beside its data
        with open(os.path.join(ROOT, "include", name), encoding="utf-8") as header:
            text += header.read()
    words = set()
    for declaration in re.findall(r"^extern const dgx_ui_look_t [^;]*;", text, re.M):
        words.update(word for word in re.findall(r"dgx_ui_look_([a-z0-9_]+)", declaration) if word != "t")
    if not words:
        fail("no look of the library's found in include/dgx_ui_paint.h")
    return "".join(f"LOOK({word})\n" for word in sorted(words))


def library_draws():
    """DRAW(word, type) for each draw of the library described in src/dgx_ui_params.c and src/dgx_ui_scroll.c, the type of its parameters empty
    for one of none; COUNT(type, member, count) for each list of bands, the member that holds their count; SHAPED(word) for each draw
    whose looks carry a shape, dgx_ui_shape_<word>; BEHAVED(word) for each whose looks carry a behaviour, dgx_ui_<word>_behavior"""
    text = ""
    for name in ("dgx_ui_params.c", "dgx_ui_scroll.c"):  # the scrolling box's description beside its behaviour
        with open(os.path.join(ROOT, "src", name), encoding="utf-8") as source:
            text += source.read()
    draws = re.findall(r"^const dgx_ui_params_t dgx_ui_params_(\w+)\s*=\s*(?:DGX_UI_PARAMS(?:_WITH_BEHAVIOR_SHAPE|_WITH_BEHAVIOR|_WITH_SHAPE)?\((\w+),|\{)", text, re.M)
    lines = [f"DRAW({word}, {kind})\n" for word, kind in draws if word not in ("text_style", "font_variant")]
    lines += [f"COUNT({kind}, {member}, {count})\n" for kind, member, count in re.findall(r"DGX_UI_BANDS_FIELD\((\w+), (\w+), (\w+)\)", text)]
    lines += [f"SHAPED({word})\n" for word in re.findall(r"^const dgx_ui_params_t dgx_ui_params_(\w+)\s*=\s*DGX_UI_PARAMS_WITH(?:_BEHAVIOR)?_SHAPE\(", text, re.M)]
    lines += [f"BEHAVED({word})\n" for word in re.findall(r"^const dgx_ui_params_t dgx_ui_params_(\w+)\s*=\s*DGX_UI_PARAMS_WITH_BEHAVIOR(?:_SHAPE)?\(", text, re.M)]
    if len(lines) < 19:
        fail("the draws of the library not found in src/dgx_ui_params.c and src/dgx_ui_scroll.c")
    return "".join(lines)


COLOR_LINE = re.compile(r"#define DGX_([A-Z0-9]+)\(rgb_func\) rgb_func\((\d+), (\d+), (\d+)\)\s*$")


def library_colors(header_path):
    """COLOR(NAME) for each colour of DGX's dgx_colors.h, in its order: each line that takes rgb_func is one, of the
    form the preview reads too; a macro of another kind in the header is no colour and is passed over"""
    with open(header_path, encoding="utf-8") as header:
        lines = header.read().splitlines()
    names = []
    for number, line in enumerate(lines, 1):
        if not re.match(r"\s*#\s*define\s+DGX_\w+\s*\(\s*rgb_func\s*\)", line):
            continue
        found = COLOR_LINE.match(line)
        if not found:
            fail(f"{header_path}:{number}: a colour not of the form #define DGX_<NAME>(rgb_func) rgb_func(r, g, b): {line.strip()}")
        names.append(found.group(1))
    if not names:
        fail(f"no colour by its name found in {header_path}")
    return "".join(f"COLOR({name})\n" for name in names)


def write_if_other(path, text):
    old = None
    if os.path.exists(path):
        with open(path, encoding="utf-8") as made:
            old = made.read()
    if old != text:
        with open(path, "w", encoding="utf-8") as made:
            made.write(text)


def main():
    if len(sys.argv) != 3:
        fail("dgx_ui_c.py <DGX directory> <directory>")
    dgx, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    for needed in ("include", os.path.join("host", "stubs")):
        if not os.path.isdir(os.path.join(dgx, needed)):
            fail(f"no {needed} in {dgx}: not a DGX component")
    os.makedirs(out, exist_ok=True)
    write_if_other(os.path.join(out, "library_looks.h"), library_looks())
    write_if_other(os.path.join(out, "library_draws.h"), library_draws())
    write_if_other(os.path.join(out, "library_colors.h"), library_colors(os.path.join(dgx, "include", "dgx_colors.h")))
    # the computer's compiler with the computer's tools: inside an ESP-IDF build the PATH leads to the chips' tools first
    env = dict(os.environ, PATH=os.pathsep.join(p for p in os.environ.get("PATH", "").split(os.pathsep) if ".espressif" not in p))
    compiler = os.environ.get("CC", "")
    if not compiler or ".espressif" in compiler or "-esp" in os.path.basename(compiler):  # a CC of a chip is no use here
        compiler = "gcc" if os.name == "nt" else "cc"
    binary = os.path.join(out, "dgx_ui_c.exe" if os.name == "nt" else "dgx_ui_c")
    stubs = os.path.join(dgx, "host", "stubs")
    command = [compiler, "-O2", "-std=gnu11", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wno-sign-compare", "-DDGX_UI_PARTS_BY_NAME",
               "-I" + os.path.join(ROOT, "include"), "-I" + os.path.join(ROOT, "src"), "-I" + os.path.join(dgx, "include"), "-I" + stubs,
               "-include", os.path.join(stubs, "esp_log.h"), "-I" + out, "-o", binary + ".new"] + SOURCES + [
                   os.path.join(dgx, "src", "vscreen", "image_file.c")]  # DGX's reader of its files of pictures, which the made C names
    try:
        run = subprocess.run(command, capture_output=True, text=True, env=env)
    except OSError:
        fail(f"no C compiler of the computer ({compiler}; set CC to another) to build dgx_ui_c with")
    if run.returncode:
        fail("dgx_ui_c failed to build:\n" + run.stderr.strip())
    if run.stderr.strip():
        print(run.stderr.strip(), file=sys.stderr)
    os.replace(binary + ".new", binary)


if __name__ == "__main__":
    main()
