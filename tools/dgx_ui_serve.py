#!/usr/bin/env python3
"""
The builder of pages served from a terminal, for a browser that gives a page no folder to open, as the browsers inside
VS Code: the builder's own files, and a project's files read and written through this server.

Usage, in a project's folder:
    python3 managed_components/jef-sure__dgx-ui/tools/dgx_ui_serve.py [--project DIR] [--port N]
(managed_components/dgx-ui/ for dgx-ui taken from git).

It prints the link of the builder, which opens the project at once. The project is the current folder, or --project. A
project with its own copy of dgx-ui, managed_components/jef-sure__dgx-ui/ of the registry or managed_components/dgx-ui/
of git, is served the builder's page of that copy, so the builder is of the version the project builds with; nothing
of the copy is run here (page_copy()). Standard library only, so the Python of ESP-IDF runs it. tools/dgx_ui_mcp.py
--serve is the same server; without --serve, it puts an agent beside the page. Another server of this computer mounts
the builder under a prefix of its own paths by mounted().

Only this computer reaches it: bound to 127.0.0.1, every request of this Host, every page and file under a
Content-Security-Policy that lets a page call nothing but this server. The project's calls carry a token the link gives,
a write comes from the builder's own page, and the paths lie in the project. What is read: the project's CMakeLists and
CMakePresets.json, the files its calls name, the pages and appearances there, the fonts DGX writes, the board's entry,
and of a build's sdkconfig, or of the project's sdkconfig.<BOARD> of its preset, the lines of the panel alone. What is written: the files the project's dgx_ui_tree(),
dgx_ui_appearance() and dgx_ui_names() calls name, read at each write, and pages and appearances already there, of
.json or .txt; never a file or folder of a dot, nor one the build reads by its name. The writes besides: a new page,
its file where none is and its dgx_ui_tree() at the end of its component's CMakeLists; a font's dgx_font_need(), and
dgx_fonts_files() where none is, at the end of it; an appearance for a page, its file where none is, its
dgx_ui_appearance() before the page's line and APPEARANCE in the page's call; and, out of the project, the pool of the
fonts it makes, ~/.cache/dgx-ui/fonts. What it runs: the writer of pictures and the maker of fonts of the project's own
DGX, held to its CHECKSUMS.json, apart; fontconfig's fc-list for the faces of the computer.
"""
import argparse
import base64
import hashlib
import http.server
import json
import os
import pathlib
import posixpath
import re
import secrets
import signal
import subprocess
import sys
import tempfile
import threading
import urllib.parse

ROOT = pathlib.Path(__file__).resolve().parent.parent  # the copy of dgx-ui this runs from
# the font of the icons dgx-ui brings (icons/README.md): a face of its own in Add a font, written into a need by the
# variable its project_include.cmake sets, made for the panel of the file of this copy
ICONS_FACE = "dgx-ui.icons"
ICONS_FONT = ROOT / "icons" / "MaterialSymbolsRounded-Fill.ttf"
ICONS_NAMES = ROOT / "icons" / "material_symbols.codepoints"
ICONS_SOURCE = "${DGX_UI_ICONS_FONT}"
UMASK = os.umask(0o022)  # the process's umask, read once at the start, when no other thread makes a file
os.umask(UMASK)
ADDRESS = "127.0.0.1"  # this computer only: bound to it, and the Host of every request
SERVED = ROOT / "editor"  # the builder's files: nothing else of the component is served
DEFAULT_PORT = 8741  # fixed, so that the page's origin, and the settings it keeps in the browser, stay from run to run
LONGEST_BODY = 4 * 1024 * 1024
TIMEOUT_S = 20  # a connection that sends nothing for so long is closed: a body cut short ends so too
SERVER_API = 3  # the calls of the server the builder's page makes: a page of another number is not served by this one
# what a page served may do: its own scripts and module, its own address to call, nothing of another host. Vue compiles
# the builder's templates in the browser by Function(), so 'unsafe-eval'; the preview's module needs 'wasm-unsafe-eval'.
# No frame-ancestors: the browser of VS Code shows the page in a frame of its own; a page of another site that frames it
# has not the token of the link, which no address carries to it
CSP = ("default-src 'self'; connect-src 'self'; img-src 'self' data: blob:; style-src 'self' 'unsafe-inline'; font-src 'self' data:; "
       "script-src 'self' 'unsafe-eval' 'wasm-unsafe-eval'; base-uri 'none'; form-action 'self'")

# what the builder writes: of these endings only. What it never writes, whatever a call names, compared in any case of
# letters (a disk of macOS or Windows takes cmakelists.txt for CMakeLists.txt): a file or folder of a dot, a tool's; a
# file the build or CMake reads by its name, sdkconfig* and dependencies.lock* of no such ending; a folder of the build's
WRITTEN_SUFFIXES = (".json", ".txt")
NEVER_WRITTEN = ("cmakelists.txt", "cmakecache.txt", "requirements.txt")
NEVER_WRITTEN_PREFIXES = ("sdkconfig", "dependencies.lock")
NEVER_UNDER = ("build", "managed_components")

# the calls whose files the builder edits, the CMakeLists it reads them in (components/<name>/ too), the words of
# theirs that are no file, and the folders whose pages it does not look for
CALLS = re.compile(r"(?<![A-Za-z0-9_])(dgx_ui_tree|dgx_ui_appearance|dgx_ui_names|dgx_image_needs_file|dgx_ui_program|dgx_ui_tcl_program)[ \t]*\(",
                   re.IGNORECASE)
