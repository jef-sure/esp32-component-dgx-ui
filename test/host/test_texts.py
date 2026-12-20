#!/usr/bin/env python3
"""
test_texts.py: tools/dgx_ui_texts.py, the texts of the pages that go to a font: by the style a text names, by the first
of the appearance, to the fonts of each variant of it; a font of C given by a names file; a text of no appearance and one
of a style of the program's to every font, every text to a font no style has; a font of icons, --icons, the icons of
the texts alone; names and words of a description to none;
the lines of a script of Tcl, -s, to every font, its comments left out; the file written only when it changes, the stamp
always; the refusals. The builder's own reading, the same rule, is held
to it by test/editor/test_store.js.
"""
import json
import os
import subprocess
import sys
import tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "dgx_ui_texts.py")
checks = failures = 0


def check(held, what):
    global checks, failures
    checks += 1
    if not held:
        failures += 1
        print("  failed: " + what, file=sys.stderr)


def label(text, style=None, **more):
    return {"kind": "label", "text": text, **({"style": style} if style else {}), **more}


with tempfile.TemporaryDirectory(prefix="dgx-ui-texts-") as work:
    def write(name, value):
        where = os.path.join(work, name)
        with open(where, "w", encoding="utf-8") as target:
            target.write(value if isinstance(value, str) else json.dumps(value, ensure_ascii=False))
        return where

    def run(font, *words):
        out, stamp = os.path.join(work, "out.txt"), os.path.join(work, "out.stamp")
        done = subprocess.run([sys.executable, "-I", TOOL, font, out, stamp, *words], capture_output=True, text=True, timeout=60)
        if done.returncode:
            return done.stderr.strip()
        with open(out, encoding="utf-8") as source:
            return source.read().split("\n")[:-1]

    look = write("look.json", {"dgx-ui": 1, "colors": {}, "styles": {"time": {"fonts": ["timer"]}, "body": {"fonts": [{"font": "body"}, "small"]}}})
    page = write("home.json", {"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "id": "qwerty", "children": [
        label("12:34", look="zxc", take="timer_take"), label("Часы", "body"),
        {"kind": "box", "want": [0, "66.67%"], "children": [label("in", "body"), label("own", "program")]}]}})
    both = ("-p", page, "-a", look)
    check(run("timer", *both) == ["12:34", "own"], "the first style's font: the text that names none, and one of the program's style")
    check(run("body", *both) == ["Часы", "in", "own"], "a variant said as an object")
    check(run("small", *both) == ["Часы", "in", "own"], "the second variant of the same style")
    check(run("other", *both) == ["12:34", "Часы", "in", "own"], "a font no style has: every text")
    check(run("timer", "-p", page) == ["12:34", "Часы", "in", "own"], "no appearance: every text")
    check(run("timer", *both, "-p", page) == ["12:34", "own", "12:34", "Часы", "in", "own"], "a second page, of no appearance")
    check(run("timer") == [], "no page: no text")
    names = write("names.txt", "# fonts\nfont timer &dgx_font_huge   # another need\nfont body # its own\nfont small my_font\n")
    named = (*both, "-an", names)
    check(run("huge", *named) == ["12:34", "Часы", "in", "own"], "by a names file: the need of its C, and the style of a font of other C")
    check(run("body", *named) == ["Часы", "in", "own"], "by a names file: a font with no C")
    bare = write("bare.json", {"dgx-ui": 1, "colors": {}})
    check(run("timer", "-p", page, "-a", bare) == ["12:34", "Часы", "in", "own"], "an appearance of no style: every text")
    # a font of icons: of the texts their icons alone, the characters of the private use areas; a text of none left out
    iconic = write("icons.json", {"dgx-ui": 1, "tree": {"kind": "box", "children": [label("\ue1ff", "icon"), label("21 \uf87e %", "icon"),
                                                                                  label("\U000f0001", "icon"), label("no icon", "icon")]}})
    iconic_look = write("iconic.json", {"dgx-ui": 1, "styles": {"icon": {"fonts": ["icons"]}, "text": {"fonts": ["text"]}}})
    check(run("icons", "--icons", "-p", iconic, "-a", iconic_look) == ["\ue1ff", "\uf87e", "\U000f0001"], "--icons: the icons of each text alone")
    check(run("icons", "--icons", *both) == [], "--icons: a font no style has takes no letter, as no text has an icon")
    check(run("other", "-p", iconic, "-a", iconic_look) == ["\ue1ff", "21 \uf87e %", "\U000f0001", "no icon"], "without --icons, a font no style has: every text whole")
    odd = write("odd.json", {"dgx-ui": 1, "tree": {"kind": "box", "text": 5, "children": ["x", 7, {"kind": "label", "text": "a\nb", "style": 3}]}})
    check(run("timer", "-p", odd, "-a", look) == ["a", "b"], "values of other types passed by, a text of two lines kept")

    # a script of Tcl, -s: its lines but the comments, to every font, whatever the styles; a font of icons, its icons alone
    script = write("app.tcl", '# Zz a comment\n  # Yy another\nlabel .state -text "Idle°" ;# Qq after\nset wanted 220\n\nlabel -text ""\n')
    check(run("timer", "-s", script) == ['label .state -text "Idle°"', "set wanted 220", 'label -text ""'], "-s: the lines of a script, comments left out")
    check(run("timer", *both, "-s", script) == ["12:34", "own", 'label .state -text "Idle°"', "set wanted 220", 'label -text ""'],
          "-s beside a page: the script's lines go to a font a style has too")
    check(run("icons", "--icons", "-s", script) == [""], "-s with --icons: the icons alone")
    check(run("timer", "-s", os.path.join(work, "none.tcl")).startswith("dgx_ui_texts.py:"), "-s of no file: refused")

    out, stamp = os.path.join(work, "out.txt"), os.path.join(work, "out.stamp")
    run("timer", *both)
    os.utime(out, (1000, 1000)), os.utime(stamp, (1000, 1000))
    run("timer", *both)
    check(os.path.getmtime(out) == 1000 and os.path.getmtime(stamp) > 1000, "the same texts: the file left, the stamp touched")
    run("body", *both)
    check(os.path.getmtime(out) > 1000, "other texts: the file written")

    broken = write("broken.json", '{"tree": ')
    for words, said in ((("-p", broken), "broken.json"), (("-p", os.path.join(work, "none.json")), "none.json"), (("-p", write("list.json", "[]")), "not an object"),
                        (("-a", look), "not understood"), (("-x", page), "not understood"), (("-p",), "no value"), ((*both, "-an", os.path.join(work, "no.txt")), "no.txt")):
        answer = run("timer", *words)
        check(isinstance(answer, str) and answer.startswith("dgx_ui_texts.py:") and said in answer, f"refused, saying \"{said}\": {answer}")

if failures:
    sys.exit(f"test_texts.py: {failures} of {checks} checks failed")
print(f"test_texts.py: {checks} checks held")
