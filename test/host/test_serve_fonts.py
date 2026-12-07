#!/usr/bin/env python3
"""
test_serve_fonts.py <DGX>: the fonts of tools/dgx_ui_serve.py. A project with a page in main/, and a copy of the DGX given
in managed_components/jef-sure__dgx with its CHECKSUMS.json written here as the component manager writes it:

- the faces of the computer by fontconfig, one a PostScript name;
- fonts made by the maker of that copy, font2c/dgx_fonts.py: files of DGX; the pool, in a folder of its own here as
  $XDG_CACHE_HOME: a font asked again, or of fewer letters, or of letters of the stock (ASCII, the alphabet of a script
  asked), given from it and the maker not run; one of a letter out of the stock made again; its measures as those of the
  font the build makes of the letters alone, cut out of it; another size made; two in one request; a face the computer has not refused in the maker's words;
  a name, a size, a depth, letters of a control character refused before anything runs; a byte of the copy not as its
  sums, no copy at all: refused in words;
- a font's need: its line at the end of the component's CMakeLists, dgx_fonts_files() after the first; refused: a name
  needed already, in any case of letters, letters of a quote, a text not of the project, a folder of no component, none
  of letters; nothing written when refused;
- an appearance for a page: its file, dgx_ui_appearance() before the page's line, APPEARANCE in the call, a CRLF file's
  line ends kept; refused: a page with one, two calls of the page, a call of two lines, a file there;
- the icons dgx-ui brings, icons/: a face of their own among those of the computer; a font of them made of the file by the
  same maker, of icons alone, no stock; its need SOURCE ${DGX_UI_ICONS_FONT}, with dgx_ui_texts(... ICONS) and the icons the
  program writes by their names, dgx_ui_icons(), taken out as another; icons of no such name, or for another face, refused;
- the same over HTTP: the faces, a font made, a need, an appearance, the names of the icons and their font.
"""
import base64
import hashlib
import http.client
import importlib.util
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

here = pathlib.Path(__file__).resolve().parent
SERVER = here.parent.parent / "tools" / "dgx_ui_serve.py"
dgx = pathlib.Path(sys.argv[1]).resolve()
failures = []
checks = 0


def check(held, what):
    global checks
    checks += 1
    if not held:
        failures.append(what)
        print("  failed: " + what, file=sys.stderr)
    return held