NEEDS_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_image_needs_file[ \t]*\(", re.IGNORECASE)
CALL_LISTS = ("CMakeLists.txt", "main/CMakeLists.txt")
CALL_KEYWORDS = ("PREFIX", "NAMES", "APPEARANCE", "HEADERS", "LOOK", "PAGE")
# a program in Tcl, dgx_ui_tcl_program(<script> [LOOK <appearance>] [PAGE <page>...]): its script read, and written only
# by what it lacks added (script_add()); the appearance dgx-ui brings, when the line names none, read from the project's
# copy of dgx-ui, never written
TCL_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_ui_tcl_program[ \t]*\(", re.IGNORECASE)
DEFAULT_LOOKS = ("managed_components/jef-sure__dgx-ui/looks/default_look.json", "components/jef-sure__dgx-ui/looks/default_look.json")
NOT_SEARCHED = ("node_modules", "managed_components", "dist", "vendor")

# what the builder reads besides what a call names and the pages and appearances there: the preset, the board's entry
# of jef-sure/boards, the fonts DGX writes; of a build's sdkconfig only the lines of the computer's board's panel
FONTS_INDEX = "dgx_fonts-files.txt"
IMAGES_INDEX = "dgx_images-files.txt"
# a picture: a PNG written beside a file of pictures' needs, and made a file of DGX by the writer of the project's own
# copy of DGX, of the registry: its words, its time, what it may print
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
PICTURE_WORDS = {"bits": (1, 4, 8, 16), "ink": ("dark", "light")}
WRITER_S = 30
WRITER_SAID = 4096
LONGEST_PICTURE = 16 * 1024 * 1024
# the size a picture may have, read of its PNG's head before the writer runs: DGX's writer takes a picture into memory
# whole, 4 bytes a pixel, so a small file of one colour may ask for gigabytes
WIDEST_PICTURE = 4096
MOST_PIXELS = 4 * 1024 * 1024
DGX_COPY = "managed_components/jef-sure__dgx"
BOARD_FILES = (re.compile(r"components/local-boards/boards/[a-z0-9_]+/board\.json"),
               re.compile(r"managed_components/jef-sure__boards/catalog/boards/[a-z0-9_]+/board\.json"))
SDKCONFIG_SHOWN = re.compile(rb"^CONFIG_BOARD_(?:DISPLAY|HOST)_(?:WIDTH|HEIGHT|COLOR_BITS)=[0-9]+[ \t\r]*$", re.M)


def inside(root, path):
    """Whether a real path lies in the real root, or is it."""
    return path == root or path.startswith(root + os.sep)


def without_comments(text):
    """A CMakeLists' text with its comments made spaces, a quoted # kept."""
    out, quoted, k = [], False, 0
    while k < len(text):
        c = text[k]
        if quoted:
            out.append(c)
            if c == "\\" and k + 1 < len(text):
                k += 1
                out.append(text[k])
            elif c == '"':
                quoted = False
        elif c == '"':
            quoted = True
            out.append(c)
        elif c == "#":
            while k < len(text) and text[k] != "\n":
                out.append(" ")
                k += 1
            continue
        else:
            out.append(c)
        k += 1
    return "".join(out)


def call_words(text, start):
    """The words of a call's arguments from just after its "(" to its ")", their quotes taken off."""
    words, word, quoted, depth, k = [], [], False, 1, start
    while k < len(text) and depth:
        c = text[k]
        if quoted:
            if c == "\\" and k + 1 < len(text):
                k += 1
                word.append(text[k])
            elif c == '"':
                quoted = False
            else:
                word.append(c)
        elif c == '"':
            quoted = True
        elif c in "()":
            depth += 1 if c == "(" else -1
        elif c.isspace():
            if word:
                words.append("".join(word))
                word = []
        else:
            word.append(c)
        k += 1
    if word:
        words.append("".join(word))
    return words


def called_files(root):
    """The paths of the project that a call of dgx_ui_tree(), dgx_ui_appearance() or dgx_ui_names() in its CMakeLists
    names: each word of its arguments but the keywords, from the folder of its CMakeLists. Wider than the builder's own
    reading of them (no block, variable or form of argument is told apart): what the builder writes is among them."""
    lists = list(CALL_LISTS)
    try:
        lists += [f"components/{name}/CMakeLists.txt" for name in sorted(os.listdir(os.path.join(root, "components")))]
    except OSError:
        pass
    named = set()
    for rel in lists:
        try:
            with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as source:
                text = without_comments(source.read(LONGEST_BODY))
        except OSError:
            continue
        folder = posixpath.dirname(rel)
        for call in CALLS.finditer(text):
            for word in call_words(text, call.end()):
                if word in CALL_KEYWORDS or word.startswith("/"):
                    continue
                path = posixpath.normpath(posixpath.join(folder, word))
                if path != ".." and not path.startswith("../"):
                    named.add(path)
    return named


def page_there(path):
    """Whether a file is a description as the builder finds one: a .json holding "dgx-ui" and "tree", a page, or "dgx-ui"
    and "colors", an appearance, read as JSON, or by its text when it does not read (one there to be mended)."""
    try:
        with open(path, "rb") as source:
            data = source.read(LONGEST_BODY)
    except OSError:
        return False
    try:
        doc = json.loads(data)
        return isinstance(doc, dict) and "dgx-ui" in doc and ("tree" in doc or "colors" in doc)
    except ValueError:
        return re.search(rb'"dgx-ui"[\s\S]*"(tree|colors)"', data) is not None


def in_build(root, real):
    """Whether a file lies in a folder of a build: one holding CMakeCache.txt, or under it."""
    for above in [os.path.dirname(real), *(str(parent) for parent in pathlib.Path(os.path.dirname(real)).parents)]:
        if not inside(root, above):
            return False
        if os.path.exists(os.path.join(above, "CMakeCache.txt")):
            return True
    return False


def font_listed(root, rel):
    """Whether a path is a file of the fonts DGX writes: build/dgx_fonts/ or build/<board>/dgx_fonts/, its index or a
    file its index names."""
    parts = rel.split("/")
    if not (len(parts) in (3, 4) and parts[0] == "build" and parts[-2] == "dgx_fonts"):
        return False
    if parts[-1] == FONTS_INDEX:
        return True
    try:
        with open(os.path.join(root, *parts[:-1], FONTS_INDEX), encoding="utf-8", errors="replace") as index:
            return any(len(words) >= 2 and words[1] == parts[-1] for words in (line.split() for line in index.read(LONGEST_BODY).splitlines()))
    except OSError:
        return False


def image_listed(root, rel):
    """Whether a path is a file of the pictures DGX makes: build/dgx_images/ or build/<board>/dgx_images/, its index or
    a file its index names."""
    parts = rel.split("/")
    if not (len(parts) in (3, 4) and parts[0] == "build" and parts[-2] == "dgx_images"):
        return False
    if parts[-1] == IMAGES_INDEX:
        return True
    try:
        with open(os.path.join(root, *parts[:-1], IMAGES_INDEX), encoding="utf-8", errors="replace") as index:
            return any(len(words) >= 2 and words[1] == parts[-1] for words in (line.split() for line in index.read(LONGEST_BODY).splitlines()))
    except OSError:
        return False


def needs_files(root):
    """The files of pictures' needs the project's dgx_image_needs_file() calls name, as called_files() finds them."""
    lists = list(CALL_LISTS)
    try:
        lists += [f"components/{name}/CMakeLists.txt" for name in sorted(os.listdir(os.path.join(root, "components")))]
    except OSError:
        pass
    named = set()
    for rel in lists:
        try:
            with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as source:
                text = without_comments(source.read(LONGEST_BODY))
        except OSError:
            continue
        for call in NEEDS_CALL.finditer(text):
            for word in call_words(text, call.end()):
                path = posixpath.normpath(posixpath.join(posixpath.dirname(rel), word))
                if not word.startswith("/") and path != ".." and not path.startswith("../"):
                    named.add(path)
    return named


def needed_pngs(root):
    """The PNG files the lines of the project's files of pictures' needs name: the words after PNG, quoted when they
    hold a space, from the folder of the file, as DGX reads them."""
    keywords = {"BITS", "INDEXED", "PIXELS", "REDUCE", "DITHER", "INK", "ALPHA", "BACKGROUND", "ORIGIN"}
    named = set()
    for rel in needs_files(root):
        try:
            with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as source:
                lines = source.read(LONGEST_BODY).splitlines()
        except OSError:
            continue
        for line in lines:
            words = re.findall(r'"[^"]*"|[^\s"]+', line.split("#", 1)[0] if '"' not in line else line)
            if len(words) < 3 or words[1] != "PNG":
                continue
            for word in words[2:]:
                if word in keywords:
                    break
                path = posixpath.normpath(posixpath.join(posixpath.dirname(rel), word.strip('"')))
                if path != ".." and not path.startswith("../"):
                    named.add(path)
    return named


def png_problem(root, rel, data):
    """What is wrong with a write of a picture, or None: a PNG by its signature and its ending, into the folder of a file
    of pictures' needs or below it, of no dot, out of build/ and managed_components/; a new file, or one a need names. The
    folder images/ beside the file of needs is made when it is not there."""
    if not isinstance(rel, str) or "\\" in rel or "\0" in rel or rel.startswith("/") or any(part in ("", ".", "..") for part in rel.split("/")):
        return "a path within the project, by / and of no empty part, no . and no .."
    if not rel.casefold().endswith(".png") or not data.startswith(PNG_SIGNATURE):
        return "the builder writes a picture as a PNG: a file of .png, its bytes those of a PNG"
    if any(part.startswith(".") for part in rel.split("/")) or rel.split("/")[0].casefold() in NEVER_UNDER:
        return "nothing of a dot, nor under build/ or managed_components/, is written"
    real = os.path.realpath(os.path.join(root, rel))
    if not inside(root, real):
        return "a path that leads out of the project"
    folders = {posixpath.dirname(needs) for needs in needs_files(root)}
    folder = posixpath.dirname(rel)
    if not any(folder == above or folder.startswith(above + "/") if above else True for above in folders):
        return "a picture is written beside the file of pictures' needs a dgx_image_needs_file() call names, or below it"
    if os.path.exists(real) and rel not in needed_pngs(root):
        return f"{rel} is there and no need names it: a picture is written anew, or over one a need names"
    if not os.path.isdir(os.path.dirname(real)) and not (posixpath.basename(folder) == "images" and posixpath.dirname(folder) in folders):
        return "a picture of a folder that is there, or of images/ beside the file of needs"
    return None


def dgx_writer(root):
    """The writer of the files of pictures of the project's own copy of DGX, the registry's in managed_components, held to
    its CHECKSUMS.json; else what to say. Never a path a request gives."""
    copy = os.path.realpath(os.path.join(root, *DGX_COPY.split("/")))
    if not os.path.isdir(copy) or not inside(os.path.realpath(os.path.join(root, "managed_components")), copy):
        return None, f"the project has no copy of DGX of the registry in {DGX_COPY}: the picture is not made; take jef-sure/dgx from the registry"
    tool = os.path.join(copy, "tools", "dgx_images.py")
    if not os.path.isfile(tool):
        return None, "the project's DGX makes no files of pictures: the picture is not made; DGX 0.12.10 or a later one"
    sums = os.path.join(copy, "CHECKSUMS.json")
    if not os.path.isfile(sums):
        return None, f"DGX here is not the registry's copy (no CHECKSUMS.json in {DGX_COPY}): the picture is not made; take jef-sure/dgx from the registry"
    try:
        with open(sums, encoding="utf-8") as listed:
            files = {one["path"]: one["hash"] for one in json.load(listed)["files"]}
        with open(tool, "rb") as data:
            held = files.get("tools/dgx_images.py") == hashlib.sha256(data.read()).hexdigest()
    except (OSError, ValueError, KeyError, TypeError):
        held = False
    if not held:
        return None, f"{DGX_COPY}/tools/dgx_images.py is not as its CHECKSUMS.json says: the picture is not made"
    return tool, None


def png_size(data):
    """The width and the height of a PNG by its head, IHDR, the first part after the signature; None when it is not."""
    if len(data) < 24 or data[8:16] != b"\0\0\0\x0dIHDR":
        return None
    return int.from_bytes(data[16:20], "big"), int.from_bytes(data[20:24], "big")


def run_apart(command, folder, env, seconds):
    """A maker of DGX's run in a folder: (its code, the first WRITER_SAID bytes it printed), or (None, "") when it did not
    finish in time: it and all it started are ended. What it prints is read as it comes, the rest let go."""
    group = {} if os.name == "nt" else {"start_new_session": True}
    run = subprocess.Popen(command, cwd=folder, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **group)
    kept = bytearray()

    def drain():
        while chunk := run.stdout.read(65536):
            kept.extend(chunk[:max(0, WRITER_SAID - len(kept))])
    reader = threading.Thread(target=drain, daemon=True)
    reader.start()
    try:
        code = run.wait(timeout=seconds)
    except subprocess.TimeoutExpired:
        code = None
    if os.name != "nt":  # what it started and left running too
        try:
            os.killpg(run.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass
    elif code is None:
        run.kill()
    run.wait()
    reader.join(5)
    if not reader.is_alive():
        run.stdout.close()
    return code, "" if code is None else kept.decode("utf-8", errors="replace").strip()


def make_picture(root, asked):
    """A file of DGX of the PNG files given, by the writer of the project's DGX, run apart: the server's own Python with
    -I, a fresh folder, an environment of PATH alone, a time, what it prints bounded. Its bytes, or the words of what is
    wrong."""
    pngs = asked.get("pngs") if isinstance(asked, dict) else None
    if not isinstance(pngs, list) or not 1 <= len(pngs) <= 64 or not all(isinstance(one, str) for one in pngs):
        return None, "the PNG files of the picture, 1 to 64, each as base64"
    try:
        datas = [base64.b64decode(one, validate=True) for one in pngs]
    except ValueError:
        return None, "the PNG files of the picture, each as base64"
    if not all(data.startswith(PNG_SIGNATURE) for data in datas):
        return None, "a file given is not a PNG"
    sizes = [png_size(data) for data in datas]
    if None in sizes:
        return None, "a file given is not a PNG: its head, IHDR, is not its first part"
    limits = f"the builder takes pictures of up to {WIDEST_PICTURE} pixels a side and 4 Mpx in all"
    for width, height in sizes:
        if width > WIDEST_PICTURE or height > WIDEST_PICTURE:
            return None, f"a picture of {width}x{height}: {limits}"
    if sum(width * height for width, height in sizes) > MOST_PIXELS:
        return None, f"{len(sizes)} pictures of {sum(width * height for width, height in sizes)} pixels in all: {limits}"
    bits, ink, background, mask = asked.get("bits"), asked.get("ink"), asked.get("background"), asked.get("mask") is True
    if bits not in PICTURE_WORDS["bits"] or (ink is not None and ink not in PICTURE_WORDS["ink"]) or \
            (background is not None and not (isinstance(background, str) and re.fullmatch(r"[0-9a-fA-F]{6}", background))):
        return None, "bits 1, 4, 8 or 16; ink dark or light; a background of six hex digits"
    if mask and bits not in (4, 8):
        return None, "a mask is of 4 or 8 bits"
    tool, said = dgx_writer(root)
    if not tool:
        return None, said
    with tempfile.TemporaryDirectory(prefix="dgx-ui-picture-") as folder:
        names = []
        for k, data in enumerate(datas):
            names.append(f"picture{k}.png")
            with open(os.path.join(folder, names[-1]), "wb") as out:
                out.write(data)
        words = ["PNG", *names, "BITS", str(bits)] + (["MASK"] if mask else []) + (["REDUCE"] if asked.get("reduce") is True else []) + \
            (["DITHER"] if asked.get("dither") is True else [])
        words += (["INK", ink.upper()] if ink else []) + (["BACKGROUND", background] if background else [])
        env = {"PATH": os.environ.get("PATH", "")}
        if os.name == "nt" and "SYSTEMROOT" in os.environ:
            env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]  # Python itself does not start on Windows without it
        code, kept = run_apart([sys.executable, "-I", tool, "make", "made.dgxi", *words], folder, env, WRITER_S)
        if code is None:
            return None, f"DGX's writer did not finish in {WRITER_S} s: the picture is not made"
        if code != 0:
            return None, kept or "DGX's writer refused the picture"
        made = os.path.join(folder, "made.dgxi")
        if not os.path.isfile(made) or os.path.getsize(made) > LONGEST_PICTURE:
            return None, f"DGX's writer made no file of at most {LONGEST_PICTURE} bytes"
        with open(made, "rb") as data:
            return data.read(), None


def project_name(root):
    """The project's name as boards' page names it: the first project(<name>) of the root CMakeLists.txt, else the
    folder's name; so that the two pages name one project alike."""
    try:
        with open(os.path.join(root, "CMakeLists.txt"), encoding="utf-8", errors="replace") as lists:
            found = re.search(r"^\s*project\(\s*([^\s)]+)", lists.read(LONGEST_BODY), re.M)
    except OSError:
        found = None
    return found.group(1) if found else os.path.basename(root)


def preset_board(root):
    """The BOARD of the project's "default" configure preset (CMakePresets.json), a word of [a-z0-9_]; None when
    there is none, read now as the person may have changed the board."""
    try:
        with open(os.path.join(root, "CMakePresets.json"), encoding="utf-8") as presets:
            found = json.load(presets).get("configurePresets", [])
    except (OSError, ValueError, AttributeError):
        return None
    for preset in found if isinstance(found, list) else []:
        if isinstance(preset, dict) and preset.get("name") == "default":
            board = (preset.get("cacheVariables") or {}).get("BOARD") if isinstance(preset.get("cacheVariables"), dict) else None
            return board if isinstance(board, str) and re.fullmatch(r"[a-z0-9_]+", board) else None
    return None


def reading(root, rel, real):
    """What is wrong with a read of a file, or None, and whether only its lines of the panel are given: the builder reads
    the project's CMakeLists and CMakePresets.json, the files its calls name, the pages and appearances there, the fonts
    DGX writes and the board's entry; never a file or folder of a dot, nor dependencies.lock, and of an sdkconfig only
    that of a build or the project's own of its preset's board (sdkconfig.<BOARD>, where a preset of boards keeps it),
    and of it only the panel's lines."""
    written = os.path.relpath(real, root).replace(os.sep, "/")
    for path in (rel, written):
        if any(part.startswith(".") for part in path.split("/")):
            return "nothing of a dot is read: a folder or file of a tool's", False
    name = written.split("/")[-1].casefold()
    if name == "sdkconfig" and in_build(root, real):
        return None, True
    board = preset_board(root) if written.startswith("sdkconfig.") else None
    if board and written == f"sdkconfig.{board}":
        return None, True
    if name.startswith(NEVER_WRITTEN_PREFIXES):
        return f"{written.split('/')[-1]} is not read by the builder", False
    # by the file a link leads to, as a write goes: a link of a list's name to another file is not the list
    if written in {*CALL_LISTS, "CMakePresets.json"} or re.fullmatch(r"components/[^/]+/CMakeLists\.txt", written):
        return None, False
    named = called_files(root)
    if written in named and name.endswith((*WRITTEN_SUFFIXES, ".tcl")):
        return None, False
    if written in DEFAULT_LOOKS:
        return None, False
    if any(pattern.fullmatch(written) for pattern in BOARD_FILES) or font_listed(root, written) or image_listed(root, written):
        return None, False
    if written in needed_pngs(root):
        return None, False
    searched = not any(part.casefold() in NOT_SEARCHED or part.casefold().startswith("build") for part in written.split("/")[:-1])
    if searched and name.endswith(".json") and page_there(real):
        return None, False
    return ("the builder reads the project's CMakeLists, the files its calls name, the pages and appearances there, the "
            "fonts DGX writes and the board of its preset"), False


def problem_of(root, rel, writing=False, listing=False, adding=False):
    """What is wrong with a path of the project a call names, or None: relative, of no empty part, no "." or "..", no
    backslash and no NUL, leading nowhere out of the project, links followed; a read by the rule of what is read, a
    write by the rule of what is written, into a folder that is there. Adding, a new page that no call names yet: by the
    same rule but the call's, and only where no file is."""
    if not isinstance(rel, str) or "\\" in rel or "\0" in rel:
        return "a path of the project, by / and of no backslash"
    if rel == "" and listing:
        return None
    if rel.startswith("/"):
        return "a path within the project, not from the root of the disk"
    parts = rel.split("/")
    if any(part in ("", ".", "..") for part in parts):
        return "a path of no empty part, no . and no .."
    real = os.path.realpath(os.path.join(root, rel))
    if not inside(root, real):
        return "a path that leads out of the project"
    if listing and any(part.startswith(".") for path in (rel, os.path.relpath(real, root).replace(os.sep, "/")) for part in path.split("/") if part != "."):
        return "nothing of a dot is listed: a folder of a tool's"
    if not writing and not listing and os.path.isfile(real):
        return reading(root, rel, real)[0]
    if writing:
        # what is never written, by the path as it is named and by the file its links lead to
        written = os.path.relpath(real, root).replace(os.sep, "/")
        for path in (rel, written):
            parts = [part.casefold() for part in path.split("/")]
            name = parts[-1]
            if any(part.startswith(".") for part in parts):
                return "nothing of a dot is written: a folder or file of a tool's"
            if not name.endswith(WRITTEN_SUFFIXES):
                return "the builder writes descriptions and appearances of .json and names files of .txt only"
            if name in NEVER_WRITTEN or name.startswith(NEVER_WRITTEN_PREFIXES) or (name.startswith("cmake") and name.endswith(".json")):
                return f"{path.split('/')[-1]} is the build's own: not written by the builder"
            if any(part in NEVER_UNDER for part in parts[:-1]):
                return "nothing is written under build/ or managed_components/"
        folder = os.path.dirname(real)
        if not os.path.isdir(folder):
            return "a file of a folder that is there: no folder is made"
        for above in [folder, *(str(parent) for parent in pathlib.Path(folder).parents)]:
            if not inside(root, above):
                break
            if os.path.exists(os.path.join(above, "CMakeCache.txt")):
                return "nothing is written in a folder of a build, one holding CMakeCache.txt"
        if adding:
            there = os.path.lexists(real) or os.path.lexists(os.path.join(root, rel))
            return f"{rel}: a file there already" if there else None
        # what is written: a file a call names, read now, as the person may have changed the CMakeLists; or a page there
        named = called_files(root)
        if rel not in named and written not in named:
            searched = not any(part.casefold() in NOT_SEARCHED or part.casefold().startswith("build") for part in written.split("/")[:-1])
            if not (searched and written.endswith(".json") and page_there(real)):
                return "the builder writes the files the project's dgx_ui_tree(), dgx_ui_appearance() and dgx_ui_names() calls name, and pages and appearances already there"
    return None


def write_file(root, rel, data):
    """The bytes into the file the path names, its links followed: a file beside it first, put in its place at once. A file
    there keeps its mode; a new one takes the mode a file made anew takes here, 0666 less the umask, not the 0600 of the
    file beside."""
    target = os.path.realpath(os.path.join(root, rel))
    mode = os.stat(target).st_mode & 0o7777 if os.path.isfile(target) else 0o666 & ~UMASK
    handle, temporary = tempfile.mkstemp(dir=os.path.dirname(target), prefix=".dgx_ui_serve.")
    try:
        with os.fdopen(handle, "wb") as out:
            out.write(data)
        os.chmod(temporary, mode)
        os.replace(temporary, target)
    except BaseException:
        if os.path.exists(temporary):
            os.remove(temporary)
        raise


# a new page: the folder of a component it goes into, the name of C its file and tree take, a file of a call's word
PAGE_FOLDER = re.compile(r"main|components/[A-Za-z0-9_][A-Za-z0-9_+-]*")
PAGE_NAME = re.compile(r"[A-Za-z_][A-Za-z0-9_]{0,22}")
CALL_WORD = re.compile(r"[A-Za-z0-9_][A-Za-z0-9_+./-]*")
REGISTER = re.compile(r"(?<![A-Za-z0-9_])idf_component_register[ \t]*\(", re.IGNORECASE)


def page_call(name, names=None, appearance=None):
    """The line of a new page in its component's CMakeLists: dgx_ui_tree() of its file, its names file and appearance
    by the words the CMakeLists gives them."""
    return f"dgx_ui_tree({name}.json" + (f" NAMES {names}" if names else "") + (f" APPEARANCE {appearance}" if appearance else "") + ")"


def component_lists(root, folder):
    """The CMakeLists of a component's folder, main or components/<name>, the builder may add a line to: (its path, its
    text, None), or (None, None, what is wrong). The project's own file, of UTF-8, calling idf_component_register()."""
    if not isinstance(folder, str) or not PAGE_FOLDER.fullmatch(folder):
        return None, None, "a component's folder: main/ or components/<name>/"
    lists = f"{folder}/CMakeLists.txt"
    problem = problem_of(root, lists)
    if problem:
        return None, None, problem
    real_lists = os.path.realpath(os.path.join(root, lists))
    if os.path.islink(os.path.join(root, lists)) or not os.path.isfile(real_lists) or in_build(root, real_lists):
        return None, None, f"{lists}: no such file, or not the project's own"
    try:
        with open(real_lists, "rb") as source:
            before = source.read(LONGEST_BODY + 1)
        listed = before.decode("utf-8")
    except (OSError, UnicodeDecodeError):
        return None, None, f"{lists}: not read as UTF-8"
    if len(before) > LONGEST_BODY or not REGISTER.search(without_comments(listed)):
        return None, None, f"{lists}: not a component's, no idf_component_register()"
    return lists, listed, None


def with_lines(listed, lines, before=None):
    """A CMakeLists' text with lines put at its end, or before its line of number before (from 1); its line ends kept."""
    end = "\r\n" if "\r\n" in listed else "\n"
    if before is None:
        return listed + ("" if listed == "" or listed.endswith("\n") else end) + "".join(line + end for line in lines)
    rows = listed.splitlines(keepends=True)
    return "".join(rows[:before - 1]) + "".join(line + end for line in lines) + "".join(rows[before - 1:])


# the files of the program the builder wrote, by the hash of their text: one of them is the builder's while it is as written,
# and after a change, or a clone that has no list, the person's. A list of the project's own, as build/ is
WRITTEN = ".dgx-ui/written.json"


def digest(data):
    """The hash a file is known by: of its bytes, every CRLF made LF, so that a line end of another editor keeps it ours."""
    return hashlib.sha256(data.replace(b"\r\n", b"\n")).hexdigest()


def written(root):
    """The list of the files the builder wrote: path to hash; empty when there is none or it does not read."""
    try:
        with open(os.path.join(root, WRITTEN), "rb") as source:
            listed = json.loads(source.read(LONGEST_BODY))
    except (OSError, ValueError):
        return {}
    return {rel: hash_ for rel, hash_ in listed.items() if isinstance(rel, str) and isinstance(hash_, str)} if isinstance(listed, dict) else {}


def keep_written(root, changes):
    """The list given the hashes of files written, a None dropping a path; written whole, beside first."""
    listed = written(root)
    for rel, hash_ in changes.items():
        if hash_ is None:
            listed.pop(rel, None)
        else:
            listed[rel] = hash_
    os.makedirs(os.path.join(root, os.path.dirname(WRITTEN)), exist_ok=True)
    write_file(root, WRITTEN, (json.dumps(listed, indent=2, sort_keys=True) + "\n").encode())


def state_of(root, rel, data):
    """Whose a file of the project is, before data is written over it: "new" where none is, "same" where it holds data
    already, "ours" while its hash is the one the list keeps, else "changed", the person's."""
    path = os.path.join(root, rel)
    if not os.path.isfile(path):
        return "new"
    with open(path, "rb") as source:
        there = source.read()
    if data is not None and there == data:
        return "same"
    return "ours" if written(root).get(rel) == digest(there) else "changed"


# the main source of a project as it is made, which the builder may write over: ESP-IDF's empty program (kept here for a
# server started outside an ESP-IDF shell, and read from $IDF_PATH where there is one) and boards' hello
PRISTINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pristine")
IDF_SAMPLE = "tools/templates/sample_project/main/main.c"
BOARDS_HELLO = "managed_components/jef-sure__boards/examples/hello/main/main.c"
SRCS_END = re.compile(r"[A-Z][A-Z_]+")  # the next keyword of idf_component_register()


def main_source(root):
    """The main source of the project: the one .c of SRCS of idf_component_register() in main/CMakeLists.txt, as
    idf.py create-project names it after the project; None for none, several, or a variable."""
    try:
        with open(os.path.join(root, "main", "CMakeLists.txt"), encoding="utf-8") as source:
            text = without_comments(source.read(LONGEST_BODY))
    except (OSError, UnicodeDecodeError):
        return None
    calls = list(REGISTER.finditer(text))
    if len(calls) != 1:
        return None
    words = call_words(text, calls[0].end())
    if "SRCS" not in words:
        return None
    sources = []
    for word in words[words.index("SRCS") + 1:]:
        if SRCS_END.fullmatch(word):
            break
        sources.append(word)
    if len(sources) != 1 or not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]*\.c", sources[0]):
        return None
    return f"main/{sources[0]}"


def plain_text(data):
    """A text compared aside from its line ends and the blanks at the end of its lines and of the whole."""
    return "\n".join(line.rstrip() for line in data.decode("utf-8", "replace").replace("\r\n", "\n").split("\n")).strip()


def pristine_texts(root):
    """The texts of a main source as a project is made: the kept sample of ESP-IDF, that of $IDF_PATH, boards' hello."""
    paths = [os.path.join(PRISTINE, "idf_sample_main.c"), os.path.join(root, BOARDS_HELLO)]
    if os.environ.get("IDF_PATH"):
        paths.append(os.path.join(os.environ["IDF_PATH"], IDF_SAMPLE))
    texts = []
    for path in paths:
        try:
            with open(path, "rb") as source:
                texts.append(source.read(LONGEST_BODY))
        except OSError:
            pass
    return texts


def main_state(root):
    """{"path", "state"}: the main source, and "pristine" while it is as the project was made, "ours" while it is as the
    builder wrote it, "yours" when it is the person's, "none" with no one main source."""
    rel = main_source(root)
    path = os.path.join(root, rel) if rel else None
    if not rel or not os.path.isfile(path) or os.path.islink(path):
        return {"path": rel, "state": "none"}
    with open(path, "rb") as source:
        there = source.read(LONGEST_BODY)
    if plain_text(there) in {plain_text(text) for text in pristine_texts(root)}:
        return {"path": rel, "state": "pristine"}
    return {"path": rel, "state": "ours" if state_of(root, rel, None) == "ours" else "yours"}


class Journal:
    """What the builder's forms wrote to the disk, so that a write can be taken back: the last JOURNAL_KEPT writes, in the
    server's memory and gone with it. A write keeps the bytes each file had before it (None, a file not there) and the
    hash of what it wrote; taken back only while every file is still as it was written, else nothing restored."""

    JOURNAL_KEPT = 20

    def __init__(self):
        self.entries, self.count = {}, 0

    @staticmethod
    def bytes_of(root, rel):
        path = os.path.join(root, rel)
        if not os.path.isfile(path):
            return None
        with open(path, "rb") as source:
            return source.read()

    def begin(self, root, rels):
        """Before a write: the files it may change, as they are."""
        return {rel: self.bytes_of(root, rel) for rel in rels}

    def done(self, root, entry):
        """After the write: its id, by which it is taken back."""
        self.count += 1
        key = f"w{self.count}"
        after = {rel: self.bytes_of(root, rel) for rel in entry}
        self.entries[key] = {rel: (before, None if after[rel] is None else hashlib.sha256(after[rel]).hexdigest())
                             for rel, before in entry.items() if before != after[rel]}
        while len(self.entries) > self.JOURNAL_KEPT:
            del self.entries[next(iter(self.entries))]
        return key

    @classmethod
    def restore(cls, root, entry):
        """The files of a write not done put back as they were before it, each that changed; the paths that could not be."""
        left = []
        for rel, before in entry.items():
            try:
                if cls.bytes_of(root, rel) == before:
                    continue
                if before is None:
                    os.remove(os.path.join(root, rel))
                else:
                    write_file(root, rel, before)
            except OSError:
                left.append(rel)
        return left

    def undo(self, root, key):
        """The files of a write as they were before it: the paths restored, or ValueError naming what keeps it back."""
        entry = self.entries.get(key) if isinstance(key, str) else None
        if entry is None:
            raise ValueError("no such write: the server keeps the last ones while it runs")
        for rel, (_, written) in entry.items():
            now = self.bytes_of(root, rel)
            if (None if now is None else hashlib.sha256(now).hexdigest()) != written:
                raise ValueError(f"{rel}: changed since it was written, so nothing is taken back")
        for rel, (before, _) in entry.items():
            if before is None:
                os.remove(os.path.join(root, rel))
            else:
                write_file(root, rel, before)
        del self.entries[key]
        return list(entry)


def journaled(journal, root, rels, write):
    """write() run under the journal: its answer given the id of the write as "undo". A write that fails part way, by an
    error of the disk or a refusal, has every file it changed put back as it was: no change is left with no id to take it
    back; a file that cannot be put back is named in the error."""
    entry = journal.begin(root, rels)
    try:
        made, problem = write()
    except BaseException as error:
        left = journal.restore(root, entry)
        if left and isinstance(error, OSError):
            raise OSError(error.errno, f"{error.strerror or error}; not put back as it was: {', '.join(left)}", error.filename) from error
        raise
    if made is None:
        journal.restore(root, entry)
    else:
        made["undo"] = journal.done(root, entry)
    return made, problem


def written_by(path, asked):
    """The files a call of the forms may write, for the journal: None for a call that writes none of the project's."""
    if path in ("/project/fonts", "/project/code/lacks"):
        return None
    asked = asked if isinstance(asked, dict) else {}
    if path == "/project/code/add":
        rel = asked.get("path")
        return [rel, WRITTEN] if isinstance(rel, str) and not rel.startswith("/") and ".." not in rel.split("/") else []
    if path == "/project/script/add":
        rel = asked.get("path")
        return [rel] if isinstance(rel, str) and not rel.startswith("/") and ".." not in rel.split("/") else []
    folder = asked.get("folder")
    if path in ("/project/font-size", "/project/font-remove"):
        lists = asked.get("lists")
        folder = lists[:-len("/CMakeLists.txt")] if isinstance(lists, str) and lists.endswith("/CMakeLists.txt") else None
    if not isinstance(folder, str) or not PAGE_FOLDER.fullmatch(folder):
        return []
    rels = [f"{folder}/CMakeLists.txt"] + ([f"{folder}/images.txt"] if path == "/project/images" else []) + \
        ([f"{folder}/look.json"] if path == "/project/look" else [])
    if path == "/project/program":
        page = asked.get("page")
        return rels + [WRITTEN] + ([f"{folder}/{page}.c"] if isinstance(page, str) and PAGE_NAME.fullmatch(page) else [])
    name = asked.get("name")
    if path in ("/project/page", "/project/appearance", "/project/names") and isinstance(name, str) and PAGE_NAME.fullmatch(name):
        rels.append(f"{folder}/{name}.txt" if path == "/project/names" else f"{folder}/{name}.json")
    return rels


def tcl_pages(words):
    """The pages of the words of a line dgx_ui_tcl_program(): those after PAGE, up to another keyword."""
    pages, taking = [], False
    for word in words[1:]:
        if word in ("PAGE", "LOOK"):
            taking = word == "PAGE"
        elif taking:
            pages.append(word)
    return pages


def tcl_line(listed):
    """The line dgx_ui_tcl_program() of a CMakeLists: (where its call begins, where it ends past its ")", its words), or
    None for none."""
    clean = without_comments(listed)
    call = TCL_CALL.search(clean)
    end = call_end(clean, call.end()) if call else -1
    return (call.start(), end + 1, call_words(clean, call.end())) if call and end >= 0 else None


def tcl_scripts(root):
    """The scripts of the project's lines dgx_ui_tcl_program(), {path: the names of the procedures of its pages}."""
    found = {}
    for rel, text in project_lists(root).items():
        for call in TCL_CALL.finditer(text):
            words = call_words(text, call.end())
            if words and not words[0].startswith("/"):
                path = posixpath.normpath(posixpath.join(posixpath.dirname(rel), words[0]))
                if not path.startswith("../"):
                    found[path] = [posixpath.splitext(posixpath.basename(page))[0] for page in tcl_pages(words)]
    return found


# what the builder adds to a script: procedures with no body and variables set to 0, each of a name of Tcl, and lines of
# comment; nothing else
SCRIPT_ADDED = re.compile(r"(?:(?:# [^\n]*|proc [A-Za-z_][A-Za-z0-9_]* \{args\} \{\n\}|set [A-Za-z_][A-Za-z0-9_]* 0|)\n)+")


def script_add(root, asked):
    """What a script of a program in Tcl lacks, {"path", "hash", "text"}, added as the builder's Add what is missing asks:
    put before the line that loads a page of its line, a line of the page's name alone, else after the comments the
    script begins with, and never anything taken out or changed. Refused for a file changed since the builder read it,
    whose hash is not the one given; for a script no line names; for a text of other than empty procedures, variables
    and comments. ({}, None), or (None, what is wrong)."""
    rel, hash_given, text = (asked.get("path"), asked.get("hash"), asked.get("text")) if isinstance(asked, dict) else (None, None, None)
    scripts = tcl_scripts(root)
    if not isinstance(rel, str) or rel not in scripts or not os.path.isfile(os.path.join(root, rel)):
        return None, "a script a dgx_ui_tcl_program() line names"
    if problem_of(root, rel) is not None or not inside(root, os.path.realpath(os.path.join(root, rel))):
        return None, f"{rel}: not a file of the project the builder reads"
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY or not SCRIPT_ADDED.fullmatch(text):
        return None, "procedures with no body, variables set to 0 and comments"
    with open(os.path.join(root, rel), "rb") as source:
        there = source.read()
    if not isinstance(hash_given, str) or hashlib.sha256(there).hexdigest() != hash_given:
        return None, f"{rel}: changed since the builder read it: read it again"
    script = there.decode("utf-8", "replace")
    end = "\r\n" if "\r\n" in script else "\n"
    rows = script.splitlines(keepends=True)
    pages = set(scripts[rel])
    at = next((k for k, row in enumerate(rows) if row.strip() in pages), None)
    if at is None:  # after the comments it begins with
        at = 0
        while at < len(rows) and rows[at].lstrip().startswith("#"):
            at += 1
    added = text.replace("\n", end) + end
    after = "".join(rows[:at]) + added + "".join(rows[at:])
    write_file(root, rel, after.encode())
    return {}, None


def own_look(root, asked):
    """The appearance dgx-ui brings made the program's own, as the builder's Make it this program's asks it: {"folder"},
    the copy of the project's dgx-ui written as <folder>/look.json, and LOOK look.json put in the folder's line
    dgx_ui_tcl_program(), which named none. ({"path", "call"}, None), or (None, what is wrong), nothing written."""
    folder = asked.get("folder") if isinstance(asked, dict) else None
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    tcl = tcl_line(listed)
    if not tcl:
        return None, f"{lists}: no line dgx_ui_tcl_program()"
    start, end, words = tcl
    if "LOOK" in words:
        return None, f"{lists}: its line names an appearance of its own already"
    brought = next((path for path in DEFAULT_LOOKS if os.path.isfile(os.path.join(root, path))), None)
    if not brought:
        return None, "the project has no copy of dgx-ui to take its appearance from: build it once"
    rel = f"{folder}/look.json"
    problem = problem_of(root, rel, writing=True, adding=True)
    if problem:
        return None, problem
    with open(os.path.join(root, brought), "rb") as source:
        look = source.read(LONGEST_BODY)
    # named as its file: dgx_ui_c names the C of an appearance by its "name", the program by its file
    look = re.sub(rb'("name"\s*:\s*)"[^"]*"', rb'\1"look"', look, count=1)
    clean = without_comments(listed)
    script_end = clean.index(words[0], clean.index("(", start)) + len(words[0])
    call_text = listed[start:end]
    at = script_end - start
    call = call_text[:at] + " LOOK look.json" + call_text[at:]
    write_file(root, rel, look)
    try:
        write_file(root, lists, (listed[:start] + call + listed[end:]).encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    return {"path": rel, "call": call}, None


def new_page(root, asked):
    """A new page, as the builder's New page asks it: {"folder", "name", "names", "appearance", "text"}. The page written
    as <folder>/<name>.json, and its dgx_ui_tree() put at the end of <folder>/CMakeLists.txt, a component's, the one
    CMakeLists the builder writes and this the one line. A names file or appearance is one a call names already, by its
    word from the folder. Returns ({"path", "from", "call"}, None), or (None, what is wrong), nothing written."""
    if not isinstance(asked, dict):
        return None, "not an object"
    folder, name, text = asked.get("folder"), asked.get("name"), asked.get("text")
    if not isinstance(folder, str) or not PAGE_FOLDER.fullmatch(folder):
        return None, "a page goes into main/ or components/<name>/"
    if not isinstance(name, str) or not PAGE_NAME.fullmatch(name) or name.lower().startswith("dgx_"):
        return None, "a page's name is a name of C of at most 23 characters, not of dgx_"
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    named, words = called_files(root), {}
    for key in ("names", "appearance"):
        word = asked.get(key)
        if word is None:
            continue
        if not isinstance(word, str) or not CALL_WORD.fullmatch(word) or posixpath.normpath(posixpath.join(folder, word)) not in named:
            return None, f"the {key} of a new page is one a call of the project names"
        words[key] = word
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY:
        return None, "a page's text"
    try:
        doc = json.loads(text)
    except ValueError:
        return None, "a page's text is JSON"
    if not isinstance(doc, dict) or "dgx-ui" not in doc or not isinstance(doc.get("tree"), dict):
        return None, 'a page holds "dgx-ui" and "tree"'
    rel = f"{folder}/{name}.json"
    problem = problem_of(root, rel, writing=True, adding=True)
    if problem:
        return None, problem
    call = page_call(name, words.get("names"), words.get("appearance"))
    after = with_lines(listed, [call])
    tcl = tcl_line(listed)
    if tcl:  # a program in Tcl: the page one more of its line's PAGE, its appearance the line's
        start, end, words_of = tcl
        if "PAGE" in words_of and "LOOK" in words_of[words_of.index("PAGE"):]:  # PAGE not the last: the line written anew
            look = words_of[words_of.index("LOOK") + 1] if words_of.index("LOOK") + 1 < len(words_of) else None
            call = f"dgx_ui_tcl_program({words_of[0]}{f' LOOK {look}' if look else ''} PAGE {' '.join([*tcl_pages(words_of), f'{name}.json'])})"
        else:
            call = f"{listed[start:end - 1].rstrip()}{'' if 'PAGE' in words_of else ' PAGE'} {name}.json)"
        after = listed[:start] + call + listed[end:]
    write_file(root, rel, text.encode())
    try:
        write_file(root, lists, after.encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    return {"path": rel, "from": f"{lists}:{after.count(chr(10))}", "call": call}, None


# a font: its need's name, the face by its PostScript name, the letters a CMakeLists' quoted word carries as written
FONT_NAME = re.compile(r"[A-Za-z_][A-Za-z0-9_]{0,39}")
POSTSCRIPT_NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9_.+-]{0,62}")
LETTERS_OUT = re.compile(r'["\\$;\x00-\x1f\x7f]')
FONT_BITS = (1, 2, 4)
FONT_PX = (4, 1000)
FONT_PT = (1, 1000)  # a size in points of the frame of dgx_fonts_scale(), which DGX counts in pixels at the build
MOST_FACES = 5000
FONTS_S = 90  # font2c built and run: some seconds; the first time the faces are found, more
NEED_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_font_need[ \t]*\(", re.IGNORECASE)
FILES_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_fonts_files[ \t]*\(", re.IGNORECASE)
TREE_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_ui_tree[ \t]*\(", re.IGNORECASE)


def project_lists(root):
    """The texts of the project's CMakeLists the builder reads, their comments made spaces: {path: text}."""
    lists = list(CALL_LISTS)
    try:
        lists += [f"components/{name}/CMakeLists.txt" for name in sorted(os.listdir(os.path.join(root, "components")))]
    except OSError:
        pass
    texts = {}
    for rel in lists:
        try:
            with open(os.path.join(root, rel), encoding="utf-8", errors="replace") as source:
                texts[rel] = without_comments(source.read(LONGEST_BODY))
        except OSError:
            continue
    return texts


def call_end(text, start):
    """The index of the ")" that closes a call whose arguments begin at start, or -1."""
    depth, quoted, k = 1, False, start
    while k < len(text):
        c = text[k]
        if quoted:
            if c == "\\":
                k += 1
            elif c == '"':
                quoted = False
        elif c == '"':
            quoted = True
        elif c == "(":
            depth += 1
        elif c == ")":
            depth -= 1
            if not depth:
                return k
        k += 1
    return -1


def machine_faces():
    """The faces of outlines this computer has, by fontconfig's fc-list: [{"postscript", "family", "style"}], one a name,
    by family; or (None, what is wrong)."""
    env = {"PATH": os.environ.get("PATH", "")}
    try:
        run = subprocess.run(["fc-list", "--format", "%{postscriptname}\t%{family[0]}\t%{style[0]}\n", ":outline=True"],
                             stdin=subprocess.DEVNULL, capture_output=True, timeout=30, env=env)
    except (OSError, subprocess.TimeoutExpired):
        return None, "fontconfig's fc-list did not answer: the faces of this computer are not known"
    faces = {}
    for line in run.stdout.decode("utf-8", errors="replace").splitlines():
        name, _, rest = line.partition("\t")
        family, _, style = rest.partition("\t")
        if POSTSCRIPT_NAME.fullmatch(name) and family and name not in faces:
            faces[name] = {"postscript": name, "family": family, "style": style}
    listed = sorted(faces.values(), key=lambda one: (one["family"].casefold(), one["style"].casefold(), one["postscript"]))[:MOST_FACES]
    if ICONS_FONT.is_file():
        listed.append({"postscript": ICONS_FACE, "family": "Material Symbols Rounded", "style": "Fill", "icons": True})
    return listed, None


def icons_named():
    """The icons of the font dgx-ui brings, by their names: [[name, code]], in the order of its codepoints; [] for none."""
    try:
        lines = ICONS_NAMES.read_text(encoding="utf-8").splitlines()
    except OSError:
        return []
    found = []
    for line in lines:
        words = line.split()
        if len(words) == 2 and re.fullmatch(r"[a-z0-9_]+", words[0]) and re.fullmatch(r"[0-9a-f]{4,5}", words[1]):
            found.append([words[0], int(words[1], 16)])
    return found


def dgx_fonts_tool(root):
    """The maker of fonts of the project's own copy of DGX, font2c/dgx_fonts.py, the registry's in managed_components,
    every file of the copy as its CHECKSUMS.json says, for the tool builds font2c of the copy's C: (the tool, the stamp of
    its files), else (None, what to say)."""
    copy = os.path.realpath(os.path.join(root, *DGX_COPY.split("/")))
    if not os.path.isdir(copy) or not inside(os.path.realpath(os.path.join(root, "managed_components")), copy):
        return None, f"the project has no copy of DGX of the registry in {DGX_COPY}: the font is made at the build"
    tool = os.path.join(copy, "font2c", "dgx_fonts.py")
    if not os.path.isfile(tool):
        return None, "the project's DGX makes no fonts as files: the font is made at the build; DGX 0.12.1 or a later one"
    sums = os.path.join(copy, "CHECKSUMS.json")
    try:
        with open(sums, encoding="utf-8") as listed:
            files = {one["path"]: one["hash"] for one in json.load(listed)["files"]}
        held = "font2c/dgx_fonts.py" in files
        for rel, hashed in files.items():
            real = os.path.realpath(os.path.join(copy, *rel.split("/")))
            if not inside(copy, real) or not os.path.isfile(real):
                held = False
                break
            with open(real, "rb") as data:
                if hashlib.sha256(data.read()).hexdigest() != hashed:
                    held = False
                    break
    except (OSError, ValueError, KeyError, TypeError):
        held = False
    if not held:
        return None, f"{DGX_COPY} is not as its CHECKSUMS.json says, or has none: the font is made at the build"
    # the stamp of the maker: the checksums of its files, so that a font of the pool is of the maker that would make it now
    stamp = hashlib.sha256("".join(f"{rel}={hashed};" for rel, hashed in sorted(files.items()) if rel.startswith("font2c/")).encode())
    return tool, stamp.hexdigest()


def font_problem(one):
    """What is wrong with a font asked of the builder, or None: {"name", "size", "unit", "bits", "postscript", "letters"},
    unit "px", the default, or "pt"."""
    if not isinstance(one, dict):
        return "a font is an object"
    if not isinstance(one.get("name"), str) or not FONT_NAME.fullmatch(one["name"]):
        return "a font's name is a name of C of at most 40 characters"
    size, bits, unit = one.get("size"), one.get("bits", 1), one.get("unit", "px")
    if unit not in ("px", "pt"):
        return "a font's size in px, pixels, or in pt, points of the frame"
    least, most = FONT_PX if unit == "px" else FONT_PT
    if not isinstance(size, int) or isinstance(size, bool) or not least <= size <= most:
        return f"a font's size is {least} to {most} pixels" if unit == "px" else f"a font's size is {least} to {most} points"
    if bits not in FONT_BITS:
        return "a font of 1, 2 or 4 bits a pixel"
    if not isinstance(one.get("postscript"), str) or not POSTSCRIPT_NAME.fullmatch(one["postscript"]):
        return "a face by its PostScript name"
    letters = one.get("letters", "")
    if not isinstance(letters, str) or len(letters) > 4096 or re.search(r"[\x00-\x1f\x7f]", letters):
        return "a font's letters: at most 4096, no control character"
    return None


# the pool of fonts made, on this computer, for every project: a file a face, size and depth of the maker of one DGX,
# with the letters it was made of; a font asked of letters the file has is given from it, the maker not run; one of
# letters more is made of both, once. The oldest are let go past the count or the bytes
FONTS_POOL_KEPT, FONTS_POOL_BYTES = 256, 64 * 1024 * 1024
fonts_lock = threading.Lock()


def fonts_pool():
    """The folder of the pool: $XDG_CACHE_HOME/dgx-ui/fonts, else ~/.cache/dgx-ui/fonts."""
    base = os.environ.get("XDG_CACHE_HOME") or os.path.join(os.path.expanduser("~"), ".cache")
    return os.path.join(base, "dgx-ui", "fonts")


def pool_file(stamp, one):
    """The file of the pool of a face, size and depth made by a maker of DGX, by its stamp."""
    key = "\0".join([stamp, str(one["size"]), str(one.get("bits", 1)), one["postscript"]])
    return os.path.join(fonts_pool(), hashlib.sha256(key.encode()).hexdigest()[:40] + ".pool")


def pool_read(path):
    """A file of the pool: (the letters it was made of, the bytes of the font), or (None, None)."""
    try:
        with open(path, "rb") as data:
            head, _, font = data.read(LONGEST_PICTURE).partition(b"\n")
        return set(json.loads(head)), font
    except (OSError, ValueError, TypeError):
        return None, None


def pool_write(path, letters, font):
    """A file of the pool written whole or not at all, then the oldest let go."""
    folder = os.path.dirname(path)
    os.makedirs(folder, exist_ok=True)
    handle, temporary = tempfile.mkstemp(dir=folder, prefix=".pool.")
    with os.fdopen(handle, "wb") as out:
        out.write(json.dumps("".join(sorted(letters))).encode() + b"\n" + font)
    os.replace(temporary, path)
    held = sorted((entry for entry in os.scandir(folder) if entry.name.endswith(".pool")), key=lambda entry: entry.stat().st_mtime)
    while held and (len(held) > FONTS_POOL_KEPT or sum(entry.stat().st_size for entry in held) > FONTS_POOL_BYTES):
        os.remove(held.pop(0).path)


# the letters a font for the panel is made with besides those asked, so that the letters typed while the pages are made
# seldom make it again: ASCII and the common marks always, and the alphabet of a script the letters asked are of; only
# those the face has. The build makes the font of the letters asked alone
STOCK = set(range(0x20, 0x7F)) | {0xAB, 0xBB, 0xB0, 0xB1, 0xD7, 0xF7, 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x201E, 0x2026,
                                  0x20AC, 0x2116}
STOCK_PX = 128  # a larger font is made of its own letters alone: a letter of it weighs kilobytes
STOCK_SCRIPTS = (((0x400, 0x4FF), set(range(0x410, 0x450)) | {0x401, 0x451}),  # Cyrillic: the Russian alphabet
                 ((0xC0, 0x24F), set(range(0xC0, 0x180))),  # Latin with marks: Latin-1 and Extended-A
                 ((0x370, 0x3FF), set(range(0x391, 0x3AA)) | set(range(0x3B1, 0x3CA))))  # Greek


def face_charset(postscript):
    """The code points a face has, by fontconfig, or None when it does not say."""
    try:
        run = subprocess.run(["fc-list", "--format", "%{charset}\n", f":postscriptname={postscript}"], stdin=subprocess.DEVNULL,
                             capture_output=True, timeout=30, env={"PATH": os.environ.get("PATH", "")})
    except (OSError, subprocess.TimeoutExpired):
        return None
    line = run.stdout.decode("ascii", errors="replace").partition("\n")[0].split()
    points = set()
    try:
        for part in line:
            first, _, last = part.partition("-")
            points.update(range(int(first, 16), int(last or first, 16) + 1))
    except ValueError:
        return None
    return points or None


def stock_of(letters, postscript):
    """The letters a font for the panel is made with besides those asked: STOCK and the alphabets of their scripts, of
    those the face has."""
    if postscript == ICONS_FACE:
        return set()  # the icons have no letters of a script
    points = set(STOCK)
    for (low, high), alphabet in STOCK_SCRIPTS:
        if any(low <= ord(c) <= high for c in letters):
            points |= alphabet
    has = face_charset(postscript)
    return {chr(point) for point in points & has} if has else set()


def font_of_letters(font, letters):
    """A font file of DGX of the letters given alone, cut out of one made of more by the same maker: its ranges and its
    glyphs those of the letters, its data kept, and the measures of its header, the lowest top, the widest, the average
    width, the lowest bottom, the leftmost and the rightmost, taken over those glyphs as font2c takes them over a font
    made of those letters; so it lays a text out, and DGX's loader holds every glyph within its box, as the font the build
    makes of them. The bytes as they are when the file is not of that form, is handwritten, or has none of the letters."""
    if len(font) < 64 or font[:4] != b"DGXF" or int.from_bytes(font[48:52], "little"):
        return font
    word = lambda at, size, signed=False: int.from_bytes(font[at:at + size], "little", signed=signed)
    ranges_at, glyphs_at, data_at, data_length = word(32, 4), word(36, 4), word(40, 4), word(44, 4)
    about_at, about_length = word(52, 4), word(56, 4)
    numbers = {}
    for k in range(word(22, 2)):
        first, many, glyph = (word(ranges_at + 12 * k + 4 * n, 4) for n in range(3))
        for n in range(many):
            numbers[first + n] = glyph + n
    points = sorted(point for point in {ord(c) for c in letters} if point in numbers and glyphs_at + 16 * numbers[point] + 16 <= len(font))
    if not points or data_at + data_length > len(font) or about_at + about_length > len(font):
        return font
    ranges = []
    for point in points:
        if ranges and ranges[-1][0] + ranges[-1][1] == point:
            ranges[-1][1] += 1
        else:
            ranges.append([point, 1])
    table, glyph = bytearray(), 0
    for first, many in ranges + [[0, 0]]:
        table += first.to_bytes(4, "little") + many.to_bytes(4, "little") + (glyph if many else 0).to_bytes(4, "little")
        glyph += many
    glyphs = b"".join(font[glyphs_at + 16 * numbers[point]:glyphs_at + 16 * numbers[point] + 16] for point in points)
    align = lambda size: (size + 3) & ~3
    new_ranges = 64
    new_glyphs = align(new_ranges + len(table))
    new_data = align(new_glyphs + len(glyphs))
    new_about = align(new_data + data_length) if about_at else 0
    length = (new_about + about_length) if about_at else new_data + data_length
    out = bytearray(length)
    out[:64] = font[:64]
    out[new_ranges:new_ranges + len(table)] = table
    out[new_glyphs:new_glyphs + len(glyphs)] = glyphs
    out[new_data:new_data + data_length] = font[data_at:data_at + data_length]
    if about_at:
        out[new_about:new_about + about_length] = font[about_at:about_at + about_length]
    measures = [[int.from_bytes(glyphs[16 * n + 4 + 2 * m:16 * n + 6 + 2 * m], "little", signed=True) for m in range(5)] for n in range(len(points))]
    widths = [one[0] for one in measures]
    values = (min(one[4] for one in measures), max(widths), int(sum(widths) / len(measures)), max(one[4] + one[1] for one in measures),
              min(one[3] for one in measures), max(one[3] + one[0] for one in measures))
    for n, value in enumerate(values):
        out[10 + 2 * n:12 + 2 * n] = int(value).to_bytes(2, "little", signed=True)
    out[22:24] = len(ranges).to_bytes(2, "little")
    for at, value in ((24, len(points)), (28, length), (32, new_ranges), (36, new_glyphs), (40, new_data), (52, new_about)):
        out[at:at + 4] = value.to_bytes(4, "little")
    return bytes(out)


def write_needs(folder, wanted):
    """DGX's file of needs of the fonts wanted, [(the font, _, its letters)], needs.txt in the folder."""
    lines = []
    for k, (one, _, letters) in enumerate(wanted):
        face = f"source {ICONS_FONT}" if one["postscript"] == ICONS_FACE else f"postscript {one['postscript']}"
        lines += [f"need pool{k}", f"size {one['size']}px", face]
        lines += [f"bits {one['bits']}"] if one.get("bits", 1) != 1 else []
        # the letters as one line, a space never last, where a reading might drop it
        line = "".join(sorted(letters - {" "})) + (" x" if " " in letters else "")
        lines += [f"letters {line}"] if line else []
    with open(os.path.join(folder, "needs.txt"), "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")


def make_fonts(root, asked):
    """Fonts as files of DGX, for the panel, by the maker of the project's DGX, run apart as the writer of pictures is:
    {"fonts": [{"name", "size", "bits", "postscript", "letters"}]}. A font whose face, size and depth the pool has with
    every letter asked is given from the pool; the others are made, of their letters, the pool's and those of STOCK, and
    kept there. Each given of its letters asked alone, cut out of the pool's (font_of_letters()).
    ({"files": {"dgx_font_<name>": base64}, "said", "made": [the names made now]}, None), or (None, what is wrong)."""
    fonts = asked.get("fonts") if isinstance(asked, dict) else None
    if not isinstance(fonts, list) or not 1 <= len(fonts) <= 32:
        return None, "the fonts, 1 to 32"
    for one in fonts:
        problem = font_problem(one)
        if problem:
            return None, problem
    if len({one["name"].casefold() for one in fonts}) < len(fonts):
        return None, "a font's name twice"
    tool, stamp = dgx_fonts_tool(root)
    if not tool:
        return None, stamp
    files, wanted = {}, []
    with fonts_lock:
        for one in fonts:
            path = pool_file(stamp, one)
            pooled, font = pool_read(path)
            asked_letters = set(one.get("letters", ""))
            if pooled is not None and asked_letters <= pooled:
                files[f"dgx_font_{one['name']}"] = base64.b64encode(font_of_letters(font, asked_letters)).decode()
                os.utime(path)  # the last used, kept the longest
            else:
                stock = stock_of(asked_letters, one["postscript"]) if one["size"] <= STOCK_PX else set()
                wanted.append((one, path, asked_letters | (pooled or set()) | stock))
        if not wanted:
            return {"files": files, "said": "", "made": []}, None
        with tempfile.TemporaryDirectory(prefix="dgx-ui-fonts-") as folder:
            write_needs(folder, wanted)
            env = {"PATH": os.environ.get("PATH", "")}
            if os.name == "nt" and "SYSTEMROOT" in os.environ:
                env["SYSTEMROOT"] = os.environ["SYSTEMROOT"]
            command = [sys.executable, "-I", tool, "build", "needs.txt", "out", "--files"]
            code, printed = run_apart(command, folder, env, FONTS_S)
            if code not in (0, None):  # a letter of the stock the maker does not take is no reason to refuse those asked
                wanted = [(one, path, set(one.get("letters", "")) | (pool_read(path)[0] or set())) for one, path, _ in wanted]
                write_needs(folder, wanted)
                code, printed = run_apart(command, folder, env, FONTS_S)
            if code is None:
                return None, f"DGX's maker of fonts did not finish in {FONTS_S} s: the fonts are made at the build"
            if code != 0:
                return None, printed or "DGX's maker of fonts refused the fonts"
            for k, (one, path, letters) in enumerate(wanted):
                made = os.path.join(folder, "out", f"dgx_font_pool{k}.dgxf")
                if not os.path.isfile(made) or os.path.getsize(made) > LONGEST_PICTURE:
                    return None, f"DGX's maker of fonts made no file of {one['name']}"
                with open(made, "rb") as data:
                    font = data.read()
                files[f"dgx_font_{one['name']}"] = base64.b64encode(font_of_letters(font, set(one.get("letters", "")))).decode()
                try:
                    pool_write(path, letters, font)
                except OSError:
                    pass  # a pool that cannot be written: the font is given all the same, made again next time
    return {"files": files, "said": printed, "made": [one["name"] for one, _, _ in wanted]}, None


# the percent of the screen a size in pixels was counted of, said in a comment at the end of the need's line
SIZE_NOTE = re.compile(r"size: ([0-9]+(?:\.[0-9]+)?)% of the (width|height)\b")
NEED_WORD = re.compile(r'\s+|"(?:[^"\\]|\\.)*"|[^\s"()]+|(.)', re.DOTALL)
ONE_VALUE = ("LETTERS", "EXCEPT", "BITS", "FAMILY", "POSTSCRIPT", "SOURCE", "DGX", "FILE", "PATCH")  # the next word its value


def percent_problem(percent):
    """What is wrong with a percent a size is counted of, or None: None, or {"of": "width" or "height", "value"}."""
    if percent is None:
        return None
    value = percent.get("value") if isinstance(percent, dict) else None
    if not isinstance(percent, dict) or percent.get("of") not in ("width", "height"):
        return "a percent of the width or of the height"
    if not isinstance(value, (int, float)) or isinstance(value, bool) or not 0.01 <= value <= 100:
        return "a size of the screen is 0.01 to 100 percent"
    return None


def size_note(percent):
    """The comment's words of a percent, of two decimals at most."""
    value = f"{percent['value']:.2f}".rstrip("0").rstrip(".")
    return f"size: {value}% of the {percent['of']}"


def sized_need(listed, name, size, percent, unit="px"):
    """A CMakeLists' text, the size of a font's need in it changed, in px or in pt: (the text, None), or (None, what is
    wrong). Every other character kept, the comment at the end of the need's line but for what it says of the size."""
    clean, found = without_comments(listed), []
    for call in NEED_CALL.finditer(clean):
        words, close, at = [], None, call.end()
        while at < len(clean):
            word = NEED_WORD.match(clean, at)
            if word.group(1) is not None:
                close = at if word.group(1) == ")" else None
                break
            if word.group().strip():
                words.append((word.group(), at))
            at = word.end()
        if close is not None and words and words[0][0] == name:
            found.append((words, close))
    if len(found) != 1:
        return None, f"{len(found)} needs of the font {name}: its size is changed by hand"
    words, close = found[0]
    sized, k = None, 1
    while k + 1 < len(words):
        if words[k][0] == "SIZE":
            sized = words[k + 1]
        k += 2 if words[k][0] == "SIZE" or words[k][0] in ONE_VALUE else 1
    if sized is None or not re.fullmatch(r"[0-9]+(\.[0-9]+)?(px|pt)", sized[0]):
        return None, f"the need of the font {name} has no SIZE in pixels nor in points: its size is changed by hand"
    end = close + 1 + len(re.match(r"[^\r\n]*", listed[close + 1:]).group())
    rest = listed[close + 1:end]
    if clean[close + 1:end].strip():
        if percent:
            return None, f"after the need of the font {name} its line goes on: the size is changed by hand"
    elif SIZE_NOTE.search(rest):
        rest = (SIZE_NOTE.sub(lambda _: size_note(percent), rest, count=1) if percent
                else re.sub(r"[ \t]*#[ \t]*$", "", re.sub("(; ?)?" + SIZE_NOTE.pattern, "", rest, count=1)))
    elif percent:
        rest = f"{rest.rstrip()}; {size_note(percent)}" if rest.strip() else f"  # {size_note(percent)}"
    return listed[:sized[1]] + f"{size}{unit}" + listed[sized[1] + len(sized[0]):close + 1] + rest + listed[end:], None


def set_font_size(root, asked):
    """The size of a font's need, as the builder asks it: {"lists", "name", "size", "percent", "unit"}, lists the CMakeLists
    of a component, the percent of the screen's side the pixels were counted of, or null; unit "px", or "pt", points of
    the frame of dgx_fonts_scale(), of no percent. ({"size"}, None), or (None, what is wrong)."""
    lists = asked.get("lists") if isinstance(asked, dict) else None
    if not isinstance(lists, str) or not lists.endswith("/CMakeLists.txt"):
        return None, "the CMakeLists of a component"
    name, size, percent, unit = asked.get("name"), asked.get("size"), asked.get("percent"), asked.get("unit", "px")
    if not isinstance(name, str) or not FONT_NAME.fullmatch(name):
        return None, "a font's name is a name of C of at most 40 characters"
    if unit not in ("px", "pt") or (unit == "pt" and percent is not None):
        return None, "a font's size in px, pixels, maybe counted of a percent, or in pt, points of the frame"
    least, most = FONT_PX if unit == "px" else FONT_PT
    if not isinstance(size, int) or isinstance(size, bool) or not least <= size <= most:
        return None, f"a font's size is {least} to {most} pixels" if unit == "px" else f"a font's size is {least} to {most} points"
    problem = percent_problem(percent)
    if problem:
        return None, problem
    lists, listed, problem = component_lists(root, lists[:-len("/CMakeLists.txt")])
    if problem:
        return None, problem
    after, problem = sized_need(listed, name, size, percent, unit)
    if problem:
        return None, f"{lists}: {problem}"
    write_file(root, lists, after.encode())
    return {"size": size}, None


def without_need(listed, name):
    """A CMakeLists' text, a font's need taken out: its line, a line of the call alone and its comment, and the line
    dgx_ui_texts(<name>_texts <name>) and dgx_ui_icons(<name>_more ...) where they are. dgx_fonts_files() is kept. (the text, the line of the need), or
    (None, what is wrong)."""
    clean, found = without_comments(listed), []
    for call in NEED_CALL.finditer(clean):
        words = call_words(clean, call.end())
        if words and words[0] == name:
            found.append((call, call_end(clean, call.end())))
    if len(found) != 1:
        return None, f"{len(found)} needs of the font {name}: taken out by hand"
    call, close = found[0]
    start = clean.rfind("\n", 0, call.start()) + 1
    end = clean.find("\n", close)
    end = len(clean) if end < 0 else end + 1
    if close < 0 or clean[start:call.start()].strip() or "\n" in clean[call.start():close] or clean[close + 1:end].strip():
        return None, f"the need of the font {name} is not a line of its own: taken out by hand"
    line = clean.count("\n", 0, start) + 1
    after, kept = listed[:start] + listed[end:], clean[:start] + clean[end:]
    texts = list(re.finditer(rf"^[ \t]*dgx_ui_texts[ \t]*\([ \t]*{re.escape(name)}_texts[ \t]+{re.escape(name)}(?:[ \t]+ICONS)?[ \t]*\)[ \t]*\r?(?:\n|$)",
                             kept, re.MULTILINE | re.IGNORECASE))
    if len(texts) == 1:
        after = after[:texts[0].start()] + after[texts[0].end():]
        line -= texts[0].start() < start
        kept = kept[:texts[0].start()] + kept[texts[0].end():]
    # and the line of the icons the program writes, dgx_ui_icons(<name>_more ...), of a font of the icons
    icons = list(re.finditer(rf"^[ \t]*dgx_ui_icons[ \t]*\([ \t]*{re.escape(name)}_more[ \t][^)\n]*\)[ \t]*\r?(?:\n|$)", kept, re.MULTILINE | re.IGNORECASE))
    if len(icons) == 1:
        after = after[:icons[0].start()] + after[icons[0].end():]
        line -= icons[0].start() < start
    return (after, line), None


def remove_font(root, asked):
    """A font taken out of the project, as the builder's Remove of a font asks it: {"lists", "name"}, lists the CMakeLists
    of a component. ({"from"}, None), or (None, what is wrong)."""
    lists = asked.get("lists") if isinstance(asked, dict) else None
    if not isinstance(lists, str) or not lists.endswith("/CMakeLists.txt"):
        return None, "the CMakeLists of a component"
    name = asked.get("name")
    if not isinstance(name, str) or not FONT_NAME.fullmatch(name):
        return None, "a font's name is a name of C of at most 40 characters"
    lists, listed, problem = component_lists(root, lists[:-len("/CMakeLists.txt")])
    if problem:
        return None, problem
    done, problem = without_need(listed, name)
    if problem:
        return None, f"{lists}: {problem}"
    after, line = done
    write_file(root, lists, after.encode())
    return {"from": f"{lists}:{line}"}, None


def font_call(one, texts=()):
    """The need of a font in a CMakeLists: dgx_font_need() of its size in pixels, its face by its PostScript name, the
    texts it carries, files of the component or the variable of a dgx_ui_texts(), and its letters."""
    call = f"dgx_font_need({one['name']} SIZE {one['size']}{one.get('unit', 'px')}" + (f" BITS {one['bits']}" if one.get("bits", 1) != 1 else "")
    face = f" SOURCE {ICONS_SOURCE}" if one["postscript"] == ICONS_FACE else f" POSTSCRIPT {one['postscript']}"
    call += face + ("".join(f" {word}" for word in ["TEXTS", *texts]) if texts else "")
    return call + (f' LETTERS "{one["letters"]}"' if one.get("letters") else "") + ")"


def new_font(root, asked):
    """A font for the project, as the builder's Add a font asks it: {"folder", "name", "size", "unit", "bits", "postscript",
    "pages", "texts", "letters"}, unit "px" or "pt". Its dgx_font_need() put at the end of the component's CMakeLists, and dgx_fonts_files()
    after it where no CMakeLists of the project calls it; with "pages" a dgx_ui_texts() before it, whose texts of the pages
    it takes. ({"from", "call", "files"}, None), or (None, what is wrong)."""
    problem = font_problem(asked)
    if problem:
        return None, problem
    folder = asked.get("folder")
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    letters = asked.get("letters", "")
    if LETTERS_OUT.search(letters):
        return None, 'a font\'s letters carry no ", \\, $ nor ;: put such a character into a file of TEXTS'
    texts, pages, icons = asked.get("texts", []), asked.get("pages", False), asked.get("icons", [])
    if not isinstance(pages, bool):
        return None, "pages: true or false"
    if not isinstance(icons, list) or len(icons) > 256 or not all(isinstance(one, str) for one in icons):
        return None, "the icons of a font: at most 256 names"
    if icons:
        known = {one for one, _ in icons_named()}
        unknown = [one for one in icons if one not in known]
        if asked["postscript"] != ICONS_FACE or unknown:
            return None, f"icons of the font of the icons dgx-ui brings, by their names: {', '.join(unknown) or asked['postscript']}"
    if not isinstance(texts, list) or len(texts) > 64:
        return None, "the texts of a font: at most 64 files"
    for word in texts:
        rel = posixpath.normpath(posixpath.join(folder, word)) if isinstance(word, str) and CALL_WORD.fullmatch(word) else None
        if not rel or rel.startswith("../") or problem_of(root, rel) or not os.path.isfile(os.path.join(root, rel)):
            return None, f"a text of a font is a file of the project the builder reads: {word}"
    if asked.get("unit", "px") == "pt" and asked.get("percent") is not None:
        return None, "a size in points of the frame is counted of no percent"
    problem = percent_problem(asked.get("percent"))
    if problem:
        return None, problem
    if not letters and not texts and not pages and not icons:
        return None, "a font of no letters: name its texts or its letters"
    every = project_lists(root)
    named = {match.group(1).casefold() for text in every.values()
             for match in re.finditer(NEED_CALL.pattern + r'[\s"]*([A-Za-z_][A-Za-z0-9_]*)', text, re.IGNORECASE)}
    if asked["name"].casefold() in named:
        return None, f"a font {asked['name']} is needed already"
    variable = f"{asked['name']}_texts"
    more = f"{asked['name']}_more"
    call = font_call(asked, [*(["${" + variable + "}"] if pages else []), *(["${" + more + "}"] if icons else []), *texts])
    only = " ICONS" if asked["postscript"] == ICONS_FACE else ""
    needed = [f"dgx_ui_texts({variable} {asked['name']}{only})"] * pages + ([f"dgx_ui_icons({more} {' '.join(icons)})"] if icons else []) + [call + (f"  # {size_note(asked['percent'])}" if asked.get("percent") else "")]
    files = not any(FILES_CALL.search(text) for text in every.values())
    after = with_lines(listed, needed + (["dgx_fonts_files()"] if files else []))
    write_file(root, lists, after.encode())
    line = after.count("\n") - (1 if files else 0)
    return {"from": f"{lists}:{line}", "call": call, "files": files}, None


BLOCK_OPEN = re.compile(r"(?<![A-Za-z0-9_])(if|foreach|while|function|macro|block)[ \t]*\(", re.IGNORECASE)
BLOCK_CLOSE = re.compile(r"(?<![A-Za-z0-9_])(endif|endforeach|endwhile|endfunction|endmacro|endblock)[ \t]*\(", re.IGNORECASE)


def page_call_of(lists, listed, page):
    """The one call dgx_ui_tree() of a page, by the word of its call, that the builder may add a word to: of one line of
    words, outside every if(), foreach() and the like. ((clean text, its match, the index of its ")", its words), None), or
    (None, what is wrong)."""
    clean = without_comments(listed)
    calls = []
    for match in TREE_CALL.finditer(clean):
        words = call_words(clean, match.end())
        if words and words[0] == page:
            calls.append((match, call_end(clean, match.end()), words))
    if len(calls) != 1:
        return None, f"{lists}: {len(calls)} calls dgx_ui_tree({page} ...): the page's line is changed by hand"
    match, end, words = calls[0]
    if end < 0 or "\n" in clean[match.start():end] or "$" in clean[match.start():end]:
        return None, f"{lists}: the call dgx_ui_tree({page} ...) is not of one line of words: changed by hand"
    before = clean[:match.start()]
    if len(BLOCK_OPEN.findall(before)) != len(BLOCK_CLOSE.findall(before)):
        return None, f"{lists}: the call dgx_ui_tree({page} ...) stands inside if(), foreach() or the like: changed by hand"
    return (clean, match, end, words), None


def new_appearance(root, asked):
    """An appearance for a page made by its call, as the builder's Make an appearance asks it: {"folder", "page", "name",
    "text"}, the page by the word of its call. <folder>/<name>.json written; dgx_ui_appearance(<name>.json) put before the
    line of the page's call, and APPEARANCE <name>.json at the end of the call, one call of that page, on one line,
    naming no appearance. ({"path", "from", "page_from", "call"}, None), or (None, what is wrong)."""
    if not isinstance(asked, dict):
        return None, "not an object"
    folder, page, name, text = asked.get("folder"), asked.get("page"), asked.get("name"), asked.get("text")
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    if not isinstance(name, str) or not PAGE_NAME.fullmatch(name) or name.lower().startswith("dgx_"):
        return None, "an appearance's name is a name of C of at most 23 characters, not of dgx_"
    if not isinstance(page, str) or not CALL_WORD.fullmatch(page):
        return None, "the page by the word of its call"
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY:
        return None, "an appearance's text"
    try:
        doc = json.loads(text)
    except ValueError:
        return None, "an appearance's text is JSON"
    if not isinstance(doc, dict) or "dgx-ui" not in doc or not isinstance(doc.get("colors"), dict) or "tree" in doc:
        return None, 'an appearance holds "dgx-ui" and "colors"'
    found, problem = page_call_of(lists, listed, page)
    if problem:
        return None, problem
    clean, match, end, words = found
    if "APPEARANCE" in words:
        return None, f"{lists}: the page has an appearance already"
    rel = f"{folder}/{name}.json"
    problem = problem_of(root, rel, writing=True, adding=True)
    if problem:
        return None, problem
    line = clean.count("\n", 0, match.start()) + 1
    word = f"{name}.json"
    changed = listed[:end] + f" APPEARANCE {word}" + listed[end:]
    after = with_lines(changed, [f"dgx_ui_appearance({word})"], before=line)
    write_file(root, rel, text.encode())
    try:
        write_file(root, lists, after.encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    call = after.splitlines()[line].strip()
    return {"path": rel, "from": f"{lists}:{line}", "page_from": f"{lists}:{line + 1}", "call": call}, None


def new_names(root, asked):
    """A names file for a page made by its call, as the builder's Names tab asks it: {"folder", "page", "name", "text"}, the
    page by the word of its call. <folder>/<name>.txt written, and NAMES <name>.txt put into the page's call, before its
    APPEARANCE where it has one: one call of that page, on one line, naming no names file. ({"path", "from", "call"}, None),
    or (None, what is wrong)."""
    if not isinstance(asked, dict):
        return None, "not an object"
    folder, page, name, text = asked.get("folder"), asked.get("page"), asked.get("name"), asked.get("text")
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    if not isinstance(name, str) or not PAGE_NAME.fullmatch(name) or name.lower().startswith("dgx_"):
        return None, "a names file's name is a name of C of at most 23 characters, not of dgx_"
    if not isinstance(page, str) or not CALL_WORD.fullmatch(page):
        return None, "the page by the word of its call"
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY:
        return None, "a names file's text"
    found, problem = page_call_of(lists, listed, page)
    if problem:
        return None, problem
    clean, match, end, words = found
    if "NAMES" in words:
        return None, f"{lists}: the page has a names file already"
    rel = f"{folder}/{name}.txt"
    problem = problem_of(root, rel, writing=True, adding=True)
    if problem:
        return None, problem
    word = f"{name}.txt"
    keyword = re.compile(r"(?<=\s)APPEARANCE(?=\s)").search(clean, match.end(), end)
    at = keyword.start() if keyword else end
    after = listed[:at] + (f"NAMES {word} " if keyword else f" NAMES {word}") + listed[at:]
    write_file(root, rel, text.encode())
    try:
        write_file(root, lists, after.encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    line = clean.count("\n", 0, match.start()) + 1
    return {"path": rel, "from": f"{lists}:{line}", "call": after.splitlines()[line - 1].strip()}, None


def new_images(root, asked):
    """A file of pictures' needs begun, as the builder asks it where a PNG is imported into a project of none: {"folder"}.
    <folder>/images.txt written empty, and dgx_image_needs_file(images.txt) put at the end of the component's CMakeLists.
    ({"path", "from", "call"}, None), or (None, what is wrong): a project that has a file of needs already."""
    if not isinstance(asked, dict):
        return None, "not an object"
    folder = asked.get("folder")
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    if needs_files(root):
        return None, f"the project has a file of pictures' needs already: {', '.join(sorted(needs_files(root)))}"
    rel = f"{folder}/images.txt"
    problem = problem_of(root, rel, writing=True, adding=True)
    if problem:
        return None, problem
    call = "dgx_image_needs_file(images.txt)"
    after = with_lines(listed, [call])
    write_file(root, rel, b"")
    try:
        write_file(root, lists, after.encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    return {"path": rel, "from": f"{lists}:{after.count(chr(10))}", "call": call}, None


# the pool of examples: each a whole project in a folder of its key, described by its example.json
EXAMPLE_KEY = re.compile(r"[A-Za-z0-9_]{1,40}")
EXAMPLE_KEPT_OUT = ("CMakeLists.txt", "idf_component.yml", "main.c")  # of main/: what the builder does not copy as a file
MOST_EXAMPLE_FILES = 64


def example_folder(pool, key):
    """The folder of an example of the pool, its links followed and still inside it; None for a key not of the form or
    no such folder."""
    if not isinstance(key, str) or not EXAMPLE_KEY.fullmatch(key) or not pool:
        return None
    pool = os.path.realpath(pool)
    folder = os.path.realpath(os.path.join(pool, key))
    return folder if inside(pool, folder) and folder != pool and os.path.isfile(os.path.join(folder, "example.json")) else None


def examples_of(pool):
    """The examples of a pool by their order: each example.json of a folder, of "dgx-ui-example": 1, with its key, the
    folder's name, and its pages, the files its main/CMakeLists.txt makes trees of."""
    found = []
    try:
        names = sorted(os.listdir(pool)) if pool else []
    except OSError:
        return []
    for key in names:
        folder = example_folder(pool, key)
        if not folder:
            continue
        try:
            with open(os.path.join(folder, "example.json"), encoding="utf-8") as source:
                said = json.loads(source.read(LONGEST_BODY))
            with open(os.path.join(folder, "main", "CMakeLists.txt"), encoding="utf-8") as source:
                lists = without_comments(source.read(LONGEST_BODY))
        except (OSError, ValueError):
            continue
        if not isinstance(said, dict) or said.get("dgx-ui-example") != 1:
            continue
        pages = [words[0] for words in (call_words(lists, call.end()) for call in TREE_CALL.finditer(lists)) if words]
        tcl = TCL_CALL.search(lists)
        if tcl:  # a program in Tcl: the pages of its line; one of none has nothing the panel shows, and is no example of the pool
            pages = tcl_pages(call_words(lists, tcl.end()))
            if not pages:
                continue
        found.append({**said, "key": key, "pages": pages})
    return sorted(found, key=lambda one: (one.get("order") if isinstance(one.get("order"), (int, float)) else 1e9, one["key"]))


def example_files(pool, key):
    """What starting from an example writes: {"files": {rel: text}, "binary": {rel: base64}, "lines": [line], "main":
    text}, the files of its main/ but its CMakeLists.txt, idf_component.yml and main.c, by their path from main/; the lines
    of main/CMakeLists.txt after idf_component_register(); the text of main/main.c. None for no such example."""
    folder = example_folder(pool, key)
    if not folder:
        return None
    main = os.path.join(folder, "main")
    files, binary = {}, {}
    for top, dirs, names in os.walk(main):
        dirs[:] = sorted(one for one in dirs if not one.startswith("."))
        for name in sorted(names):
            path = os.path.join(top, name)
            rel = os.path.relpath(path, main).replace(os.sep, "/")
            if name.startswith(".") or rel in EXAMPLE_KEPT_OUT or os.path.islink(path) or not inside(folder, os.path.realpath(path)):
                continue
            if len(files) + len(binary) >= MOST_EXAMPLE_FILES:
                return None
            with open(path, "rb") as source:
                data = source.read(LONGEST_BODY + 1)
            if len(data) > LONGEST_BODY:
                return None
            try:
                files[rel] = data.decode("utf-8")
            except UnicodeDecodeError:
                binary[rel] = base64.b64encode(data).decode()
    try:
        with open(os.path.join(main, "CMakeLists.txt"), encoding="utf-8") as source:
            lists = source.read(LONGEST_BODY)
        with open(os.path.join(main, "main.c"), encoding="utf-8") as source:
            main_text = source.read(LONGEST_BODY)
    except (OSError, UnicodeDecodeError):
        return None
    call = REGISTER.search(without_comments(lists))
    end = call_end(without_comments(lists), call.end()) if call else -1
    if end < 0:
        return None
    lines = [line.rstrip() for line in lists[end + 1:].replace("\r\n", "\n").split("\n")[1:] if line.strip()]
    return {"files": files, "binary": binary, "lines": lines, "main": main_text}


def has_boards(root):
    """Whether the project has boards: its copy of the registry, or one of its own among its components."""
    return any(os.path.isdir(os.path.join(root, *parts)) for parts in (("managed_components", "jef-sure__boards"), ("components", "boards")))


def without_boards(main_text):
    """An example's main source for a project with no boards: the loop of dgx-ui on the screen display.c gives, in place of
    boards' one line."""
    text = main_text.replace('#include "boards_dgx_ui.h"', '#include "dgx_ui_run.h"\n\ndgx_screen_t *display_init(void); /* display.c */', 1)
    return text.replace("board_dgx_ui_run(&(dgx_ui_run_t){", "dgx_ui_run(&(dgx_ui_run_t){.scr = display_init(), ", 1)


SIZED_NEED = re.compile(r"(dgx_font_need\([^)]*?\bSIZE[ \t]+)([0-9]+)px")
# the words of a dgx_fonts_scale() of DGX, a scale of points: FIT 320 240 FRACTION and the like
SCALE_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_fonts_scale[ \t]*\(([^)]*)\)", re.I)


def sized_for(line, screen):
    """A line of an example: a need whose comment says a percent of the screen counted in pixels for this screen."""
    said = SIZE_NOTE.search(line)
    if not said or not SIZED_NEED.search(line):
        return line
    pixels = int(float(said.group(1)) * screen["width" if said.group(2) == "width" else "height"] / 100 + 0.5)
    return SIZED_NEED.sub(lambda match: f"{match.group(1)}{max(FONT_PX[0], min(FONT_PX[1], pixels))}px", line, count=1)


def example_plan(root, pool, asked):
    """What a start from an example writes, nothing written yet: ({"files": {rel: bytes}, "lists", "listed", "after",
    "added", "main": {"path", "state"}, "main_text"}, None), or (None, what is wrong: words, or {"error", "paths"})."""
    if not isinstance(asked, dict):
        return None, "not an object"
    key, folder, screen = asked.get("key"), asked.get("folder"), asked.get("screen")
    if not isinstance(screen, dict) or not all(isinstance(screen.get(side), int) and 1 <= screen.get(side) <= 4096 for side in ("width", "height")):
        return None, "the screen: {width, height} in pixels"
    one = example_files(pool, key)
    if not one:
        return None, f"{key}: no such example"
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    files = {f"{folder}/{rel}": text.encode() for rel, text in one["files"].items()}
    files.update({f"{folder}/{rel}": base64.b64decode(data) for rel, data in one["binary"].items()})
    lines, main_text = [sized_for(line, screen) for line in one["lines"]], one["main"]
    # DGX takes one scale a program: an example's scale of points another the project declares already is refused
    scales = {" ".join(rule.split()) for rule in SCALE_CALL.findall("\n".join(without_comments(line) for line in lines))}
    declared = {" ".join(rule.split()) for text in project_lists(root).values() for rule in SCALE_CALL.findall(text)}
    if scales and declared and scales != declared:
        return None, (f"the project declares dgx_fonts_scale({', '.join(sorted(declared))}), the example dgx_fonts_scale({', '.join(sorted(scales))}): "
                      "DGX takes one scale a program")
    if not has_boards(root):
        with open(os.path.join(PRISTINE, "display.c"), encoding="utf-8") as source:
            display = source.read().replace("@WIDTH@", str(screen["width"])).replace("@HEIGHT@", str(screen["height"]))
        files[f"{folder}/display.c"] = display.encode()
        lines = [re.sub(r"^(dgx_ui_program\([^)]*)\)", r"\1 display.c)", line) for line in lines]
        # a program in Tcl has no dgx_ui_program() line: display.c a line of its own; its scale of points is implied
        tcl = any(TCL_CALL.search(without_comments(line)) for line in lines)
        if tcl and not any(PROGRAM_CALL.search(without_comments(line)) for line in lines):
            lines.append("dgx_ui_program(display.c)")
        # the display of display.c told to DGX, whose scale of points takes it; boards tells it of a board
        if scales or tcl:
            lines.append(f"dgx_fonts_board(PIXELS {screen['width']} {screen['height']})")
        main_text = without_boards(main_text)
    for rel in files:
        real = os.path.realpath(os.path.join(root, rel))
        parts = os.path.relpath(real, root).replace(os.sep, "/").split("/")
        if not inside(root, real) or any(part.startswith(".") for part in parts) or any(part in NEVER_UNDER for part in parts[:-1]):
            return None, f"{rel}: not a file of the project the builder writes"
    in_way = sorted(rel for rel, data in files.items() if state_of(root, rel, data) == "changed")
    if in_way:
        return None, {"error": "in the way", "paths": in_way}
    there = {line.strip() for line in without_comments(listed).split("\n")}
    added = [line for line in lines if without_comments(line).strip() not in there]
    return {"files": files, "lists": lists, "listed": listed, "after": with_lines(listed, added) if added else listed, "added": added,
            "main": main_state(root), "main_text": main_text, "sdkconfig": sdkconfig_lacked(root, example_folder(pool, key))}, None


# the lines of an example's sdkconfig.defaults a program in Tcl needs: the builder writes no sdkconfig, so the project's
# lacking one is given to paste
SDKCONFIG_NEEDED = ("CONFIG_DGX_ENABLE_TCL=y",)


def sdkconfig_lacked(root, folder):
    """The lines of SDKCONFIG_NEEDED the example's sdkconfig.defaults has and the project's has not, one text, or None."""
    def lines_of(path):
        try:
            with open(path, encoding="utf-8", errors="replace") as source:
                return {line.strip() for line in source.read(LONGEST_BODY).splitlines()}
        except OSError:
            return set()
    asked, there = lines_of(os.path.join(folder, "sdkconfig.defaults")), lines_of(os.path.join(root, "sdkconfig.defaults"))
    lacked = [line for line in SDKCONFIG_NEEDED if line in asked and line not in there]
    return "\n".join(lacked) or None


def example_rels(root, pool, asked):
    """The files a start from an example may write, for the journal."""
    plan, _ = example_plan(root, pool, asked)
    if not plan:
        return []
    return [*plan["files"], plan["lists"], WRITTEN, *([plan["main"]["path"]] if plan["main"]["path"] else [])]


def start_example(root, pool, asked):
    """An example written into the project in one request, as the builder's Start from this example asks it: {"key",
    "folder", "screen"}. Its files into the folder, but one there of the same text; its lines at the end of the folder's
    CMakeLists, but a line there already; a pristine main source given the example's, any other left and its text given
    to paste; the sources written kept in the list. A file of the person's in the way stops it all. ({"written", "left",
    "lines", "main": {"path", "did"}, "paste"}, None), or (None, what is wrong)."""
    plan, problem = example_plan(root, pool, asked)
    if problem:
        return None, problem
    written_now, left, kept = [], [], {}
    for rel, data in plan["files"].items():
        if state_of(root, rel, data) == "same":
            left.append(rel)
        else:
            os.makedirs(os.path.dirname(os.path.join(root, rel)), exist_ok=True)
            write_file(root, rel, data)
            written_now.append(rel)
        if rel.endswith(".c"):
            kept[rel] = digest(data)
    if plan["added"]:
        write_file(root, plan["lists"], plan["after"].encode())
    main, paste = plan["main"], None
    if main["state"] == "pristine":
        write_file(root, main["path"], plan["main_text"].encode())
        kept[main["path"]] = digest(plan["main_text"].encode())
        written_now.append(main["path"])
        did = "written"
    else:
        did, paste = "left", plan["main_text"]
    keep_written(root, kept)
    return {"written": written_now, "left": left, "lines": plan["added"], "main": {"path": main["path"], "did": did}, "paste": paste,
            "sdkconfig": plan["sdkconfig"]}, None


PROGRAM_CALL = re.compile(r"(?<![A-Za-z0-9_])dgx_ui_program[ \t]*\(", re.IGNORECASE)
C_NAME = re.compile(r"[A-Za-z_][A-Za-z0-9_]{0,62}")


def program_sources(root):
    """The program's sources the project's dgx_ui_program() lines name, from the folder of each CMakeLists."""
    found = []
    for rel, text in project_lists(root).items():
        clean = without_comments(text)
        for call in PROGRAM_CALL.finditer(clean):
            for word in call_words(clean, call.end()):
                path = posixpath.normpath(posixpath.join(posixpath.dirname(rel), word))
                if word.endswith(".c") and not word.startswith("/") and not path.startswith("../") and path not in found:
                    found.append(path)
    return found


def program_code(root):
    """The program's files, as the Page tab lists them: the main source and its state, and each source a line names, the
    builder's while it is as written."""
    return {"main": main_state(root),
            "sources": [{"path": rel, "whose": "ours" if state_of(root, rel, None) == "ours" else "yours"} for rel in program_sources(root)
                        if os.path.isfile(os.path.join(root, rel))]}


def code_lacks(root, asked):
    """The names of the program a page uses that stand as a whole word in no .c of its folder: ({"lacks"}, None). The
    text of the sources is searched, not parsed."""
    folder, names = (asked.get("folder"), asked.get("names")) if isinstance(asked, dict) else (None, None)
    if not isinstance(folder, str) or not PAGE_FOLDER.fullmatch(folder):
        return None, "a component's folder: main/ or components/<name>/"
    if not isinstance(names, list) or len(names) > 500 or not all(isinstance(name, str) and C_NAME.fullmatch(name) for name in names):
        return None, "the names are names of C"
    texts = []
    try:
        entries = sorted(os.listdir(os.path.join(root, folder)))
    except OSError:
        entries = []
    for name in entries:
        path = os.path.join(root, folder, name)
        if name.endswith(".c") and os.path.isfile(path) and inside(root, os.path.realpath(path)):
            with open(path, encoding="utf-8", errors="replace") as source:
                texts.append(source.read(LONGEST_BODY))
    return {"lacks": [name for name in names if not any(re.search(rf"(?<![A-Za-z0-9_]){name}(?![A-Za-z0-9_])", text) for text in texts)]}, None


def code_add(root, asked):
    """Text appended to a source of the program the builder wrote and nobody changed since: ({}, None), or (None,
    "yours") for one that is the person's."""
    rel, text = (asked.get("path"), asked.get("text")) if isinstance(asked, dict) else (None, None)
    if not isinstance(rel, str) or rel not in program_sources(root) or not os.path.isfile(os.path.join(root, rel)):
        return None, "a source of the program a dgx_ui_program() line names"
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY:
        return None, "the text to add"
    if state_of(root, rel, None) != "ours":
        return None, "yours"
    with open(os.path.join(root, rel), "rb") as source:
        there = source.read()
    after = there + (b"" if not there or there.endswith(b"\n") else b"\n") + text.encode()
    write_file(root, rel, after)
    keep_written(root, {rel: digest(after)})
    return {}, None


def new_program(root, asked):
    """The program's part of a page that came from no example: {"folder", "page", "text"}, <folder>/<page>.c made of the
    text, dgx_ui_program(<page>.c) at the end of the folder's CMakeLists, the source kept in the list. ({"path", "call"},
    None), or (None, what is wrong): a file there already."""
    folder, page, text = (asked.get("folder"), asked.get("page"), asked.get("text")) if isinstance(asked, dict) else (None, None, None)
    lists, listed, problem = component_lists(root, folder)
    if problem:
        return None, problem
    if not isinstance(page, str) or not PAGE_NAME.fullmatch(page) or page.lower().startswith("dgx_"):
        return None, "a page's name is a name of C of at most 23 characters, not of dgx_"
    if not isinstance(text, str) or len(text.encode()) > LONGEST_BODY:
        return None, "the text of the source"
    rel = f"{folder}/{page}.c"
    if os.path.lexists(os.path.join(root, rel)):
        return None, f"{rel}: a file there already"
    call = f"dgx_ui_program({page}.c)"
    write_file(root, rel, text.encode())
    try:
        write_file(root, lists, with_lines(listed, [call]).encode())
    except OSError:
        os.remove(os.path.join(root, rel))
        raise
    keep_written(root, {rel: digest(text.encode())})
    return {"path": rel, "call": call}, None


# the types of what editor/ holds, a fixed table: a guess of the system's (mimetypes reads the registry of Windows and
# /etc/mime.types) that took .js for text/plain would keep the page's scripts from running
TYPES = {".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8", ".css": "text/css; charset=utf-8",
         ".json": "application/json", ".md": "text/plain; charset=utf-8", ".txt": "text/plain; charset=utf-8"}


class Calls:
    """The builder's files and the project's calls, for a handler of http.server of any server: this one's
    (handler_of()), or another's that mounts the builder under a prefix of its paths (mounted()). handle() answers what
    it owns, prefix + "/editor/..." and prefix + "/project...", whole, and returns True; any other path it leaves,
    False. The page is served from the editor/ of page, a copy of dgx-ui that page_copy() took, else this one's."""

    def __init__(self, project, token, port, page=None, prefix="", examples=None):
        self.root, self.served = os.path.realpath(project), os.path.realpath(os.path.join(page or ROOT, "editor"))
        self.examples = os.path.realpath(examples) if examples else os.path.join(page or ROOT, "examples")
        self.token, self.port, self.prefix = token, port, prefix
        self.own_origin = f"http://{ADDRESS}:{port}"
        self.journal, self.writing = Journal(), threading.Lock()

    def answer(self, request, code, value=None, body=None, kind="application/json"):
        body = body if body is not None else json.dumps({} if value is None else value).encode()
        request.send_response(code)
        if code != 204:
            request.send_header("Content-Type", kind)
            request.send_header("Content-Length", str(len(body)))
        request.send_header("Cache-Control", "no-store")
        request.send_header("Content-Security-Policy", CSP)
        request.end_headers()
        request.wfile.write(body)

    def allowed(self, request):
        """Only this address: another site in the browser can reach 127.0.0.1, by a name of its own that leads here,
        but not with this Host."""
        return request.headers.get("Host") == f"{ADDRESS}:{self.port}"

    def by_token(self, request):
        return secrets.compare_digest(request.headers.get("Authorization", ""), f"Bearer {self.token}")

    def from_own_page(self, request):
        """A page of another site can send to 127.0.0.1 without reading the answer: a write comes from this one. In the
        frame of VS Code's browser the page keeps this origin."""
        return request.headers.get("Origin") == self.own_origin

    def path_asked(self, address, **rule):
        rel = urllib.parse.parse_qs(address.query).get("path", [""])[0]
        return rel, problem_of(self.root, rel, **rule)

    def handle(self, request):
        """The request answered when its path is the builder's, True; else False, nothing sent. The prefix is matched
        at a boundary of the path's parts: "/xy" is not of "/x"."""
        address = urllib.parse.urlsplit(request.path)
        path = address.path
        if self.prefix:
            if not (path == self.prefix or path.startswith(self.prefix + "/")):
                return False
            path = path[len(self.prefix):]
        if not (path in ("/editor", "/project", "/examples") or path.startswith(("/editor/", "/project/", "/examples/"))):
            return False
        if request.command == "GET":
            self.get(request, address, path)
        elif request.command == "POST":
            self.post(request, address, path)
        else:
            self.answer(request, 405)
        return True

    def get(self, request, address, path):
        if not self.allowed(request):
            return self.answer(request, 403, {"error": "another Host"})
        if path == "/project" or path.startswith("/project/"):
            return self.project(request, address, path)
        if path == "/examples" or path.startswith("/examples/"):
            return self.pool(request, address, path)
        if path == "/editor":
            # the folder asked without its slash: to the folder, as a browser's relative paths of its page need
            request.send_response(301)
            request.send_header("Location", f"{self.prefix}/editor/")
            request.send_header("Content-Length", "0")
            request.end_headers()
            return None
        return self.file(request, urllib.parse.unquote(path[len("/editor/"):]))

    def file(self, request, rel):
        """A file of the builder's folder, the path unquoted once, its links followed and still inside it; the folder
        itself its index.html, any other folder none. No listing; the query is not read."""
        if "\0" in rel or rel.endswith("/"):
            return self.answer(request, 404)
        real = os.path.realpath(os.path.join(self.served, rel or "index.html"))
        if not inside(self.served, real) or not os.path.isfile(real):
            return self.answer(request, 404)
        with open(real, "rb") as data:
            body = data.read()
        request.send_response(200)
        request.send_header("Content-Type", TYPES.get(os.path.splitext(real)[1].lower(), "application/octet-stream"))
        request.send_header("Content-Length", str(len(body)))
        # every file asked again: a page cached from another copy or version would run one script of each. No
        # X-Frame-Options and no frame-ancestors: the browser of VS Code shows the page in a frame of its own
        request.send_header("Cache-Control", "no-cache")
        request.send_header("Content-Security-Policy", CSP)
        request.send_header("X-Content-Type-Options", "nosniff")
        request.end_headers()
        request.wfile.write(body)
        return None

    def pool(self, request, address, path):
        """The pool of examples: GET /examples, the examples; GET /examples/one?key=, what starting from one writes."""
        if not self.by_token(request):
            return self.answer(request, 401, {"error": "the token of the link"})
        if path == "/examples":
            return self.answer(request, 200, examples_of(self.examples))
        if path == "/examples/one":
            key = urllib.parse.parse_qs(address.query).get("key", [""])[0]
            if not EXAMPLE_KEY.fullmatch(key):
                return self.answer(request, 400, {"error": "an example's key is letters, digits and _"})
            one = example_files(self.examples, key)
            return self.answer(request, 200, one) if one else self.answer(request, 404, {"error": f"{key}: no such example"})
        return self.answer(request, 404)

    def project(self, request, address, path):
        if not self.by_token(request):
            return self.answer(request, 401, {"error": "the token of the link"})
        root = self.root
        if path == "/project":
            # whether fonts can be made at once: the project has a copy of DGX with its maker, so the page asks for none in vain
            copy = os.path.join(root, *DGX_COPY.split("/"))
            return self.answer(request, 200, {"name": project_name(root), "fonts": os.path.isfile(os.path.join(copy, "font2c", "dgx_fonts.py"))})
        if path == "/project/code":
            return self.answer(request, 200, program_code(root))
        if path == "/project/faces":
            faces, problem = machine_faces()
            return self.answer(request, 400, {"error": problem}) if problem else self.answer(request, 200, faces)
        if path == "/project/icons":
            return self.answer(request, 200, icons_named())
        if path == "/project/icons.ttf":
            if not ICONS_FONT.is_file():
                return self.answer(request, 404)
            body = ICONS_FONT.read_bytes()
            request.send_response(200)
            request.send_header("Content-Type", "font/ttf")
            request.send_header("Content-Length", str(len(body)))
            request.send_header("Cache-Control", "max-age=86400")
            request.send_header("X-Content-Type-Options", "nosniff")
            request.end_headers()
            request.wfile.write(body)
            return None
        if path == "/project/list":
            rel, problem = self.path_asked(address, listing=True)
            if problem:
                return self.answer(request, 400, {"error": problem})
            folder = os.path.join(root, rel)
            if not os.path.isdir(folder):
                return self.answer(request, 204, body=b"")  # none: not an error, which a browser would show in red
            entries = []
            with os.scandir(folder) as found:
                for entry in found:
                    if entry.is_symlink() and not inside(root, os.path.realpath(entry.path)):
                        continue  # a link out of the project is not shown
                    if entry.name.startswith("."):
                        continue  # nor a file or folder of a dot, a tool's, which the builder never reads
                    entries.append({"name": entry.name, "directory": entry.is_dir()})
            return self.answer(request, 200, sorted(entries, key=lambda entry: entry["name"]))
        if path == "/project/file":
            rel, problem = self.path_asked(address)
            if problem:
                return self.answer(request, 400, {"error": problem})
            full = os.path.join(root, rel)
            if not os.path.isfile(full):
                return self.answer(request, 204, body=b"")
            with open(full, "rb") as data:
                body = data.read()
            if reading(root, rel, os.path.realpath(full))[1]:
                body = b"".join(line.group(0).rstrip() + b"\n" for line in SDKCONFIG_SHOWN.finditer(body))
            return self.answer(request, 200, body=body, kind="application/octet-stream")
        return self.answer(request, 404)

    def post(self, request, address, path):
        root = self.root
        if not self.allowed(request):
            return self.answer(request, 403, {"error": "another Host"})
        if not self.by_token(request):
            return self.answer(request, 401, {"error": "the token of the link"})
        if not self.from_own_page(request):
            return self.answer(request, 403, {"error": "a write from another page"})
        if path not in ("/project/file", "/project/binary", "/project/image", "/project/page", "/project/fonts", "/project/font",
                        "/project/font-size", "/project/font-remove", "/project/appearance", "/project/names", "/project/images", "/project/example",
                        "/project/code/lacks", "/project/code/add", "/project/program", "/project/script/add", "/project/look", "/project/undo"):
            return self.answer(request, 404)
        length = request.headers.get("Content-Length", "")
        if not length.isdigit():
            return self.answer(request, 411)
        if int(length) > LONGEST_BODY:
            return self.answer(request, 413, {"error": f"a file of at most {LONGEST_BODY} bytes"})
        try:
            data = request.rfile.read(int(length))
        except OSError:  # nothing more came for TIMEOUT_S
            data = b""
        if len(data) < int(length):
            return self.answer(request, 400, {"error": "the body ended before its length: nothing written"})
        if path == "/project/image":
            try:
                asked = json.loads(data)
            except ValueError:
                return self.answer(request, 400, {"error": "not JSON"})
            made, problem = make_picture(root, asked)
            if problem:
                return self.answer(request, 400, {"error": problem})
            return self.answer(request, 200, {"dgxi": base64.b64encode(made).decode(), "length": len(made)})
        if path in ("/project/page", "/project/fonts", "/project/font", "/project/font-size", "/project/font-remove", "/project/appearance", "/project/names",
                    "/project/images", "/project/example", "/project/code/lacks", "/project/code/add", "/project/program", "/project/script/add", "/project/look"):
            try:
                asked = json.loads(data)
            except ValueError:
                return self.answer(request, 400, {"error": "not JSON"})
            act = {"/project/page": new_page, "/project/fonts": make_fonts, "/project/font": new_font, "/project/font-size": set_font_size, "/project/font-remove": remove_font,
                   "/project/appearance": new_appearance, "/project/names": new_names, "/project/images": new_images,
                   "/project/example": lambda root, asked: start_example(root, self.examples, asked),
                   "/project/code/lacks": code_lacks, "/project/code/add": code_add, "/project/program": new_program,
                   "/project/script/add": script_add, "/project/look": own_look}[path]
            rels = example_rels(root, self.examples, asked) if path == "/project/example" else written_by(path, asked)
            try:
                if rels is None:
                    made, problem = act(root, asked)
                else:
                    with self.writing:
                        made, problem = journaled(self.journal, root, rels, lambda: act(root, asked))
            except OSError as error:
                return self.answer(request, 500, {"error": f"{error.filename or ''}: {error.strerror or error}"})
            if problem:
                return self.answer(request, 400, problem if isinstance(problem, dict) else {"error": problem})
            return self.answer(request, 200, made)
        if path == "/project/undo":
            try:
                asked = json.loads(data)
            except ValueError:
                return self.answer(request, 400, {"error": "not JSON"})
            try:
                with self.writing:
                    restored = self.journal.undo(root, asked.get("id") if isinstance(asked, dict) else None)
            except ValueError as error:
                return self.answer(request, 400, {"error": str(error)})
            except OSError as error:
                return self.answer(request, 500, {"error": f"{error.filename or ''}: {error.strerror or error}"})
            return self.answer(request, 200, {"restored": restored})
        if path == "/project/binary":
            rel = urllib.parse.parse_qs(address.query).get("path", [""])[0]
            problem = png_problem(root, rel, data)
            if problem:
                return self.answer(request, 400, {"error": problem})
            folder = os.path.dirname(os.path.join(root, rel))
            try:
                os.makedirs(folder, exist_ok=True)  # images/ beside the file of needs, png_problem() allowed it
                write_file(root, rel, data)
            except OSError as error:
                return self.answer(request, 500, {"error": f"{rel}: {error.strerror or error}"})
            return self.answer(request, 200)
        rel, problem = self.path_asked(address, writing=True)
        if problem:
            return self.answer(request, 400, {"error": problem})
        try:
            write_file(root, rel, data)
        except OSError as error:
            # a folder that may not be written, a full disk: the page is told, and the server goes on
            return self.answer(request, 500, {"error": f"{rel}: {error.strerror or error}"})
        return self.answer(request, 200)


def mounted(project, token, port, prefix, examples=None):
    """The builder for another server on this computer, its page mounting the builder's (boards' tools/boards_mcp.py
    --serve): handle(request) of its http.server handler answers prefix + "/editor/..." and prefix + "/project...", by
    the rules of this server, with its token and port, and returns True; for any other path it returns False and sends
    nothing. The page is the project's copy's, as page_copy() takes it. The agent's /agent/* are not served."""
    return Calls(project, token, port, page_copy(project)[0], prefix, examples).handle


def handler_of(project, token, port, page=None, examples=None):
    """The handler of this server: the builder's files and calls, by Calls with no prefix; allowed(), by_token(),
    from_own_page() and answer() for a handler that extends it (tools/dgx_ui_mcp.py)."""
    calls = Calls(project, token, port, page, examples=examples)

    class Page(http.server.BaseHTTPRequestHandler):
        timeout = TIMEOUT_S

        def log_message(self, *_):
            pass

        def answer(self, code, value=None, body=None, kind="application/json"):
            calls.answer(self, code, value, body, kind)

        def allowed(self):
            return calls.allowed(self)

        def by_token(self):
            return calls.by_token(self)

        def from_own_page(self):
            return calls.from_own_page(self)

        def do_GET(self):
            if not calls.handle(self):
                self.answer(404)

        def do_POST(self):
            if not calls.handle(self):
                self.answer(404)

        def do_HEAD(self):
            return self.answer(405)

    return Page


def page_copy(project):
    """The copy of dgx-ui whose builder's page the project is served with, and what to say of it: the project's own, of
    the registry (managed_components/jef-sure__dgx-ui) or of git (managed_components/dgx-ui), so the page and its preview
    are of the version the project builds with; else this one's. Nothing of a copy is run here: its page runs in the
    browser, under CSP, and calls this server, whose rules of reading and writing are its own. The copy is taken when it
    lies in the project's managed_components/, its page speaks SERVER_API, read as text, and, where the registry's
    CHECKSUMS.json is there, every file of its page is as that file says. The checksums are of integrity, a copy spoiled
    or cut, not a boundary: a project can write them as it writes the copy; the boundary is the browser's sandbox, CSP
    and this server's rules."""
    managed = os.path.realpath(os.path.join(project, "managed_components"))
    for name in ("jef-sure__dgx-ui", "dgx-ui"):
        copy = os.path.join(project, "managed_components", name)
        real = os.path.realpath(copy)
        if not os.path.isdir(copy):
            continue
        if real == os.path.realpath(ROOT):
            return None, None
        if not inside(managed, real) or real == managed:
            return None, f"managed_components/{name} leads out of the project's managed_components: this server's own page"
        version = None
        try:
            with open(os.path.join(real, "idf_component.yml"), encoding="utf-8", errors="replace") as manifest:
                found = re.search(r'^version:\s*"?([^"\s]+)"?\s*$', manifest.read(LONGEST_BODY), re.M)
                version = found.group(1) if found else None
            with open(os.path.join(real, "editor", "host_server.js"), encoding="utf-8", errors="replace") as host:
                api = re.search(r"\bDGX_UI_SERVER_API\s*=\s*(\d+)", host.read(LONGEST_BODY))
        except OSError:
            return None, f"managed_components/{name} has no builder's page: this server's own page"
        if not api or int(api.group(1)) != SERVER_API:
            return None, (f"the project builds with dgx-ui {version or '?'}, whose builder this server does not speak to: its own, "
                          f"python3 managed_components/{name}/tools/dgx_ui_mcp.py --serve")
        editor = os.path.join(real, "editor")
        for folder, _, names in os.walk(editor, followlinks=False):
            for each in names:
                if not inside(editor, os.path.realpath(os.path.join(folder, each))):
                    return None, f"managed_components/{name}/editor has a link out of it: this server's own page"
        sums = os.path.join(real, "CHECKSUMS.json")
        if os.path.isfile(sums):
            try:
                with open(sums, encoding="utf-8") as listed:
                    files = {one["path"]: one["hash"] for one in json.load(listed)["files"]}
            except (OSError, ValueError, KeyError, TypeError):
                return None, f"managed_components/{name}/CHECKSUMS.json does not read: this server's own page"
            for folder, _, names in os.walk(editor):
                for each in names:
                    rel = os.path.relpath(os.path.join(folder, each), real).replace(os.sep, "/")
                    with open(os.path.join(folder, each), "rb") as data:
                        if files.get(rel) != hashlib.sha256(data.read()).hexdigest():
                            return None, f"managed_components/{name}/{rel} is not as its CHECKSUMS.json says: this server's own page"
        return real, f"the builder's page of the project's dgx-ui {version or '?'}: managed_components/{name}"
    return None, None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--project", type=pathlib.Path, default=pathlib.Path.cwd(), help="the project's folder; the current one by default")
    parser.add_argument("--port", type=int, default=None, help=f"the port; {DEFAULT_PORT} by default, any free one when it is taken")
    parser.add_argument("--examples", type=pathlib.Path, default=None, help="the folder of the pool of examples; the examples/ of the builder's copy by default")
    args = parser.parse_args()
    if not args.project.is_dir():
        parser.error(f"--project {args.project}: no such folder")
    try:
        server = http.server.ThreadingHTTPServer((ADDRESS, DEFAULT_PORT if args.port is None else args.port), None)
    except OSError as error:
        if args.port is not None:
            parser.error(f"--port {args.port}: {error.strerror or error}")
        server = http.server.ThreadingHTTPServer((ADDRESS, 0), None)
        print(f"Port {DEFAULT_PORT} is taken: served on another, where the builder's settings in the browser start anew.", flush=True)
    port = server.server_address[1]
    token = secrets.token_urlsafe(24)
    page, said = page_copy(os.path.realpath(args.project))
    if said:
        print(said, flush=True)
    server.RequestHandlerClass = handler_of(args.project, token, port, page, args.examples)
    server.daemon_threads = True
    print(f"http://{ADDRESS}:{port}/editor/#project={token}", flush=True)
    print(f"The builder reads and writes {args.project.resolve()}", flush=True)
    print("Ctrl-C stops the server.", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
