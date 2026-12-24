#!/usr/bin/env python3
"""A page of JSON, as the builder writes it, made a procedure of Tcl for the commands of dgx-ui (src/tcl/): the page loaded
by dgx-ui as it loads one (the command page), and each widget of an "id" taken up by the command of its kind with -id,
its path the id's (".room" of "room"), its "value" bound to the global variable of that name (-variable), the "mark" of
a ring too (-mark), its "on_event" answered by the procedure of that name (-command), with its "ctx" before the value as
the procedure's words.

    dgx_ui_tcl_page.py <page.json> <out.tcl> [<appearance.json>]

The procedure is named by the page's "name", else by its file. The appearance, when given, tells a dial from a ring:
a widget of DGX_UI_OWN whose look draws ring_dial is a scale, any other a progressbar. A handler of a label, a box or a
progressbar, which has no -command (the ticks of "tick_ms"), is left to the script, said in a comment. A chart, a widget
of "data" and "series", has its values named to page, empty: the script takes it up with chart -id and gives them their
-count, as the comment the procedure has for it says, for only the program knows how many places they are. A widget with
a value or a handler and no id cannot be taken up, and is refused, as is a page that is no JSON."""

import json
import os
import re
import sys

# the kinds of the builder's JSON and the commands of the set that take them up; the others are left in the page
COMMANDS = {"box": "box", "frame": "box", "label": "label", "button": "button", "switch": "checkbutton", "slider": "scale", "radio": "radiobutton"}
# the draws whose looks work their widget themselves: their widget is a scale
WORKED = {"ring_dial"}
# the commands that run a -command: a button's is a script, the others' a callback with the value as its last word
COMMANDED = {"button", "checkbutton", "scale", "radiobutton"}
VALUED = {"checkbutton", "scale", "progressbar", "radiobutton"}


def fail(text):
    sys.exit(f"dgx_ui_tcl_page.py: {text}")


def quoted(text):
    """A text as one word of Tcl, between quotes: nothing in it substituted"""
    return '"' + re.sub(r'([\\"$\[\]])', r"\\\1", text).replace("\n", "\\n") + '"'


def command_of(widget, looks):
    kind = widget.get("kind", "box")
    if kind == "own":
        draw = looks.get(widget.get("look"), {}).get("draw")
        return "scale" if draw in WORKED else "progressbar"
    return COMMANDS.get(kind)


def main():
    if len(sys.argv) not in (3, 4):
        fail("usage: dgx_ui_tcl_page.py <page.json> <out.tcl> [<appearance.json>]")
    page_path, out_path = sys.argv[1], sys.argv[2]
    try:
        with open(page_path, encoding="utf-8") as source:
            page = json.load(source)
        looks = {}
        if len(sys.argv) == 4:
            with open(sys.argv[3], encoding="utf-8") as source:
                looks = json.load(source).get("looks", {})
    except (OSError, ValueError) as error:
        fail(f"{error}")
    if not isinstance(page, dict) or "tree" not in page:
        fail(f"{page_path}: no page: no \"tree\"")
    name = re.sub(r"\W", "_", page.get("name") or os.path.splitext(os.path.basename(page_path))[0])
    values, ids, handlers, charts, lines = [], [], [], [], []

    def add(names, word):
        if word not in names:
            names.append(word)

    def walk(widget):
        word = widget.get("id")
        value, handler, ctx = widget.get("value"), widget.get("on_event"), widget.get("ctx")
        mark = widget.get("mark")
        for place in (value, mark):
            if place:
                add(values, place)
        if handler:
            add(handlers, handler)
        if word:
            add(ids, word)
        data = widget.get("data")
        if data:  # a chart: its values named to page, taken up by the script with their count
            add(charts, data)
            if word:
                path = "." + re.sub(r"[^A-Za-z0-9_]", "_", word)
                lines.append(f"    # {word}: a chart of the values {data}, the script's to take up: chart {path} -id {word} -count <places>")
            return
        command = command_of(widget, looks)
        if (value or mark or (handler and command in COMMANDED)) and not word:
            fail(f"{page_path}: a {widget.get('kind')} with a value or a handler and no id: give it an id to take it up")
        if word:
            if not command:
                lines.append(f"    # {word}: a {widget.get('kind')}, which no command of the set takes up")
            else:
                path = "." + re.sub(r"[^A-Za-z0-9_]", "_", word)
                line = f"{command} {path} -id {word}"
                if value and command in VALUED:
                    line += f" -variable ::{value}"  # global, as Tk's, though written in the procedure
                if mark:
                    line += f" -mark ::{mark}"
                if handler and command in COMMANDED:
                    words = handler if ctx is None else f"{handler} {ctx}"
                    line += f" -command {words}" if ctx is None else f" -command {{{words}}}"
                lines.append("    " + line)
                if handler and command not in COMMANDED:
                    lines.append(f"    # {word}: its handler {handler} is the script's to run (after), as {command} has no -command")
        for child in widget.get("children", []):
            walk(child)

    walk(page["tree"])
    text = json.dumps(page, ensure_ascii=False, separators=(",", ":"))
    out = [f"# Made from {os.path.basename(page_path)} by dgx_ui_tcl_page.py of dgx-ui: not to be edited.",
           f"# {name}: the page loaded by dgx-ui, its widgets of ids taken up by their paths.",
           f"proc {name} {{}} {{",
           f"    page {quoted(text)} {quoted(' '.join(values))} {quoted(' '.join(ids))} {quoted(' '.join(handlers))}" +
           (f" {quoted(' '.join(charts))}" if charts else "")] + lines + ["}", ""]
    made = "\n".join(out)
    try:
        with open(out_path, encoding="utf-8") as old:
            if old.read() == made:
                return
    except OSError:
        pass
    with open(out_path, "w", encoding="utf-8") as new:
        new.write(made)


if __name__ == "__main__":
    main()
