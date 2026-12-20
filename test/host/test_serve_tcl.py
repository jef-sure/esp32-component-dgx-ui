#!/usr/bin/env python3
"""
test_serve_tcl.py: tools/dgx_ui_serve.py on a program in Tcl, dgx_ui_tcl_program() of project_include.cmake, by its
functions on a project in a temporary directory. The script its line names read, its page and appearance read and
written, the script written by no write of a file; the appearance dgx-ui brings read from the project's copy and never
written. What the script lacks added: before the line that loads the page, or after the comments it begins with when
it has none; refused for a file changed since it was read (its hash), for a file no line names, for a text of no
procedure or variable; the write in the journal, taken back by Undo. A new page in a component of a program in Tcl: PAGE
in its line, no dgx_ui_tree(). The appearance dgx-ui brings made the project's: its copy, and LOOK in the line. The pool: an example of a program in Tcl with a page listed with it, one with none left
out. A start from an example of Tcl: its script written, and the line of sdkconfig.defaults the project lacks given to
paste, the file not written.
"""
import hashlib
import importlib.util
import json
import os
import pathlib
import sys
import tempfile

here = pathlib.Path(__file__).resolve().parent
SERVER = here.parent.parent / "tools" / "dgx_ui_serve.py"
checks = failures = 0


def check(held, what):
    global checks, failures
    checks += 1
    if not held:
        failures += 1
        print("  failed: " + what, file=sys.stderr)
    return held


spec = importlib.util.spec_from_file_location("dgx_ui_serve", SERVER)
serve = importlib.util.module_from_spec(spec)
spec.loader.exec_module(serve)

PAGE = json.dumps({"dgx-ui": 1, "name": "app", "tree": {"kind": "box", "children": [
    {"kind": "slider", "id": "volume", "value": "volume", "on_event": "volume_changed"}]}})
SCRIPT = "# the program\n# in Tcl\n\nset volume 5\napp\n.volume configure -value 3\n"