spec = importlib.util.spec_from_file_location("dgx_ui_serve", SERVER)
serve = importlib.util.module_from_spec(spec)
spec.loader.exec_module(serve)
work = pathlib.Path(tempfile.mkdtemp(prefix="dgx-ui-fonts-test-"))
os.environ["XDG_CACHE_HOME"] = str(work / "cache")  # the pool of this test alone
started = []
try:
    project = work / "demo"
    (project / "main").mkdir(parents=True)
    (project / "main" / "CMakeLists.txt").write_text('idf_component_register(SRCS "main.c")\ndgx_ui_tree(home.json)\n')
    (project / "main" / "home.json").write_text('{"dgx-ui": 1, "name": "home", "tree": {"kind": "label", "text": "Привет"}}\n')
    copy = project / "managed_components" / "jef-sure__dgx"
    shutil.copytree(dgx, copy, ignore=shutil.ignore_patterns(".git", "CHECKSUMS.json", "build", "__pycache__"))
    listed = [{"path": one.relative_to(copy).as_posix(), "size": one.stat().st_size, "hash": hashlib.sha256(one.read_bytes()).hexdigest()}
              for one in sorted(copy.rglob("*")) if one.is_file()]
    (copy / "CHECKSUMS.json").write_text(json.dumps({"version": "1.0", "algorithm": "sha256", "files": listed}))
    root = str(project.resolve())

    # the faces of the computer
    faces, said = serve.machine_faces()
    check(faces and any(one["postscript"] == "DejaVuSans" for one in faces) and len({one["postscript"] for one in faces}) == len(faces),
          f"the faces of the computer, one a name, DejaVuSans among them: {said}")

    icons = [one for one in faces or [] if one.get("icons")]
    check(len(icons) == 1 and icons[0]["postscript"] == serve.ICONS_FACE and faces[-1] is icons[0],
          f"the icons dgx-ui brings: a face of their own, last: {icons}")

    # fonts made, and the pool
    body = {"name": "body", "size": 16, "bits": 4, "postscript": "DejaVuSans", "letters": "Hello"}

    def made_of(**changed):
        made, said = serve.make_fonts(root, {"fonts": [dict(body, **changed)]})
        return (made or {}).get("made"), base64.b64decode((made or {}).get("files", {}).get("dgx_font_" + changed.get("name", "body"), "")), said
    names, font, said = made_of()
    check(names == ["body"] and font[:4] == b"DGXF", f"a font made by the project's DGX: {names} {said}")
    pooled = list((work / "cache" / "dgx-ui" / "fonts").glob("*.pool"))
    check(len(pooled) == 1, f"kept in the pool: {pooled}")
    names, again, _ = made_of()
    check(names == [] and again == font, "asked again: from the pool, the maker not run")
    names, fewer, _ = made_of(letters="Hel", name="title")
    check(names == [] and int.from_bytes(fewer[24:28], "little") == len(set("Hel")), "fewer letters, another name: from the pool, of those letters")
    names, more, _ = made_of(letters="Hello\u0416")
    check(names == ["body"] and more != font, "a letter out of the stock, of another script: made again")
    names, _, _ = made_of(letters="Hello!\u0436\u042f")
    check(names == [], "letters of the stock, ASCII and the alphabet of a script asked before: from the pool")
    names, _, _ = made_of(letters="Hello")
    check(names == [], "the letters before, after: from the pool, made of all")
    names, _, _ = made_of(size=20)
    check(names == ["body"] and len(list((work / "cache" / "dgx-ui" / "fonts").glob("*.pool"))) == 2, "another size: made, a file of its own")
    sizes = [(made_of(size=px)[0], made_of(size=px, letters="Hxyz")[0]) for px in (128, 129)]
    check(sizes == [(["body"], []), (["body"], ["body"])], f"a font of 128 pixels made with the stock, one of 129 of its letters alone: {sizes}")
    names, large, said = made_of(size=1000, letters="0")
    check(names == ["body"] and large[:4] == b"DGXF", f"a font of 1000 pixels: {said}")
    made, said = serve.make_fonts(root, {"fonts": [body, dict(body, name="title", size=24)]})
    check(made and made["made"] == ["title"] and set(made["files"]) == {"dgx_font_body", "dgx_font_title"}, f"two asked, one made: {made and made['made']}")
    # the measures of a font of the stock as those of the font the build makes of the letters alone, by the same maker
    tool, _ = serve.dgx_fonts_tool(root)
    for letters in ("Привет", "Hello", "gyp"):
        _, served, _ = made_of(letters=letters, size=22)
        exact = work / "exact"
        exact.mkdir(exist_ok=True)
        (exact / "needs.txt").write_text(f"need body\nsize 22px\nbits 4\npostscript DejaVuSans\nletters {letters}\n")
        subprocess.run([sys.executable, "-I", tool, "build", "needs.txt", "out", "--files"], cwd=exact, capture_output=True, timeout=120)
        made_exact = (exact / "out" / "dgx_font_body.dgxf").read_bytes()
        word = lambda font, at, size: int.from_bytes(font[at:at + size], "little")
        tables = lambda font: (font[word(font, 32, 4):word(font, 32, 4) + 12 * (word(font, 22, 2) + 1)],
                               [font[word(font, 36, 4) + 16 * n + 4:word(font, 36, 4) + 16 * n + 14] for n in range(word(font, 24, 4))])
        check(served[8:24] == made_exact[8:24] and tables(served) == tables(made_exact) and word(served, 28, 4) == len(served),
              f"{letters}: cut out of a font of the stock: its measures, ranges and glyphs those of the font of its letters: "
              f"{served[8:24].hex()} {made_exact[8:24].hex()}")
        def pictures(font):  # every byte of each glyph's picture, to where the next one's begins
            starts = [word(font, word(font, 36, 4) + 16 * n, 4) for n in range(word(font, 24, 4))]
            counts = [word(font, word(font, 36, 4) + 16 * n + 14, 2) for n in range(len(starts))]
            sizes = [((word(font, word(font, 36, 4) + 16 * n + 4, 2) * 4 + 7) // 8) * word(font, word(font, 36, 4) + 16 * n + 6, 2) for n in range(len(starts))]
            data = word(font, 40, 4)
            return counts, [font[data + at:data + at + size] for at, size in zip(starts, sizes)]
        check(pictures(served) == pictures(made_exact) and any(pictures(served)[1]), f"{letters}: the whole pictures of its glyphs those of the font of its letters")
    # a maker that prints without end and leaves a child: ended at its time, what it printed bounded
    for text, code in (("print('x' * 100000)", 0), ("import subprocess, sys\nsubprocess.Popen([sys.executable, '-c', 'import time; time.sleep(60)'])\nprint('left')", 0),
                       ("import time\nwhile True: print('y' * 1000)", None)):
        started_at = time.monotonic()
        got, printed = serve.run_apart([sys.executable, "-I", "-c", text], str(work), {"PATH": os.environ["PATH"]}, 2)
        check(got == code and len(printed) <= serve.WRITER_SAID and time.monotonic() - started_at < 20, f"a maker bounded: {got} {len(printed)} {time.monotonic() - started_at:.1f} s")
    # a font of the icons: made of their file, of the icons asked alone, no stock
    thermostat, wifi = chr(0xE1FF), chr(0xE63E)
    made, said = serve.make_fonts(root, {"fonts": [{"name": "icons", "size": 40, "bits": 4, "postscript": serve.ICONS_FACE, "letters": thermostat + wifi}]})
    font = base64.b64decode((made or {}).get("files", {}).get("dgx_font_icons", ""))
    check(made and made["made"] == ["icons"] and font[:4] == b"DGXF" and int.from_bytes(font[24:28], "little") == 2,
          f"a font of the icons, of the two asked: {said}")
    check(serve.stock_of(thermostat, serve.ICONS_FACE) == set(), "the icons have no stock")
    names = serve.icons_named()
    check(len(names) > 4000 and ["device_thermostat", 0xE1FF] in names and ["wifi", 0xE63E] in names, f"the names of the icons: {len(names)}")
    # a stock with a letter the face has not: the font of the letters asked is made all the same
    stock = serve.stock_of
    serve.stock_of = lambda letters, face: {chr(0x4E2D)}
    made, said = serve.make_fonts(root, {"fonts": [dict(body, name="alone", size=17, letters="Abc")]})
    check(made and made["made"] == ["alone"], f"a stock the maker refuses: the letters asked made alone: {said}")
    serve.stock_of = stock
    made, said = serve.make_fonts(root, {"fonts": [dict(body, postscript="NoSuchFaceAtAll")]})
    check(made is None and "NoSuchFaceAtAll" in said, f"a face the computer has not: the maker's words: {said}")
    for asked, words in (({"fonts": []}, "1 to 32"), ({"fonts": [dict(body, name="1x")]}, "a name of C"),
                         ({"fonts": [dict(body, size=1001)]}, "4 to 1000 pixels"), ({"fonts": [dict(body, bits=3)]}, "1, 2 or 4 bits"),
                         ({"fonts": [dict(body, letters="a\nb")]}, "no control character"), ({"fonts": [dict(body, postscript="a b")]}, "PostScript"),
                         ({"fonts": [body, dict(body, name="BODY")]}, "twice")):
        made, said = serve.make_fonts(root, asked)
        check(made is None and words in said, f"{asked}: refused with \"{words}\": {said}")
    maker = copy / "font2c" / "font2c.c"
    kept = maker.read_bytes()
    maker.write_bytes(kept + b"\n")
    made, said = serve.make_fonts(root, {"fonts": [dict(body, size=30)]})
    check(made is None and "is not as its CHECKSUMS.json says" in said, f"a byte of the copy changed: refused: {said}")
    maker.write_bytes(kept)
    shutil.move(str(copy), str(work / "away"))
    made, said = serve.make_fonts(root, {"fonts": [body]})
    check(made is None and "no copy of DGX of the registry" in said, f"no copy: refused: {said}")
    shutil.move(str(work / "away"), str(copy))

    # a font's need in the CMakeLists
    lists = project / "main" / "CMakeLists.txt"
    before = lists.read_text()
    made, said = serve.new_font(root, dict(body, folder="main", pages=True, letters="0123456789"))
    check(made and made["files"] and lists.read_text() == before + "dgx_ui_texts(body_texts body)\n" +
          'dgx_font_need(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${body_texts} LETTERS "0123456789")\ndgx_fonts_files()\n' and
          lists.read_text().splitlines()[int(made["from"].split(":")[1]) - 1].startswith("dgx_font_need("), f"the texts of the pages, a need of them: {made} {said}")
    lists.write_text(before)
    need = dict(body, folder="main", texts=["home.json"], letters="0123456789")
    made, said = serve.new_font(root, need)
    check(made and made["files"] and lists.read_text() == before +
          'dgx_font_need(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS home.json LETTERS "0123456789")\ndgx_fonts_files()\n' and
          made["from"] == "main/CMakeLists.txt:3", f"a need and dgx_fonts_files(): {made} {said}")
    made, said = serve.new_font(root, dict(need, name="title", size=24, bits=1, letters=""))
    check(made and not made["files"] and lists.read_text().endswith("dgx_fonts_files()\ndgx_font_need(title SIZE 24px POSTSCRIPT DejaVuSans TEXTS home.json)\n"),
          f"a second need, no second dgx_fonts_files(): {said}")
    written = lists.read_text()
    for asked, words in ((dict(need, name="Body"), "needed already"), (dict(need, name="x", letters='a"b'), "no \""),
                         (dict(need, name="x", texts=["none.json"]), "a text of a font"), (dict(need, name="x", texts=["../../etc/passwd"]), "a text of a font"),
                         (dict(need, name="x", folder="pages"), "a component's folder"), (dict(need, name="x", texts=[], letters=""), "no letters"), (dict(need, name="x", pages="yes"), "pages")):
        made, said = serve.new_font(root, asked)
        check(made is None and words in said, f"a need refused with \"{words}\": {said}")
    check(lists.read_text() == written, "nothing written of a need refused")

    # a need of the icons: their file by the variable of project_include.cmake, their texts by dgx_ui_texts(... ICONS);
    # taken out as another
    icons_need = {"name": "icons", "size": 40, "bits": 4, "postscript": serve.ICONS_FACE, "folder": "main", "pages": True, "letters": ""}
    for asked, words in ((dict(icons_need, icons=["wifi", "no_such_icon"]), "no_such_icon"), (dict(body, name="x", folder="main", icons=["wifi"]), "DejaVuSans")):
        made, said = serve.new_font(root, asked)
        check(made is None and words in said and lists.read_text() == written, f"icons refused, saying \"{words}\": {said}")
    made, said = serve.new_font(root, dict(icons_need, icons=["wifi", "settings"]))
    check(made and lists.read_text() == written + "dgx_ui_texts(icons_texts icons ICONS)\ndgx_ui_icons(icons_more wifi settings)\n" +
          "dgx_font_need(icons SIZE 40px BITS 4 SOURCE ${DGX_UI_ICONS_FONT} TEXTS ${icons_texts} ${icons_more})\n" and made["from"].endswith(":" + str(written.count("\n") + 3)),
          f"a need of the icons, those the program writes by their names: {made} {said}")
    made, said = serve.remove_font(root, {"lists": "main/CMakeLists.txt", "name": "icons"})
    check(made and lists.read_text() == written, f"the need of the icons taken out with its dgx_ui_texts() and dgx_ui_icons(): {said} {lists.read_text()[-200:]}")

    # a font taken out: its need and its dgx_ui_texts(), dgx_fonts_files() kept; a need not of a line of its own, or none,
    # refused, nothing written
    made, said = serve.new_font(root, dict(body, name="gone", folder="main", pages=True, letters="0123456789"))
    made, said = serve.remove_font(root, {"lists": "main/CMakeLists.txt", "name": "gone"})
    check(made and lists.read_text() == written and made["from"].startswith("main/CMakeLists.txt:"), f"a font added and taken out: {made} {said} {lists.read_text()}")
    lists.write_text(written + "dgx_font_need(split SIZE 9px\n    LETTERS \"ab\")\ndgx_font_need(other SIZE 9px LETTERS \"a\") dgx_font_need(other2 SIZE 9px LETTERS \"b\")\n")
    spoiled = lists.read_text()
    for name, words in (("split", "not a line of its own"), ("other", "not a line of its own"), ("none", "0 needs")):
        made, said = serve.remove_font(root, {"lists": "main/CMakeLists.txt", "name": name})
        check(made is None and words in said, f"a font taken out refused with \"{words}\": {said}")
    check(lists.read_text() == spoiled, "nothing written of a font refused")
    crlf_lists = b"idf_component_register()\r\ndgx_ui_texts(f_texts f)\r\ndgx_font_need(f SIZE 9px TEXTS ${f_texts})  # size: 5% of the width\r\ndgx_fonts_files()\r\n"
    lists.write_bytes(crlf_lists)
    made, said = serve.remove_font(root, {"lists": "main/CMakeLists.txt", "name": "f"})
    check(made and lists.read_bytes() == b"idf_component_register()\r\ndgx_fonts_files()\r\n" and made["from"] == "main/CMakeLists.txt:2",
          f"a font of CRLF and a comment taken out, its texts with it: {made} {said} {lists.read_bytes()}")
    lists.write_text(written)

    # the size of a need: its number and what the comment at its line's end says of it, every other byte kept
    for before_size, percent, after_size in (
            ("dgx_font_need(f SIZE 10px TEXTS a.txt)\n", None, "dgx_font_need(f SIZE 24px TEXTS a.txt)\n"),
            ("dgx_font_need(f SIZE 10px)", {"of": "width", "value": 7.5}, "dgx_font_need(f SIZE 24px)  # size: 7.5% of the width"),
            ("dgx_font_need(f SIZE 10px)\r\nx()\r\n", {"of": "height", "value": 10}, "dgx_font_need(f SIZE 24px)  # size: 10% of the height\r\nx()\r\n"),
            ("dgx_font_need(f SIZE 10px)  # size: 3% of the width\n", {"of": "height", "value": 0.25}, "dgx_font_need(f SIZE 24px)  # size: 0.25% of the height\n"),
            ("dgx_font_need(f SIZE 10px)  # size: 3% of the width\n", None, "dgx_font_need(f SIZE 24px)\n"),
            ("dgx_font_need(f SIZE 10px) # the clock\n", {"of": "width", "value": 5}, "dgx_font_need(f SIZE 24px) # the clock; size: 5% of the width\n"),
            ("dgx_font_need(f SIZE 10px) # the clock; size: 5% of the width\n", None, "dgx_font_need(f SIZE 24px) # the clock\n"),
            ("# dgx_font_need(f SIZE 9px)\ndgx_font_need(g SIZE 9px)\ndgx_font_need(f\n    LETTERS \"SIZE 8px)\" # why\n    SIZE 10px)\n", None,
             "# dgx_font_need(f SIZE 9px)\ndgx_font_need(g SIZE 9px)\ndgx_font_need(f\n    LETTERS \"SIZE 8px)\" # why\n    SIZE 24px)\n"),
            ("dgx_font_need(f LETTERS SIZE SIZE 10px)\n", None, "dgx_font_need(f LETTERS SIZE SIZE 24px)\n"),
            ("dgx_font_need(f SIZE 10px LETTERS SIZE 9px)\n", None, "dgx_font_need(f SIZE 24px LETTERS SIZE 9px)\n"),
            ("dgx_font_need(f SIZE 10px) x()\n", None, "dgx_font_need(f SIZE 24px) x()\n")):
        changed, said = serve.sized_need(before_size, "f", 24, percent)
        check(changed == after_size, f"the size of a need: {changed!r} {said}")
    # in points of the frame: a need of pt, or of px whose percent goes, written in pt
    for before_size, after_size in (("dgx_font_need(f SIZE 10pt)\n", "dgx_font_need(f SIZE 24pt)\n"),
                                    ("dgx_font_need(f SIZE 10px)  # size: 3% of the width\n", "dgx_font_need(f SIZE 24pt)\n")):
        changed, said = serve.sized_need(before_size, "f", 24, None, "pt")
        check(changed == after_size, f"the size of a need in points: {changed!r} {said}")
    for text, percent, words in (("dgx_font_need(f SIZE 10mm)", None, "no SIZE in pixels"), ("dgx_font_need(f SIZE 10)", None, "no SIZE in pixels"),
                                 ("dgx_font_need(g SIZE 9px)", None, "0 needs"), ("dgx_font_need(f SIZE 9px)\ndgx_font_need(f SIZE 9px)", None, "2 needs"),
                                 ("dgx_font_need(f SIZE 10px", None, "0 needs"), ("dgx_font_need(f SIZE 9px) x()", {"of": "width", "value": 5}, "goes on")):
        changed, said = serve.sized_need(text, "f", 24, percent)
        check(changed is None and words in said, f"the size refused with \"{words}\": {changed!r} {said}")
    written = lists.read_text()
    size = {"lists": "main/CMakeLists.txt", "name": "title", "size": 320, "percent": {"of": "width", "value": 31.25}}
    made, said = serve.set_font_size(root, size)
    check(made == {"size": 320} and lists.read_text() == written.replace("title SIZE 24px POSTSCRIPT DejaVuSans TEXTS home.json)",
          "title SIZE 320px POSTSCRIPT DejaVuSans TEXTS home.json)  # size: 31.25% of the width"), f"a size set in the project: {said} {lists.read_text()}")
    written = lists.read_text()
    for change, words in (({"lists": "CMakeLists.txt"}, "of a component"), ({"lists": "../main/CMakeLists.txt"}, "folder"), ({"lists": "main/home.json"}, "of a component"),
                          ({"lists": None}, "of a component"), ({"name": "t)"}, "name of C"), ({"name": "none"}, "0 needs"), ({"size": 3}, "pixels"), ({"size": True}, "pixels"),
                          ({"size": 10.5}, "pixels"), ({"percent": {"of": "depth", "value": 5}}, "width or of the height"), ({"percent": 5}, "width or of the height"),
                          ({"percent": {"of": "width", "value": 0}}, "0.01 to 100"), ({"percent": {"of": "width", "value": 101}}, "0.01 to 100"),
                          ({"percent": {"of": "width", "value": "5"}}, "0.01 to 100")):
        made, said = serve.set_font_size(root, dict(size, **change))
        check(made is None and words in said, f"a size refused with \"{words}\": {made} {said}")
    for change, words in (({"unit": "pt", "percent": {"of": "width", "value": 5}}, "points of the frame"), ({"unit": "mm"}, "points of the frame"),
                          ({"unit": "pt", "size": 0, "percent": None}, "1 to 1000 points")):
        made, said = serve.set_font_size(root, dict(size, **change))
        check(made is None and words in said, f"a size in points refused with \"{words}\": {made} {said}")
    check(serve.set_font_size(root, [])[0] is None and lists.read_text() == written, "nothing written of a size refused")
    made, said = serve.set_font_size(root, dict(size, unit="pt", size=12, percent=None))
    check(made == {"size": 12} and "title SIZE 12pt POSTSCRIPT DejaVuSans TEXTS home.json)\n" in lists.read_text(), f"a size set in points: {said}")
    serve.set_font_size(root, dict(size, size=320))
    written = lists.read_text()
    made, said = serve.new_font(root, dict(body, name="part", folder="main", pages=True, size=100, percent={"of": "height", "value": 20.5}))
    check(made and lists.read_text().endswith("TEXTS ${part_texts} LETTERS \"" + body["letters"] + "\")  # size: 20.5% of the height\n"),
          f"a font added of a percent: {said} {lists.read_text()[-200:]}")
    made, said = serve.new_font(root, dict(body, name="part2", folder="main", size=100, percent={"of": "height", "value": 200}))
    check(made is None and "0.01 to 100" in said, f"a font added of a percent past 100: refused: {said}")
    lists.write_text(written)

    # an appearance for a page
    look = '{"dgx-ui": 1, "name": "look", "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#111111", "border": "#222222"}}\n'
    made, said = serve.new_appearance(root, {"folder": "main", "page": "home.json", "name": "look", "text": look})
    text = lists.read_text().splitlines()
    check(made and (project / "main" / "look.json").read_text() == look and text[1] == "dgx_ui_appearance(look.json)" and
          text[2] == "dgx_ui_tree(home.json APPEARANCE look.json)" and made["from"] == "main/CMakeLists.txt:2" and
          made["page_from"] == "main/CMakeLists.txt:3", f"an appearance: its file, its call before the page's, APPEARANCE: {made} {said} {text}")
    written = lists.read_text()
    (project / "main" / "two.json").write_text('{"dgx-ui": 1, "name": "two", "tree": {"kind": "box"}}\n')
    lists.write_text(written + "dgx_ui_tree(two.json\n            PREFIX two)\n")
    for asked, words in (({"page": "home.json"}, "has an appearance already"), ({"page": "two.json", "name": "other"}, "not of one line"),
                         ({"page": "none.json", "name": "other"}, "0 calls"), ({"page": "home.json", "name": "look"}, "has an appearance already"),
                         ({"page": "home.json", "name": "other", "text": '{"dgx-ui": 1}'}, '"colors"')):
        made, said = serve.new_appearance(root, {"folder": "main", "name": "look2", "text": look, **asked})
        check(made is None and words in said, f"an appearance refused with \"{words}\": {said}")
    check(not (project / "main" / "look2.json").exists() and not (project / "main" / "other.json").exists(), "nothing written of an appearance refused")
    (project / "components" / "crlf").mkdir(parents=True)
    crlf = project / "components" / "crlf" / "CMakeLists.txt"
    crlf.write_bytes(b"idf_component_register()\r\ndgx_ui_tree(menu.json)  # the menu\r\n")
    made, said = serve.new_appearance(root, {"folder": "components/crlf", "page": "menu.json", "name": "day", "text": look})
    check(made and crlf.read_bytes() == b"idf_component_register()\r\ndgx_ui_appearance(day.json)\r\ndgx_ui_tree(menu.json APPEARANCE day.json)  # the menu\r\n",
          f"a CRLF file, a comment after the call: {crlf.read_bytes()} {said}")

    # a names file for a page: its file, NAMES in the call, before APPEARANCE where it has one; refused for a call inside
    # if(), one that names a names file already, a file there, nothing written
    (project / "components" / "nm").mkdir(parents=True)
    nm = project / "components" / "nm" / "CMakeLists.txt"
    nm.write_text("idf_component_register()\ndgx_ui_tree(a.json)\ndgx_ui_appearance(day.json)\ndgx_ui_tree(b.json APPEARANCE day.json)  # b\n")
    made, said = serve.new_names(root, {"folder": "components/nm", "page": "a.json", "name": "a_names", "text": "value volume &volume\n"})
    check(made and (project / "components" / "nm" / "a_names.txt").read_text() == "value volume &volume\n" and
          nm.read_text().splitlines()[1] == "dgx_ui_tree(a.json NAMES a_names.txt)" and made["call"] == "dgx_ui_tree(a.json NAMES a_names.txt)" and
          made["from"] == "components/nm/CMakeLists.txt:2", f"a names file begun: {made} {said} {nm.read_text()}")
    made, said = serve.new_names(root, {"folder": "components/nm", "page": "b.json", "name": "b_names", "text": ""})
    check(made and nm.read_text().splitlines()[3] == "dgx_ui_tree(b.json NAMES b_names.txt APPEARANCE day.json)  # b",
          f"with an appearance: NAMES before APPEARANCE: {said} {nm.read_text()}")
    nm_written = nm.read_text()
    nm.write_text(nm_written + "if(CONFIG_X)\n  dgx_ui_tree(c.json)\nendif()\n")
    nm_written = nm.read_text()
    for asked, words in (({"page": "a.json", "name": "again"}, "has a names file already"), ({"page": "c.json", "name": "c_names"}, "inside if()"),
                         ({"page": "none.json", "name": "x"}, "0 calls"), ({"page": "b.json", "name": "a_names"}, "has a names file already"),
                         ({"page": "c.json", "name": "a_names"}, "inside if()"), ({"page": "a.json", "name": "../x"}, "name of C")):
        made, said = serve.new_names(root, {"folder": "components/nm", "text": "", **asked})
        check(made is None and words in said, f"a names file refused with \"{words}\": {said}")
    nm.write_text(nm_written.replace("dgx_ui_tree(a.json NAMES a_names.txt)", "dgx_ui_tree(a.json)"))
    made, said = serve.new_names(root, {"folder": "components/nm", "page": "a.json", "name": "a_names", "text": ""})
    check(made is None and "a file there already" in said, f"a names file there already: refused: {said}")
    check(not (project / "components" / "nm" / "c_names.txt").exists() and not (project / "components" / "nm" / "again.txt").exists(),
          "nothing written of a names file refused")
    (project / "components" / "nm" / "a_names.txt").unlink()

    # each write of the forms under the journal, taken back: an appearance, a font, a size, a names file
    crlf.write_bytes(b"idf_component_register()\r\ndgx_ui_tree(menu.json)  # the menu\r\n")
    (project / "components" / "crlf" / "day.json").unlink()
    journal, crlf_before = serve.Journal(), crlf.read_bytes()
    for route, asked in (("/project/appearance", {"folder": "components/crlf", "page": "menu.json", "name": "night", "text": look}),
                         ("/project/font", dict(need, name="later")), ("/project/font-size", dict(size, name="body")),
                         ("/project/names", {"folder": "components/nm", "page": "a.json", "name": "a_names", "text": "value v &v\n"}),
                         ("/project/font-remove", {"lists": "main/CMakeLists.txt", "name": "body"})):
        befores = {rel: (project / rel).read_bytes() if (project / rel).exists() else None for rel in serve.written_by(route, asked)}
        act = {"/project/appearance": serve.new_appearance, "/project/font": serve.new_font, "/project/font-size": serve.set_font_size,
               "/project/names": serve.new_names, "/project/font-remove": serve.remove_font}[route]
        made, said = serve.journaled(journal, root, list(befores), lambda: act(root, asked))
        changed = [rel for rel, data in befores.items() if ((project / rel).read_bytes() if (project / rel).exists() else None) != data]
        restored = journal.undo(root, made["undo"]) if made else None
        check(made and changed and sorted(restored) == sorted(changed) and
              all(((project / rel).read_bytes() if (project / rel).exists() else None) == data for rel, data in befores.items()),
              f"{route} taken back: {said} {changed} {restored}")
    check(crlf.read_bytes() == crlf_before, "the CRLF list as it was")

    # the same over HTTP
    process = subprocess.Popen([sys.executable, str(SERVER), "--project", str(project), "--port", "0"], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, env=dict(os.environ))
    started.append(process)
    port = token = None
    for _ in range(10):
        found = re.match(r"http://127\.0\.0\.1:(\d+)/editor/#project=([\w-]+)$", process.stdout.readline().strip())
        if found:
            port, token = int(found.group(1)), found.group(2)
            break

    def call(method, path, body=None):
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=120)
        headers = {"Host": f"127.0.0.1:{port}", "Authorization": f"Bearer {token}", "Origin": f"http://127.0.0.1:{port}"}
        if body is not None:
            headers["Content-Length"] = str(len(body))
        connection.request(method, path, body=body, headers=headers)
        answer = connection.getresponse()
        result = answer.status, answer.read()
        connection.close()
        return result
    check(port is not None, "the server started")
    status, answer = call("GET", "/project/faces")
    check(status == 200 and any(one["postscript"] == "DejaVuSans" for one in json.loads(answer)), f"the faces over HTTP: {status}")
    status, answer = call("POST", "/project/fonts", json.dumps({"fonts": [body]}).encode())
    check(status == 200 and json.loads(answer)["made"] == [] and base64.b64decode(json.loads(answer)["files"]["dgx_font_body"])[:4] == b"DGXF",
          f"a font over HTTP, from the pool: {status} {answer[:200]}")
    status, answer = call("POST", "/project/font", json.dumps(dict(need, name="small", size=10)).encode())
    check(status == 200 and "dgx_font_need(small SIZE 10px" in lists.read_text(), f"a need over HTTP: {status} {answer}")
    (project / "main" / "three.json").write_text('{"dgx-ui": 1, "name": "three", "tree": {"kind": "box"}}\n')
    lists.write_text(lists.read_text() + "dgx_ui_tree(three.json)\n")
    status, answer = call("POST", "/project/appearance", json.dumps({"folder": "main", "page": "three.json", "name": "night", "text": look}).encode())
    check(status == 200 and "dgx_ui_tree(three.json APPEARANCE night.json)" in lists.read_text(), f"an appearance over HTTP: {status} {answer}")
    status, answer = call("GET", "/project/icons")
    check(status == 200 and ["wifi", 0xE63E] in json.loads(answer), f"the names of the icons over HTTP: {status}")
    status, answer = call("GET", "/project/icons.ttf")
    check(status == 200 and answer == serve.ICONS_FONT.read_bytes(), f"the font of the icons over HTTP: {status} {len(answer)}")
    status, answer = call("POST", "/project/font", b"not json")
    check(status == 400, "not JSON refused")
finally:
    for process in started:
        process.kill()
        process.wait(timeout=10)
        process.stdout.close()
    shutil.rmtree(work, ignore_errors=True)

if failures:
    print(f"test_serve_fonts.py: {len(failures)} of {checks} checks failed", file=sys.stderr)
    sys.exit(1)
print(f"test_serve_fonts.py: {checks} checks held")