with tempfile.TemporaryDirectory(prefix="dgx-ui-serve-tcl-") as work:
    root = pathlib.Path(work) / "project"
    (root / "main").mkdir(parents=True)
    (root / "CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.22)\nproject(app)\n")
    (root / "main" / "CMakeLists.txt").write_text('idf_component_register(SRCS "main.c")\ndgx_ui_tcl_program(app.tcl PAGE app.json)\n')
    (root / "main" / "main.c").write_text('#include "dgx_ui_tcl_main.h"\n')
    (root / "main" / "app.tcl").write_text(SCRIPT)
    (root / "main" / "app.json").write_text(PAGE)
    default = root / "managed_components" / "jef-sure__dgx-ui" / "looks"
    default.mkdir(parents=True)
    (default / "default_look.json").write_text('{"dgx-ui": 1, "name": "default_look", "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#222222", "border": "#444444"}}')
    rootname = str(root)

    # what is read and written
    check(serve.problem_of(rootname, "main/app.tcl") is None, "the script its line names: read")
    check(serve.problem_of(rootname, "main/app.json") is None, "the page PAGE names: read")
    check(serve.problem_of(rootname, "main/app.json", writing=True) is None, "the page PAGE names: written")
    check(serve.problem_of(rootname, "main/app.tcl", writing=True) is not None, "the script: written by no write of a file")
    check(serve.problem_of(rootname, "managed_components/jef-sure__dgx-ui/looks/default_look.json") is None, "the appearance dgx-ui brings: read")
    check(serve.problem_of(rootname, "managed_components/jef-sure__dgx-ui/looks/default_look.json", writing=True) is not None,
          "the appearance dgx-ui brings: never written")

    # what the script lacks, added before the line that loads the page
    script = root / "main" / "app.tcl"
    hash_of = lambda: hashlib.sha256(script.read_bytes()).hexdigest()
    lacks = "proc volume_changed {args} {\n}\n"
    made, problem = serve.script_add(rootname, {"path": "main/app.tcl", "hash": hash_of(), "text": lacks})
    check(problem is None, f"added: {problem}")
    check(script.read_text() == "# the program\n# in Tcl\n\nset volume 5\nproc volume_changed {args} {\n}\n\napp\n.volume configure -value 3\n",
          f"before the line that loads the page: {script.read_text()!r}")
    _, problem = serve.script_add(rootname, {"path": "main/app.tcl", "hash": "0" * 64, "text": lacks})
    check(problem is not None and "changed" in problem, f"a file changed since it was read: refused ({problem})")
    _, problem = serve.script_add(rootname, {"path": "main/other.tcl", "hash": hash_of(), "text": lacks})
    check(problem is not None, "a file no line names: refused")
    _, problem = serve.script_add(rootname, {"path": "main/app.tcl", "hash": hash_of(), "text": "exec rm -rf /\n"})
    check(problem is not None, "a text of no procedure or variable: refused")
    # a script with no line of the page: after its first comments
    script.write_text("# only comments\nset a 1\n")
    serve.script_add(rootname, {"path": "main/app.tcl", "hash": hash_of(), "text": "set volume 0\n"})
    check(script.read_text() == "# only comments\nset volume 0\n\nset a 1\n", f"after the first comments: {script.read_text()!r}")
    # the journal: the write taken back
    check(serve.written_by("/project/script/add", {"path": "main/app.tcl"}) == ["main/app.tcl"], "the journal knows the file written")

    # a new page in a component of a program in Tcl: PAGE in its line
    made, problem = serve.new_page(rootname, {"folder": "main", "name": "settings", "text": PAGE})
    check(problem is None, f"a new page: {problem}")
    lists = (root / "main" / "CMakeLists.txt").read_text()
    check("dgx_ui_tcl_program(app.tcl PAGE app.json settings.json)" in lists and "dgx_ui_tree" not in lists, f"PAGE in the line: {lists!r}")

    # a line whose LOOK comes after its pages: the new page still one of PAGE's
    other = pathlib.Path(work) / "other"
    (other / "main").mkdir(parents=True)
    (other / "main" / "CMakeLists.txt").write_text('idf_component_register(SRCS "main.c")\ndgx_ui_tcl_program(app.tcl PAGE app.json LOOK look.json)\n')
    (other / "main" / "app.json").write_text(PAGE)
    (other / "main" / "look.json").write_text("{}")
    made, problem = serve.new_page(str(other), {"folder": "main", "name": "more", "text": PAGE})
    lists = (other / "main" / "CMakeLists.txt").read_text()
    check(problem is None and serve.tcl_pages(serve.tcl_line(lists)[2]) == ["app.json", "more.json"], f"LOOK after PAGE: {lists!r} {problem}")

    # the appearance dgx-ui brings made the project's own: look.json beside the line, LOOK in it
    made, problem = serve.own_look(rootname, {"folder": "main"})
    check(problem is None and made["path"] == "main/look.json", f"its own appearance: {made} {problem}")
    copied = json.loads((root / "main" / "look.json").read_text())
    check(copied.get("name") == "look" and copied.get("colors") == json.loads((default / "default_look.json").read_text())["colors"],
          f"a copy of the one dgx-ui brings, named as its file, as its C is: {copied}")
    lists = (root / "main" / "CMakeLists.txt").read_text()
    check("dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json settings.json)" in lists, f"LOOK in the line: {lists!r}")
    _, problem = serve.own_look(rootname, {"folder": "main"})
    check(problem is not None, "a line with a LOOK already: refused")
    check(sorted(serve.written_by("/project/look", {"folder": "main"})) == ["main/CMakeLists.txt", "main/look.json"], "the journal knows both files")

    # the pool: an example of Tcl with a page listed, one with none left out
    pool = pathlib.Path(work) / "pool"
    for key, line in (("with_page", "dgx_ui_tcl_program(app.tcl PAGE app.json)"), ("script_only", "dgx_ui_tcl_program(app.tcl)")):
        (pool / key / "main").mkdir(parents=True)
        (pool / key / "example.json").write_text(json.dumps({"dgx-ui-example": 1, "name": key}))
        (pool / key / "main" / "CMakeLists.txt").write_text(f'idf_component_register(SRCS "main.c")\n{line}\n')
        (pool / key / "main" / "main.c").write_text('#include "dgx_ui_tcl_main.h"\n')
        (pool / key / "main" / "app.tcl").write_text(SCRIPT)
        (pool / key / "main" / "app.json").write_text(PAGE)
        (pool / key / "sdkconfig.defaults").write_text("CONFIG_DGX_ENABLE_TCL=y\n")
    listed = {one["key"]: one["pages"] for one in serve.examples_of(str(pool))}
    check(listed == {"with_page": ["app.json"]}, f"the pool: {listed}")

    # a start from it: the script written, the line of sdkconfig.defaults given to paste
    fresh = pathlib.Path(work) / "fresh"
    (fresh / "main").mkdir(parents=True)
    (fresh / "main" / "CMakeLists.txt").write_text('idf_component_register(SRCS "main.c")\n')
    (fresh / "sdkconfig.defaults").write_text("CONFIG_FREERTOS_HZ=1000\n")
    made, problem = serve.start_example(str(fresh), str(pool), {"key": "with_page", "folder": "main", "screen": {"width": 320, "height": 240}})
    check(problem is None, f"a start: {problem}")
    check((fresh / "main" / "app.tcl").read_text() == SCRIPT, "the script written")
    check(made and made.get("sdkconfig") == "CONFIG_DGX_ENABLE_TCL=y", f"the line to paste: {made and made.get('sdkconfig')}")
    check((fresh / "sdkconfig.defaults").read_text() == "CONFIG_FREERTOS_HZ=1000\n", "sdkconfig.defaults not written")

    # a start into a project without boards: display.c written and compiled, the display told to DGX for its scale
    lists = (fresh / "main" / "CMakeLists.txt").read_text()
    check("dgx_ui_program(display.c)" in lists and "dgx_fonts_board(PIXELS 320 240)" in lists and (fresh / "main" / "display.c").is_file(),
          f"without boards: display.c compiled, the display told: {lists!r}")

if failures:
    sys.exit(f"test_serve_tcl.py: {failures} of {checks} checks failed")
print(f"test_serve_tcl.py: {checks} checks held")
