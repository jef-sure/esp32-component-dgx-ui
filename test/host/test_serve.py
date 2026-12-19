#!/usr/bin/env python3
"""
test_serve.py: tools/dgx_ui_serve.py on a project in a temporary directory. The builder's files served, nothing else
of the component, each under the Content-Security-Policy that lets a page call nothing but the server; the project
listed, read and written by the token of the link; a new page, its file and its line at the end of its component's
CMakeLists, refused for a folder of no component, a name not of C, a file there, a names file or appearance no call
names, a text of no page, nothing written; each refusal: another Host, for a file of the page too, no token or
another, a write from another page, a path with "..", from the root, of a backslash, a link leading out, into a folder
not there, a body too large or cut short; no answer to a question of another origin and no header that keeps the page
out of a frame. What is read: the CMakeLists, CMakePresets.json, the files the calls name, the pages and appearances
there, the fonts DGX writes, the board's entry, of a build's sdkconfig the panel's lines alone; never sdkconfig, a file
of a dot (.env, .git/config), dependencies.lock, a source, a .json of the program's. What is written: the files the
project's calls of dgx-ui name, read anew at each write, and pages and appearances already there; never a file or
folder of a dot, a file the build reads by its name (CMakeLists.txt, CMakeCache.txt, CMake*.json, sdkconfig*) in any
case of letters, nor anything under build/, managed_components/ or a folder of a build, even when a call names it. The
builder's own reading of the calls (store.js, under node) gives no file the server's leaves out. A write through a link
within the project writes the file it leads to and keeps a file's mode. A link of the page's folder leading out of it,
to a folder beside it too, not followed. The project's own copy of dgx-ui, of the registry or of git, gives its page,
nothing of it run; a copy out of managed_components/, of another API, of a link out or not as its checksums say, the
server's own page; a fixed port, and another when it is taken.
"""
import hashlib
import http.client
import importlib.util
import json
import os
import pathlib
import re
import shutil
import socket
import stat
import subprocess
import sys
import tempfile
import time

here = pathlib.Path(__file__).resolve().parent
SERVER = here.parent.parent / "tools" / "dgx_ui_serve.py"
failures = []
checks = 0
started = []  # every server started: stopped at the end, whatever stopped the test


def check(held, what):
    global checks
    checks += 1
    if not held:
        failures.append(what)
    return held


def start(project, *options, env=None, server=SERVER):
    """The server on a project: its process, the port and token of the link it prints first, and all it printed before."""
    process = subprocess.Popen([sys.executable, str(server), "--project", str(project), *options], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, env=env)
    started.append(process)
    said, link = [], None
    for _ in range(10):  # to the last line it prints at the start
        line = process.stdout.readline()
        if not line:
            break
        said.append(line.rstrip("\n"))
        link = link or re.match(r"http://127\.0\.0\.1:(\d+)/editor/#project=([\w-]+)$", said[-1])
        if said[-1] == "Ctrl-C stops the server.":
            break
    if link:
        return process, int(link.group(1)), link.group(2), said
    process.kill()
    return process, None, None, said


def server_module():
    """The server's own functions, its file imported as a module."""
    spec = importlib.util.spec_from_file_location("dgx_ui_serve", SERVER)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


# the builder's reading of a CMakeLists, store.js's cmakeCalls() in a context as the page's (the scripts of index.html
# but app.js), on the files given: the paths of each call, its file, its names and its appearance
STORE_CALLS = r"""
const fs = require('fs'), path = require('path'), vm = require('vm');
const [editor, root, ...lists] = process.argv.slice(1);
const sandbox = { console, TextEncoder, TextDecoder, WebAssembly, atob, setTimeout, clearTimeout, queueMicrotask, Promise, URL,
                  navigator: { userAgent: '' } };
sandbox.window = sandbox;
vm.createContext(sandbox);
for (const [, script] of fs.readFileSync(path.join(editor, 'index.html'), 'utf8').matchAll(/<script src="([^"]+)">/g)) {
    if (script === 'app.js' || script === 'start.js') continue;
    const exported = { 'vendor/vue.global.prod.js': 'Vue', 'vendor/pinia.iife.prod.js': 'Pinia' }[script];
    vm.runInContext(fs.readFileSync(path.join(editor, script), 'utf8') + (exported ? `\n;window.${exported} = ${exported};` : ''), sandbox);
}
const paths = [];
for (const list of lists) {
    const said = vm.runInContext(`dgxUiBuilderStore.cmakeCalls(${JSON.stringify(list)}, ${JSON.stringify(fs.readFileSync(path.join(root, list), 'utf8'))})`, sandbox);
    for (const call of said.calls) paths.push(...[call.file, call.names, call.appearance].filter(Boolean));
}
console.log(JSON.stringify(paths));
"""


def store_paths(root, lists):
    done = subprocess.run(["node", "-e", STORE_CALLS, str(SERVER.parent.parent / "editor"), str(root), *lists], capture_output=True,
                          text=True, timeout=60)
    return json.loads(done.stdout) if done.returncode == 0 else None


def stop(process):
    process.kill()
    process.wait(timeout=10)
    process.stdout.close()


umask = os.umask(0o022)  # the test's own umask, which the server takes
os.umask(umask)
work = pathlib.Path(tempfile.mkdtemp(prefix="dgx-ui-serve-"))
try:
    project, outside = work / "demo", work / "outside"
    for folder in (project / "main", project / "build", project / "managed_components" / "dgx" / "include", outside / "deep", project / "pages",
                   project / ".vscode", project / ".claude", project / "build-cyd", project / "build-x", project / "Build", project / "components" / "x"):
        folder.mkdir(parents=True)
    (outside / "secret.txt").write_text("not the project's\n")
    beside = work / "demo-beside"  # its name begins as the project's: out of it all the same
    beside.mkdir()
    (beside / "secret.json").write_text("{}\n")
    (outside / "deep" / "secret.json").write_text("{}\n")
    # calls of dgx-ui, some naming what is never written
    top_list = ("project(demo)\ndgx_ui_tree(.vscode/tasks.json)\ndgx_ui_tree(CMakePresets.json)\ndgx_ui_tree(Build/page.json)\n"
                "dgx_ui_tree(build-cyd/page.json)\ndgx_ui_names(Requirements.txt)\ndgx_ui_tree(SdkConfig.json)\n")
    main_list = ("dgx_ui_tree(home.json NAMES names.txt APPEARANCE look.json)  # dgx_ui_tree(commented.json)\n"
                 "dgx_ui_tree(new.json)\ndgx_ui_tree(linked.json)\ndgx_ui_names(cmakelists.txt)\ndgx_ui_names(CMakeCache.txt)\n"
                 "dgx_ui_tree(nothere/page.json)\n")
    (project / "CMakeLists.txt").write_text(top_list)
    (project / "sdkconfig").write_text("CONFIG_X=y\n")
    (project / "main" / "CMakeLists.txt").write_text(main_list)
    (project / "components" / "x" / "CMakeLists.txt").write_text('idf_component_register()\nDGX_UI_NAMES("other.txt" PREFIX volume)\n')
    (project / "components" / "x" / "other.txt").write_text("value volume &volume\n")
    (project / "main" / "home.json").write_text('{"dgx-ui": 1}\n')
    (project / "main" / "look.json").write_text('{"dgx-ui": 1, "colors": {}}\n')
    (project / "main" / "data.json").write_text('{"rows": [1, 2]}\n')  # a .json of the program's, no description
    (project / "main" / "linked.json").symlink_to(project / "main" / "CMakeLists.txt")  # named by a call, a link to what is never written
    (project / "main" / "cmakelists.txt").write_text("")
    (project / "pages" / "loaded.json").write_text('{"dgx-ui": 1, "tree": {"kind": "box"}}\n')  # a page loaded at run time
    (project / "pages" / "look_like.json").write_text('{"dgx-ui": 1, "colors": {}}\n')  # an appearance loaded at run time
    (project / "pages" / "look_spoiled.json").write_text('{"dgx-ui": 1, "colors": {"paper": \n')  # one that does not read, to be mended
    (project / "pages" / "versioned.json").write_text('{"dgx-ui": 1, "name": "x"}\n')  # "dgx-ui" alone: neither a page nor an appearance
    (project / "pages" / "colors_alone.json").write_text('{"colors": {}}\n')  # "colors" with no "dgx-ui"
    (project / "build-x" / "look.json").write_text('{"dgx-ui": 1, "colors": {}}\n')  # an appearance where none is looked for
    (project / ".vscode" / "look.json").write_text('{"dgx-ui": 1, "colors": {}}\n')
    (project / "build-x" / "page.json").write_text('{"dgx-ui": 1, "tree": {"kind": "box"}}\n')  # a page where pages are not looked for
    (project / ".vscode" / "page.json").write_text('{"dgx-ui": 1, "tree": {"kind": "box"}}\n')
    (project / ".vscode" / "settings.json").write_text("{}\n")
    (project / "build-cyd" / "CMakeCache.txt").write_text("# a build's\n")
    for name in ("CMakePresets.json", "package.json", "version.txt", ".mcp.json"):
        (project / name).write_text("{}\n")
    (project / "main" / "names.txt").write_text("value volume &volume\n")
    # what the builder does not read: a secret of the program's, the configuration, a tool's
    (project / "sdkconfig").write_text("CONFIG_X=y\nCONFIG_WIFI_PASSWORD=secret\n") if not (project / "sdkconfig").exists() else None
    (project / "main" / "secrets.h").write_text("#define PASSWORD \"secret\"\n")
    (project / ".env").write_text("TOKEN=secret\n")
    (project / ".git").mkdir(exist_ok=True)
    (project / ".git" / "config").write_text("[remote] url = secret\n")
    (project / "dependencies.lock").write_text("secret: 1\n")
    (project / "main" / "wifi.json").write_text('{"ssid": "secret", "password": "secret"}\n')  # a .json of the program's
    # what it does read: the preset, a build's sdkconfig of the panel's lines alone, the fonts DGX writes, the board's entry
    (project / "CMakePresets.json").write_text('{"configurePresets": []}\n')
    (project / "build-host").mkdir()
    (project / "build-host" / "CMakeCache.txt").write_text("# a build's\n")
    (project / "build-host" / "sdkconfig").write_text("CONFIG_WIFI_PASSWORD=secret\nCONFIG_BOARD_HOST_WIDTH=320\nCONFIG_BOARD_HOST_HEIGHT=240\n"
                                                      "CONFIG_BOARD_HOST_COLOR_BITS=16\n")
    (project / "build" / "cyd" / "dgx_fonts").mkdir(parents=True)
    (project / "build" / "cyd" / "dgx_fonts" / "dgx_fonts-files.txt").write_text("small small.dgxf\n")
    (project / "build" / "cyd" / "dgx_fonts" / "small.dgxf").write_bytes(b"DGXF")
    (project / "build" / "cyd" / "dgx_fonts" / "other.bin").write_bytes(b"secret")
    (project / "components" / "local-boards" / "boards" / "cyd").mkdir(parents=True)
    (project / "components" / "local-boards" / "boards" / "cyd" / "board.json").write_text('{"devices": {}}\n')
    (project / "components" / "local-boards" / "boards" / "cyd" / "notes.json").write_text('{"secret": 1}\n')
    (project / "main" / "names.txt").chmod(0o640)
    (project / "main" / "out.txt").symlink_to(outside / "secret.txt")
    (project / "main" / "out_dir").symlink_to(outside / "deep")
    (project / "main" / "out_new.json").symlink_to(outside / "made.json")  # leads to no file yet, out of the project
    (project / "main" / "same.json").symlink_to(project / "main" / "look.json")
    (project / "main" / "beside.json").symlink_to(beside / "secret.json")
    (project / ".alias.json").symlink_to(project / "main" / "look.json")  # a name of a dot, of a file the calls name
    (project / "main" / "alias.json").symlink_to(project / "main" / "CMakeLists.txt")  # a name the builder writes, of a file it does not
    (project / "main" / "into_build").symlink_to(project / "build")

    process, port, token, said = start(project, "--port", "0")
    check(port is not None, f"the link printed: {said}")
    if port is None:
        raise SystemExit(1)
    host = f"127.0.0.1:{port}"
    origin = f"http://{host}"

    def ask(method, path, body=None, headers=None, token_given=True, origin_given=True, host_given=host):
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
        sent = {"Host": host_given}
        if token_given:
            sent["Authorization"] = f"Bearer {token if token_given is True else token_given}"
        if origin_given and method == "POST":
            sent["Origin"] = origin if origin_given is True else origin_given
        sent.update(headers or {})
        connection.putrequest(method, path, skip_host=True, skip_accept_encoding=True)
        for key, value in sent.items():
            connection.putheader(key, value)
        data = body.encode() if isinstance(body, str) else body
        if data is not None and "Content-Length" not in sent:
            connection.putheader("Content-Length", str(len(data)))
        connection.endheaders(data)
        response = connection.getresponse()
        answer = (response.status, response.read(), dict(response.getheaders()))
        connection.close()
        return answer

    def at(kind, rel):
        return f"/project/{kind}?path=" + "".join(c if c.isalnum() or c in "/._-" else f"%{ord(c):02X}" for c in rel)

    # the builder's files, and nothing else of the component
    status, body, headers = ask("GET", "/editor/index.html", token_given=False)
    check(status == 200 and b"dgxUiBuilderMount" in body, f"the page served: {status}")
    csp = headers.get("Content-Security-Policy", "")
    check("connect-src 'self'" in csp and "default-src 'self'" in csp and "script-src 'self' 'unsafe-eval' 'wasm-unsafe-eval'" in csp and
          "base-uri 'none'" in csp, f"the page under its Content-Security-Policy: {csp}")
    check("X-Frame-Options" not in headers and "frame-ancestors" not in headers.get("Content-Security-Policy", ""),
          f"no header keeps the page out of a frame: {headers}")
    check(ask("GET", "/editor/host_server.js", token_given=False)[0] == 200, "its host served")
    check(ask("GET", "/editor/preview/dgx_ui_preview.js", token_given=False)[0] == 200, "the preview's module served")
    check(ask("GET", "/editor/%68ost_server.js", token_given=False)[0] == 200, "a file of the page by an encoded name served")
    for path in ("/editor/../CHANGES.md", "/editor/%2e%2e/CHANGES.md", "/editor/%252e%252e/CHANGES.md", "/editor/%25252e%25252e/CHANGES.md",
                 "/editor/..%2fCHANGES.md", "/editor/%2e%2e%2fCHANGES.md", "/editor/%252e%252e/src/dgx_ui.c", "/editor/%252e%252e/tools/dgx_ui_serve.py",
                 "/editor/preview/%2e%2e%2f%2e%2e%2fCHANGES.md", "/src/dgx_ui.c", "/tools/dgx_ui_serve.py", "/", "/CHANGES.md"):
        check(ask("GET", path, token_given=False)[0] == 404, f"{path}: not served")
    check(ask("GET", "/editor/index.html", host_given=f"localhost:{port}")[0] == 403, "the page by another Host: refused")
    check(ask("GET", "/editor/index.html", host_given="evil.example")[0] == 403, "the page by a name of another site: refused")

    # the project by the token
    status, body, _ = ask("GET", "/project")
    check(status == 200 and json.loads(body) == {"name": "demo", "fonts": False}, f"the project's name, no fonts made at once with no copy of DGX: {status} {body}")
    check(ask("GET", "/project", token_given=False)[0] == 401, "no token: refused")
    check(ask("GET", "/project", token_given="x" + token)[0] == 401, "another token: refused")
    check(ask("GET", at("list", ""), host_given="evil.example")[0] == 403, "a call by another Host: refused")
    status, body, _ = ask("GET", at("list", ""))
    check(status == 200 and [entry["name"] for entry in json.loads(body)] == sorted(name for name in os.listdir(project) if not name.startswith(".")),
          f"the project listed, nothing of a dot: {body}")
    for rel in (".git", ".vscode", "main/../.git"):
        status, body, _ = ask("GET", at("list", rel))
        check(status == 400 and b"config" not in body and b"settings" not in body, f"{rel}: not listed ({status})")
    status, body, _ = ask("GET", at("list", "main"))
    check(status == 200 and b"home.json" in body and b"same.json" in body and b"out" not in body, f"links out not listed: {body}")
    check(ask("GET", at("list", "nothing"))[:2] == (204, b""), "a folder not there: 204, no content")
    check(ask("GET", at("list", "main/out_dir"))[0] == 400, "a folder out, by a link: refused")
    status, body, _ = ask("GET", at("file", "main/home.json"))
    check(status == 200 and body == b'{"dgx-ui": 1}\n', f"a file read: {status} {body}")
    check(ask("GET", at("file", "main/none.json"))[:2] == (204, b""), "a file not there: 204, no content")
    check(ask("GET", at("file", "main/home.json"))[2].get("Content-Security-Policy") == csp, "a file of the project under the same policy")
    # reads by a rule, as writes are
    (project / "SdkConfig.json").write_text('{"dgx-ui": 1, "tree": {"secret": 1}}\n')  # a call names it, a description in it
    (project / ".vscode" / "tasks.json").write_text('{"dgx-ui": 1, "tree": {"secret": 1}}\n')  # a call names it, in a folder of a dot
    for rel in ("sdkconfig", ".env", "main/secrets.h", ".git/config", "dependencies.lock", "main/wifi.json", "build/cyd/dgx_fonts/other.bin",
                "components/local-boards/boards/cyd/notes.json", "main/data.json", ".vscode/settings.json", ".vscode/page.json", ".vscode/tasks.json",
                "SdkConfig.json"):
        status, body, _ = ask("GET", at("file", rel))
        check(status == 400 and b"secret" not in body, f"{rel}: not read ({status} {body[:80]})")
    for rel, wanted in (("CMakeLists.txt", None), ("main/CMakeLists.txt", None), ("components/x/CMakeLists.txt", None), ("CMakePresets.json", None),
                        ("main/names.txt", None), ("main/look.json", None), ("pages/loaded.json", None), ("pages/look_like.json", None),
                        ("build/cyd/dgx_fonts/dgx_fonts-files.txt", None), ("build/cyd/dgx_fonts/small.dgxf", b"DGXF"),
                        ("components/local-boards/boards/cyd/board.json", None),
                        ("build-host/sdkconfig", b"CONFIG_BOARD_HOST_WIDTH=320\nCONFIG_BOARD_HOST_HEIGHT=240\nCONFIG_BOARD_HOST_COLOR_BITS=16\n")):
        status, body, _ = ask("GET", at("file", rel))
        check(status == 200 and (wanted is None or body == wanted), f"{rel}: read ({status} {body[:80]})")
    # the project's sdkconfig.<BOARD> of the default preset, where a preset of boards keeps it: the panel's six lines alone;
    # another board's not read; neither written
    presets = (project / "CMakePresets.json").read_text()
    (project / "CMakePresets.json").write_text('{"configurePresets": [{"name": "default", "cacheVariables": {"BOARD": "x"}}]}\n')
    six = (b"CONFIG_BOARD_DISPLAY_WIDTH=480\nCONFIG_BOARD_DISPLAY_HEIGHT=272\nCONFIG_BOARD_DISPLAY_COLOR_BITS=16\n"
           b"CONFIG_BOARD_HOST_WIDTH=480\nCONFIG_BOARD_HOST_HEIGHT=272\nCONFIG_BOARD_HOST_COLOR_BITS=16\n")
    (project / "sdkconfig.x").write_bytes(b"CONFIG_WIFI_PASSWORD=secret\n" + six)
    (project / "sdkconfig.y").write_bytes(b"CONFIG_WIFI_PASSWORD=secret\n" + six)
    status, body, _ = ask("GET", at("file", "sdkconfig.x"))
    check(status == 200 and body == six, f"sdkconfig.x of the preset's board: the six lines alone ({status} {body[:80]})")
    status, body, _ = ask("GET", at("file", "sdkconfig.y"))
    check(status == 400 and b"secret" not in body, f"sdkconfig.y of another board: not read ({status})")
    status, _, _ = ask("POST", at("file", "sdkconfig.x"), b"CONFIG_X=y\n")
    check(status == 400 and b"secret" in (project / "sdkconfig.x").read_bytes(), f"sdkconfig.x: not written ({status})")
    (project / "CMakePresets.json").write_text(presets)
    status, _, _ = ask("GET", at("file", "sdkconfig.x"))
    check(status == 400, f"sdkconfig.x with no board of that name in the preset: not read ({status})")
    # a read goes by the file a link leads to: a link of a list's name, or of a name a call gives, to another file is refused
    (project / "CMakePresets.json").unlink()
    (project / "CMakePresets.json").symlink_to(project / "main" / "secrets.h")
    (project / "components" / "linked").mkdir()
    (project / "components" / "linked" / "CMakeLists.txt").symlink_to(project / "main" / "secrets.h")
    (project / "components" / "named").mkdir()
    (project / "components" / "named" / "CMakeLists.txt").write_text("dgx_ui_tree(page.json)\n")
    (project / "components" / "named" / "page.json").symlink_to(project / "main" / "wifi.json")
    for rel in ("CMakePresets.json", "components/linked/CMakeLists.txt", "components/named/page.json"):
        status, body, _ = ask("GET", at("file", rel))
        check(status == 400 and b"secret" not in body, f"{rel}, a link to another file: not read ({status} {body[:60]})")
    (project / "CMakePresets.json").unlink()
    (project / "CMakePresets.json").write_text(presets)
    shutil.rmtree(project / "components" / "linked")
    shutil.rmtree(project / "components" / "named")
    for rel in ("../outside/secret.txt", "main/../../outside/secret.txt", str(outside / "secret.txt"), "/etc/passwd", "main\\home.json",
                "main//home.json", "./main/home.json", "main/out.txt", "main/out_dir/secret.json", "main/beside.json", "../demo-beside/secret.json"):
        status, body, _ = ask("GET", at("file", rel))
        check(status == 400 and b"secret" not in body and b"not the project" not in body, f"{rel}: not read ({status})")

    # writes: what the calls name, a file they name created, a page there; every other file of the project kept as it is
    kept = {path: path.read_bytes() for path in project.rglob("*") if path.is_file() and not path.is_symlink()}
    for rel, text in (("main/home.json", '{"dgx-ui": 1, "tree": {"kind": "label"}}\n'), ("main/look.json", '{"dgx-ui": 1, "colors": {}}\n'),
                      ("main/new.json", '{"dgx-ui": 1, "tree": {"kind": "label"}}\n'), ("components/x/other.txt", "value level &level\n"),
                      ("pages/loaded.json", '{"dgx-ui": 1, "tree": {"kind": "label"}}\n'),
                      ("pages/look_like.json", '{"dgx-ui": 1, "colors": {"paper": "#000000"}}\n'),
                      ("pages/look_spoiled.json", '{"dgx-ui": 1, "colors": {"paper": "#000000"}}\n')):
        status, body, _ = ask("POST", at("file", rel), text)
        check(status == 200 and (project / rel).read_text() == text, f"{rel} written: {status} {body}")
    status, _, _ = ask("POST", at("file", "main/names.txt"), "value level &level\n")
    names = project / "main" / "names.txt"
    check(status == 200 and names.read_text() == "value level &level\n" and stat.S_IMODE(names.stat().st_mode) == 0o640,
          "a names file written, its mode kept")
    status, _, _ = ask("POST", at("file", "main/same.json"), '{"dgx-ui": 1, "name": "same"}\n')
    check(status == 200 and (project / "main" / "same.json").is_symlink() and
          (project / "main" / "look.json").read_text() == '{"dgx-ui": 1, "name": "same"}\n', "a write through a link in the project: its file")
    check(not [name for name in os.listdir(project / "main") if name.startswith(".dgx_ui_serve.")], "no file left beside")
    refusals = [
        ("no token", dict(token_given=False), "main/a.json", 401),
        ("another token", dict(token_given=token[::-1]), "main/a.json", 401),
        ("another Host", dict(host_given="evil.example"), "main/a.json", 403),
        ("no Origin", dict(origin_given=False), "main/a.json", 403),
        ("another Origin", dict(origin_given="http://evil.example"), "main/a.json", 403),
        ("the Origin of another port", dict(origin_given=f"http://127.0.0.1:{port + 1}"), "main/a.json", 403),
        ("CMakeLists.txt", {}, "CMakeLists.txt", 400),
        ("a file no call names", {}, "main/page.json", 400),
        ("a .json of the program's", {}, "main/data.json", 400),
        ("a .json of \"dgx-ui\" alone, neither a page nor an appearance", {}, "pages/versioned.json", 400),
        ("a .json of \"colors\" with no \"dgx-ui\"", {}, "pages/colors_alone.json", 400),
        ("an appearance where none is looked for", {}, "build-x/look.json", 400),
        ("an appearance in a folder of a dot", {}, ".vscode/look.json", 400),
        ("a call's file in a comment", {}, "main/commented.json", 400),
        ("a .json no call names, a description in its body", {}, "pages/new.json", 400),
        ("a page where pages are not looked for", {}, "build-x/page.json", 400),
        ("a page in a folder of a dot", {}, ".vscode/page.json", 400),
        (".vscode/tasks.json, a call naming it", {}, ".vscode/tasks.json", 400),
        (".vscode/settings.json", {}, ".vscode/settings.json", 400),
        (".claude/settings.json", {}, ".claude/settings.json", 400),
        (".mcp.json", {}, ".mcp.json", 400),
        (".devcontainer.json", {}, ".devcontainer.json", 400),
        ("CMakePresets.json, a call naming it", {}, "CMakePresets.json", 400),
        ("CMakeUserPresets.json", {}, "CMakeUserPresets.json", 400),
        ("CMakeCache.txt", {}, "build-cyd/CMakeCache.txt", 400),
        ("CMakeCache.txt where no build is, a call naming it", {}, "main/CMakeCache.txt", 400),
        ("a folder not there, a call naming it", {}, "main/nothere/page.json", 400),
        ("a name of a dot, a link to a file the calls name", {}, ".alias.json", 400),
        ("a folder of a build, a call naming it", {}, "build-cyd/page.json", 400),
        ("package.json", {}, "package.json", 400),
        ("version.txt", {}, "version.txt", 400),
        ("Build/, a call naming it", {}, "Build/page.json", 400),
        ("Requirements.txt, a call naming it", {}, "Requirements.txt", 400),
        ("SdkConfig.json, a call naming it", {}, "SdkConfig.json", 400),
        ("cmakelists.txt, a call naming it", {}, "main/cmakelists.txt", 400),
        ("a link named by a call, to a CMakeLists.txt", {}, "main/linked.json", 400),
        ("a component's CMakeLists.txt", {}, "main/CMakeLists.txt", 400),
        ("requirements.txt", {}, "main/requirements.txt", 400),
        ("sdkconfig", {}, "sdkconfig", 400),
        ("sdkconfig.json", {}, "sdkconfig.json", 400),
        ("a source", {}, "main/main.c", 400),
        ("under build/", {}, "build/a.json", 400),
        ("under managed_components/", {}, "managed_components/dgx/include/a.json", 400),
        ("a folder not there", {}, "pages/a.json", 400),
        ("..", {}, "../a.json", 400),
        ("from the root", {}, str(work / "a.json"), 400),
        ("a link out", {}, "main/out.txt", 400),
        ("a link out to no file yet", {}, "main/out_new.json", 400),
        ("a folder out, by a link", {}, "main/out_dir/secret.json", 400),
        ("a link to a folder whose name begins as the project's", {}, "main/beside.json", 400),
        ("a link in the project to a CMakeLists.txt", {}, "main/alias.json", 400),
        ("under build/, by a link in the project", {}, "main/into_build/a.json", 400),
    ]
    for what, options, rel, code in refusals:
        status, body, _ = ask("POST", at("file", rel), '{"spoiled": true}\n', **options)
        check(status == code, f"a write, {what}: {status} {body}, not {code}")
    check((outside / "secret.txt").read_text() == "not the project's\n" and (outside / "deep" / "secret.json").read_text() == "{}\n" and
          not (outside / "made.json").exists() and not (work / "a.json").exists() and (beside / "secret.json").read_text() == "{}\n",
          "nothing written out of the project")
    written = {project / rel for rel in ("main/home.json", "main/look.json", "main/names.txt", "components/x/other.txt", "pages/loaded.json",
                                         "pages/look_like.json", "pages/look_spoiled.json")}
    changed = [str(path.relative_to(project)) for path, data in kept.items() if path not in written and path.read_bytes() != data]
    made = [str(path.relative_to(project)) for path in project.rglob("*") if path.is_file() and not path.is_symlink() and path not in kept and
            path.name != "new.json"]
    check(not changed and not made and (project / "main" / "alias.json").is_symlink() and (project / "main" / "linked.json").is_symlink(),
          f"nothing of the refused written: changed {changed}, made {made}")

    # the calls read at each write: one added to main/CMakeLists.txt, its file written with no restart
    status, _, _ = ask("POST", at("file", "main/later.json"), "{}\n")
    (project / "main" / "CMakeLists.txt").write_text(main_list + "dgx_ui_tree(later.json)\n")
    status_after, _, _ = ask("POST", at("file", "main/later.json"), "{}\n")
    check(status == 400 and status_after == 200 and (project / "main" / "later.json").read_text() == "{}\n",
          f"a call added, its file written at once: {status} then {status_after}")

    # a new page: its file and its line at the end of its component's CMakeLists, the one write of a CMakeLists; refused,
    # nothing written
    x_list = project / "components" / "x" / "CMakeLists.txt"
    x_before = x_list.read_text()
    page = '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"]}}\n'

    def new_page(**asked):
        status, body, _ = ask("POST", "/project/page", json.dumps({"folder": "components/x", "name": "home", "text": page, **asked}))
        return status, json.loads(body or b"{}")
    status, made = new_page(names="other.txt")
    check(status == 200 and (project / "components" / "x" / "home.json").read_text() == page and
          x_list.read_text() == x_before + "dgx_ui_tree(home.json NAMES other.txt)\n" and
          made == {"path": "components/x/home.json", "from": "components/x/CMakeLists.txt:3", "call": "dgx_ui_tree(home.json NAMES other.txt)", "undo": made.get("undo")} and
          isinstance(made.get("undo"), str),
          f"a new page: its file and its line ({status} {made})")
    check(stat.S_IMODE((project / "components" / "x" / "home.json").stat().st_mode) == 0o666 & ~umask,
          f"a new page of the mode a new file takes, not 0600: {oct(stat.S_IMODE((project / 'components' / 'x' / 'home.json').stat().st_mode))}")
    (project / "components" / "y").mkdir()
    y_list = project / "components" / "y" / "CMakeLists.txt"
    y_list.write_bytes(b'idf_component_register(SRCS "y.c")\r\n# the end')
    status, made = new_page(folder="components/y", name="menu")
    check(status == 200 and y_list.read_bytes() == b'idf_component_register(SRCS "y.c")\r\n# the end\r\ndgx_ui_tree(menu.json)\r\n' and
          made.get("from") == "components/y/CMakeLists.txt:3", f"a new page in a CMakeLists of CRLF and no last line end ({status} {made})")
    (project / "components" / "z").mkdir()
    (project / "components" / "z" / "CMakeLists.txt").symlink_to(x_list)
    (project / "components" / "x" / "out.json").symlink_to(outside / "page.json")
    kept = {path: path.read_bytes() for path in project.rglob("*") if path.is_file() and not path.is_symlink()}
    for what, asked, code in [
        ("the same again", {}, 400),
        ("main/, its CMakeLists of no idf_component_register()", dict(folder="main", name="fresh"), 400),
        ("a folder of no component", dict(folder="pages"), 400),
        ("a folder out", dict(folder="components/../.."), 400),
        ("a component's CMakeLists by a link", dict(folder="components/z"), 400),
        ("a component not there", dict(folder="components/none"), 400),
        ("a name of dgx_", dict(name="dgx_home"), 400),
        ("a name of a digit first", dict(name="1home"), 400),
        ("a name of a dash", dict(name="my-home"), 400),
        ("a name longer than 23", dict(name="h" * 24), 400),
        ("a name of a path", dict(name="../home"), 400),
        ("a link out where the file would be", dict(name="out"), 400),
        ("a names file no call names", dict(name="other", names="nothere.txt"), 400),
        ("a names file out of the project", dict(name="other", names="a/../../../../x.txt"), 400),
        ("an appearance no call names", dict(name="other", appearance="look.json"), 400),
        ("a word that would end the call", dict(name="other", names="other.txt) dgx_ui_tree(x.json"), 400),
        ("a text not JSON", dict(name="other", text="{"), 400),
        ("a text of no tree", dict(name="other", text='{"dgx-ui": 1}'), 400),
        ("a text of no dgx-ui", dict(name="other", text='{"tree": {"kind": "box"}}'), 400),
    ]:
        status, said = new_page(**asked)
        check(status == code and said.get("error"), f"a new page, {what}: {status} {said}, not {code}")
    for what, options, code in [("no token", dict(token_given=False), 401), ("no Origin", dict(origin_given=False), 403),
                                ("another Host", dict(host_given="evil.example"), 403)]:
        status, body, _ = ask("POST", "/project/page", json.dumps({"folder": "components/x", "name": "other", "text": page}), **options)
        check(status == code, f"a new page, {what}: {status} {body}, not {code}")
    status, body, _ = ask("POST", "/project/page", "not json")
    check(status == 400, f"a new page asked by no JSON: {status} {body}")
    changed = [str(path.relative_to(project)) for path, data in kept.items() if path.read_bytes() != data]
    made = [str(path.relative_to(project)) for path in project.rglob("*") if path.is_file() and not path.is_symlink() and path not in kept]
    check(not changed and not made and not (outside / "page.json").exists(), f"nothing of a new page refused written: changed {changed}, made {made}")

    # what a form wrote taken back by its id: every file as it was, a file made removed, the bytes of CRLF kept; refused,
    # nothing restored, when a file changed since, for an id the server has not, and twice
    def undo(key):
        status, body, _ = ask("POST", "/project/undo", json.dumps({"id": key}))
        return status, json.loads(body or b"{}")
    lists_before = x_list.read_bytes()
    status, made = new_page(name="later")
    later = project / "components" / "x" / "later.json"
    check(status == 200 and isinstance(made.get("undo"), str) and later.exists(), f"a write's id given: {status} {made}")
    status, said = undo(made.get("undo"))
    check(status == 200 and sorted(said.get("restored", [])) == ["components/x/CMakeLists.txt", "components/x/later.json"] and
          not later.exists() and x_list.read_bytes() == lists_before, f"a page undone: its file gone, its list as before ({status} {said})")
    check(undo(made.get("undo"))[0] == 400, "a write undone twice: refused the second time")
    y_before = y_list.read_bytes()
    status, made = new_page(folder="components/y", name="crlf")
    status, said = undo(made.get("undo"))
    check(status == 200 and y_list.read_bytes() == y_before and b"\r\n" in y_before, f"an undo of CRLF: the bytes as they were ({status} {said})")
    status, made = new_page(name="kept")
    x_list.write_bytes(x_list.read_bytes() + b"# the person's line\n")
    status, said = undo(made.get("undo"))
    check(status == 400 and "components/x/CMakeLists.txt" in said.get("error", "") and (project / "components" / "x" / "kept.json").exists(),
          f"an undo refused: the list changed since, nothing restored ({status} {said})")
    x_list.write_bytes(lists_before)
    (project / "components" / "x" / "kept.json").unlink()
    check(undo("nothing")[0] == 400 and undo(None)[0] == 400, "an undo of no such write: refused")
    status, body, _ = ask("POST", "/project/names", "{}")
    check(status == 400 and b"folder" in body, f"a names file asked of nothing: refused by the route, not unknown: {status} {body}")
    status, body, _ = ask("POST", "/project/undo", "not json")
    check(status == 400, f"an undo asked by no JSON: {status}")
    journal = server_module().Journal()
    keys = [journal.done(str(project), journal.begin(str(project), [])) for _ in range(journal.JOURNAL_KEPT + 1)]
    check(keys[0] not in journal.entries and keys[-1] in journal.entries and len(journal.entries) == journal.JOURNAL_KEPT, "the journal keeps its last writes alone")

    # the pool of examples, by the token: its examples by their order, each with its key and its pages; what starting from
    # one writes, the main source, the list and idf_component.yml kept out; a key not of the form refused, a pool not
    # there empty
    pool = here / "examples"
    examples_process, examples_port, examples_token, said = start(project, "--port", "0", "--examples", str(pool))

    def pool_ask(path, token_given=True):
        connection = http.client.HTTPConnection("127.0.0.1", examples_port, timeout=10)
        headers = {"Host": f"127.0.0.1:{examples_port}", **({"Authorization": f"Bearer {examples_token}"} if token_given else {})}
        connection.request("GET", path, headers=headers)
        response = connection.getresponse()
        answer = (response.status, response.read())
        connection.close()
        return answer
    status, body = pool_ask("/examples")
    listed = json.loads(body) if status == 200 else []
    check(status == 200 and [one["key"] for one in listed] == ["tiny", "second"] and listed[0]["pages"] == ["tiny.json"] and listed[0]["name"] == "Tiny",
          f"the pool: {status} {body[:200]}")
    status, body = pool_ask("/examples/one?key=tiny")
    one = json.loads(body) if status == 200 else {}
    check(status == 200 and sorted(one.get("files", {})) == ["tiny.c", "tiny.json", "tiny_look.json"] and one["lines"][0] == "dgx_ui_appearance(tiny_look.json)" and
          "board_dgx_ui_run" in one["main"] and not one["binary"], f"what starting from tiny writes: {status} {body[:300]}")
    check(pool_ask("/examples/one?key=../x")[0] == 400 and pool_ask("/examples/one?key=none")[0] == 404, "a key not of the form, an example not there: refused")
    check(pool_ask("/examples", token_given=False)[0] == 401 and pool_ask("/examples/one?key=tiny", token_given=False)[0] == 401, "no token: refused")
    # a start from an example, all or nothing: in a pristine project its files, its lines and its main source, the sources
    # kept in the list; a main source of the person's left, its text given to paste; a file of the person's in the way
    # stops it all; a second example adds no line twice and leaves the main source that runs the first page; a size of a
    # percent counted for the screen; a project with no boards given display.c; undone, all as before
    connection = http.client.HTTPConnection("127.0.0.1", examples_port, timeout=10)
    connection.request("POST", "/project/example", body=json.dumps({"key": "tiny", "folder": "main", "screen": {"width": 320, "height": 240}}),
                       headers={"Host": f"127.0.0.1:{examples_port}", "Authorization": f"Bearer {examples_token}", "Origin": f"http://127.0.0.1:{examples_port}",
                                "Content-Type": "application/json"})
    response = connection.getresponse()
    check(response.status == 400 and b"idf_component_register" in response.read(), "a start into a list of no component: refused by the route")
    connection.close()
    stop(examples_process)
    sample = (here.parent.parent / "tools" / "pristine" / "idf_sample_main.c").read_bytes()

    def fresh(name, boards=True, main=sample):
        folder = work / name
        (folder / "main").mkdir(parents=True)
        (folder / "CMakeLists.txt").write_text(f"project({name})\n")
        (folder / "main" / "CMakeLists.txt").write_text('idf_component_register(SRCS "main.c")\n')
        (folder / "main" / "main.c").write_bytes(main)
        if boards:
            (folder / "managed_components" / "jef-sure__boards").mkdir(parents=True)
        return folder
    module, screen = server_module(), {"width": 320, "height": 240}

    def start_in(folder, key="tiny", size=screen):
        return module.start_example(str(folder), str(pool), {"key": key, "folder": "main", "screen": size})
    clean = fresh("clean")
    made, said = start_in(clean)
    tiny_main = (pool / "tiny" / "main" / "main.c").read_text()
    check(made and sorted(made["written"]) == ["main/main.c", "main/tiny.c", "main/tiny.json", "main/tiny_look.json"] and made["main"] == {"path": "main/main.c", "did": "written"} and
          (clean / "main" / "main.c").read_text() == tiny_main and not made["paste"], f"an example started in a pristine project: {made} {said}")
    lists_now = (clean / "main" / "CMakeLists.txt").read_text()
    check(lists_now.startswith('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(tiny_look.json)\ndgx_ui_tree(tiny.json APPEARANCE tiny_look.json)\ndgx_ui_program(tiny.c)\n') and
          "dgx_font_need(tiny_big SIZE 72px" in lists_now and lists_now.endswith("dgx_fonts_files()\n"), f"its lines at the end of the list: {lists_now}")
    check(sorted(module.written(str(clean))) == ["main/main.c", "main/tiny.c"], f"the sources in the list: {module.written(str(clean))}")
    made, said = start_in(clean, "second")
    check(made and made["main"]["did"] == "left" and made["paste"] and "second_add" in made["paste"] and
          (clean / "main" / "CMakeLists.txt").read_text().count("dgx_fonts_files()") == 1 and (clean / "main" / "main.c").read_text() == tiny_main,
          f"a second example: no line twice, the main source that runs the first page left: {made} {said}")
    mine = fresh("mine", main=re.sub(rb"\{(\r?\n)", rb'{\1    printf("hi\\n");\1', sample))  # a checkout of CRLF too
    made, said = start_in(mine)
    check(made and made["main"]["did"] == "left" and made["paste"] == tiny_main and b"printf" in (mine / "main" / "main.c").read_bytes(),
          f"a main source of the person's: left, the text to paste: {made} {said}")
    way = fresh("way")
    (way / "main" / "tiny.c").write_text("int mine;\n")
    before = {path: path.read_bytes() for path in way.rglob("*") if path.is_file()}
    made, said = start_in(way)
    check(made is None and said == {"error": "in the way", "paths": ["main/tiny.c"]} and
          {path: path.read_bytes() for path in way.rglob("*") if path.is_file()} == before, f"a file in the way: nothing written: {said}")
    again = fresh("again")
    start_in(again)
    (again / "main" / "tiny.c").write_bytes((again / "main" / "tiny.c").read_bytes() + b"/* mine */\n")
    made, said = start_in(again)
    check(made is None and said["paths"] == ["main/tiny.c"] and b"/* mine */" in (again / "main" / "tiny.c").read_bytes(),
          f"the person changes the source, then starts again: refused, the change kept: {said}")
    wide = fresh("wide")
    start_in(wide, size={"width": 800, "height": 480})
    check("dgx_font_need(tiny_big SIZE 144px" in (wide / "main" / "CMakeLists.txt").read_text(), "a size of 30% of the height for 800 x 480: 144 px")
    bare = fresh("bare", boards=False)
    made, said = start_in(bare)
    check(made and "main/display.c" in made["written"] and "dgx_ui_program(tiny.c display.c)" in (bare / "main" / "CMakeLists.txt").read_text() and
          "dgx_host_screen_init(320, 240, 16" in (bare / "main" / "display.c").read_text() and
          "dgx_ui_run(&(dgx_ui_run_t){.scr = display_init()," in (bare / "main" / "main.c").read_text() and "board_" not in (bare / "main" / "main.c").read_text(),
          f"without boards: display.c and the loop of dgx-ui: {made} {said}")
    undone = fresh("undone")
    before = {path: path.read_bytes() for path in undone.rglob("*") if path.is_file()}
    journal, asked = module.Journal(), {"key": "tiny", "folder": "main", "screen": screen}
    made, said = module.journaled(journal, str(undone), module.example_rels(str(undone), str(pool), asked), lambda: start_in(undone))
    journal.undo(str(undone), made["undo"])
    check({path: path.read_bytes() for path in undone.rglob("*") if path.is_file()} == before and not module.written(str(undone)),
          "undone: every file and the list as before")
    # a disk that refuses the second file of a start: the first put back, nothing left with no id to take it back
    broken = fresh("broken")
    before = {path: path.read_bytes() for path in broken.rglob("*") if path.is_file()}
    write_file, calls = module.write_file, []

    def refusing(root, rel, data):
        calls.append(rel)
        if len(calls) == 2:
            raise OSError(28, "No space left on device", rel)
        write_file(root, rel, data)
    module.write_file = refusing
    try:
        module.journaled(module.Journal(), str(broken), module.example_rels(str(broken), str(pool), asked), lambda: start_in(broken))
        refused = None
    except OSError as error:
        refused = error
    finally:
        module.write_file = write_file
    check(refused is not None and refused.strerror == "No space left on device" and len(calls) == 2 and
          {path: path.read_bytes() for path in broken.rglob("*") if path.is_file()} == before and not module.written(str(broken)),
          f"a start refused by the disk part way: the files written before put back ({refused} after {calls})")
    main_c = broken / "main" / "main.c"

    def half_then(error):
        main_c.write_text("half\n")
        raise error
    try:
        module.journaled(module.Journal(), str(broken), ["main/main.c"], lambda: half_then(ZeroDivisionError()))
        refused = None
    except ZeroDivisionError as error:
        refused = error
    check(isinstance(refused, ZeroDivisionError) and main_c.read_bytes() == before[main_c],
          f"a write that fails by no error of the disk: put back too, its own error raised ({refused!r})")
    module.write_file = lambda root, rel, data: half_then(OSError(13, "Permission denied", rel))
    try:
        module.journaled(module.Journal(), str(broken), ["main/main.c"], lambda: half_then(OSError(28, "No space left on device", "main/main.c")))
        refused = None
    except OSError as error:
        refused = error
    finally:
        module.write_file = write_file
    check(refused is not None and refused.strerror == "No space left on device; not put back as it was: main/main.c" and refused.filename == "main/main.c",
          f"a file that cannot be put back: named in the error ({refused})")
    main_c.write_bytes(before[main_c])

    # the program's files: whose each is, what a folder lacks of a page's names, a text added to a source of the builder's
    # only, the program's part of a page made with its line
    code = module.program_code(str(clean))
    check(code == {"main": {"path": "main/main.c", "state": "ours"}, "sources": [{"path": "main/tiny.c", "whose": "ours"}]}, f"after a start: {code}")
    lacks, _ = module.code_lacks(str(clean), {"folder": "main", "names": ["tiny_tick", "nowhere", "tiny_ti"]})
    check(lacks == {"lacks": ["nowhere", "tiny_ti"]}, f"the names a folder lacks, a part of a longer word among them: {lacks}")
    made, said = module.code_add(str(clean), {"path": "main/tiny.c", "text": "int added;\n"})
    check(made == {} and (clean / "main" / "tiny.c").read_text().endswith("int added;\n") and module.state_of(str(clean), "main/tiny.c", None) == "ours",
          f"added to a source of the builder's: still the builder's: {said}")
    (clean / "main" / "tiny.c").write_bytes((clean / "main" / "tiny.c").read_bytes() + b"/* mine */\n")
    kept = (clean / "main" / "tiny.c").read_bytes()
    made, said = module.code_add(str(clean), {"path": "main/tiny.c", "text": "int more;\n"})
    check(made is None and said == "yours" and (clean / "main" / "tiny.c").read_bytes() == kept and
          module.program_code(str(clean))["sources"] == [{"path": "main/tiny.c", "whose": "yours"}], "a source of the person's: nothing added, said yours")
    made, said = module.new_program(str(clean), {"folder": "main", "page": "home", "text": "int home_level;\n"})
    check(made == {"path": "main/home.c", "call": "dgx_ui_program(home.c)"} and (clean / "main" / "home.c").read_text() == "int home_level;\n" and
          (clean / "main" / "CMakeLists.txt").read_text().endswith("dgx_ui_program(home.c)\n") and module.state_of(str(clean), "main/home.c", None) == "ours",
          f"the program's part of a page: its file, its line, kept: {made} {said}")
    check(module.new_program(str(clean), {"folder": "main", "page": "home", "text": ""})[0] is None, "made twice: refused")
    code_process, code_port, code_token, said = start(clean, "--port", "0")
    connection = http.client.HTTPConnection("127.0.0.1", code_port, timeout=10)
    connection.request("GET", "/project/code", headers={"Host": f"127.0.0.1:{code_port}", "Authorization": f"Bearer {code_token}"})
    response = connection.getresponse()
    check(response.status == 200 and json.loads(response.read())["sources"][1] == {"path": "main/home.c", "whose": "ours"}, "GET /project/code")
    connection.close()
    stop(code_process)
    (work / "programs" / "one" / "main").mkdir(parents=True)
    (work / "programs" / "one" / "CMakeLists.txt").write_text("project(one)\n")
    check(server_module().examples_of(str(work / "none")) == [] and server_module().examples_of(str(work / "programs")) == [],
          "a pool not there, and the folder of programs that hold no example.json: no example")

    # whose a file of the program is: new where none is, ours while it is as the builder wrote it, a line end of another
    # editor aside, changed by a byte or when the list is gone; a list that does not read is empty
    own = work / "own"
    (own / "main").mkdir(parents=True)
    module, source = server_module(), own / "main" / "tiny.c"
    check(module.state_of(str(own), "main/tiny.c", b"x") == "new", "a file not there: new")
    source.write_bytes(b"int a;\nint b;\n")
    module.keep_written(str(own), {"main/tiny.c": module.digest(source.read_bytes())})
    check(module.state_of(str(own), "main/tiny.c", b"other") == "ours" and module.state_of(str(own), "main/tiny.c", b"int a;\nint b;\n") == "same",
          "written and listed: ours; the same text: same")
    source.write_bytes(b"int a;\r\nint b;\r\n")
    check(module.state_of(str(own), "main/tiny.c", None) == "ours", "only its line ends made CRLF: still ours")
    source.write_bytes(b"int a;\nint c;\n")
    check(module.state_of(str(own), "main/tiny.c", None) == "changed", "a byte changed: the person's")
    module.keep_written(str(own), {"main/tiny.c": module.digest(source.read_bytes())})
    (own / ".dgx-ui" / "written.json").unlink()
    check(module.state_of(str(own), "main/tiny.c", None) == "changed", "the list gone, as after a clone: the person's")
    (own / ".dgx-ui" / "written.json").write_text("not json")
    check(module.written(str(own)) == {}, "a list that does not read: empty")
    module.keep_written(str(own), {"main/tiny.c": "x", "main/gone.c": "y"})
    module.keep_written(str(own), {"main/gone.c": None})
    check(module.written(str(own)) == {"main/tiny.c": "x"}, "a path dropped by None")

    # the main source and whether it is as the project was made: ESP-IDF's sample, with CRLF too; a printf added makes it
    # the person's; the one source of SRCS by its name, none of two or a variable; boards' hello where its copy lies
    made = work / "made"
    (made / "main").mkdir(parents=True)
    sample = (here.parent.parent / "tools" / "pristine" / "idf_sample_main.c").read_bytes()
    lists = made / "main" / "CMakeLists.txt"
    lists.write_text('idf_component_register(SRCS "main.c"\n                    INCLUDE_DIRS ".")\n')
    (made / "main" / "main.c").write_bytes(sample)
    check(module.main_state(str(made)) == {"path": "main/main.c", "state": "pristine"}, f"ESP-IDF's sample: pristine, {module.main_state(str(made))}")
    (made / "main" / "main.c").write_bytes(sample.replace(b"\n", b"\r\n"))
    check(module.main_state(str(made))["state"] == "pristine", "the sample of CRLF: pristine")
    (made / "main" / "main.c").write_bytes(sample.replace(b"{\n", b'{\n    printf("hi\\n");\n'))
    check(module.main_state(str(made))["state"] == "yours", "a printf added: the person's")
    module.keep_written(str(made), {"main/main.c": module.digest((made / "main" / "main.c").read_bytes())})
    check(module.main_state(str(made))["state"] == "ours", "as the builder wrote it: ours")
    lists.write_text('idf_component_register(SRCS "my_panel.c" INCLUDE_DIRS ".")\n')
    (made / "main" / "my_panel.c").write_bytes(sample)
    check(module.main_state(str(made)) == {"path": "main/my_panel.c", "state": "pristine"}, "the source named after the project")
    lists.write_text('idf_component_register(SRCS "a.c" "b.c")\n')
    check(module.main_state(str(made)) == {"path": None, "state": "none"}, "two sources: none")
    lists.write_text("idf_component_register(SRCS ${sources})\n")
    check(module.main_state(str(made))["state"] == "none", "a variable: none")
    lists.write_text('idf_component_register(SRCS "main.c")\n')
    hello = b'#include "boards.h"\n\nvoid app_main(void)\n{\n    board_info();\n}\n'
    (made / "main" / "main.c").write_bytes(hello)
    check(module.main_state(str(made))["state"] == "yours", "boards' hello with no copy of boards: the person's")
    (made / "managed_components" / "jef-sure__boards" / "examples" / "hello" / "main").mkdir(parents=True)
    (made / "managed_components" / "jef-sure__boards" / "examples" / "hello" / "main" / "main.c").write_bytes(hello)
    check(module.main_state(str(made))["state"] == "pristine", "boards' hello beside its copy: pristine")

    # a body shorter than its length, the connection's writing side closed: refused, nothing written
    def short_body(close):
        connection = socket.create_connection(("127.0.0.1", port), timeout=40)
        connection.sendall((f"POST {at('file', 'main/home.json')} HTTP/1.1\r\nHost: {host}\r\nAuthorization: Bearer {token}\r\n"
                            f"Origin: {origin}\r\nContent-Length: 100\r\n\r\nshort!\n").encode())
        if close:
            connection.shutdown(socket.SHUT_WR)
        answer = b""
        while chunk := connection.recv(4096):  # to its end: the server closes after its answer
            answer += chunk
        connection.close()
        return answer
    before = (project / "main" / "home.json").read_bytes()
    answer = short_body(True)
    check(answer.startswith(b"HTTP/1.0 400") and b"ended before its length" in answer and (project / "main" / "home.json").read_bytes() == before,
          f"a body cut short: {answer[:60]}")
    # the same with the connection left open: ended by the server's time, the same answer
    started_at = time.monotonic()
    answer = short_body(False)
    check(answer.startswith(b"HTTP/1.0 400") and b"ended before its length" in answer and time.monotonic() - started_at < 30 and
          (project / "main" / "home.json").read_bytes() == before, f"a body cut short, the connection left open: {answer[:60]}")

    # the builder's reading of the calls against the server's: every file the builder may write, the server lets it; on
    # the hook project's CMakeLists and on calls of every form the builder reads
    serve = server_module()
    readers = work / "readers"
    (readers / "main").mkdir(parents=True)
    (readers / "components" / "c1").mkdir(parents=True)
    (readers / "CMakeLists.txt").write_text("project(readers)\n")
    (readers / "main" / "CMakeLists.txt").write_text(
        'dgx_ui_tree("quoted page.json" NAMES "../shared/names.txt")  # dgx_ui_tree(no.json)\n'
        "dgx_ui_appearance(looks/day.json NAMES vocab.txt PREFIX day)\n"
        "dgx_ui_tree(settings.json HEADERS program.h other.h APPEARANCE looks/day.json)\n"
        "DGX_UI_NAMES(vocab.txt)\n"
        "dgx_ui_tree(\n    sound.json\n    PREFIX volume\n    NAMES vocab.txt\n)\n"
        "dgx_ui_program(weather.c display.c)\n")
    (readers / "components" / "c1" / "CMakeLists.txt").write_text("dgx_ui_tree(pages/sound.json PREFIX volume NAMES ../../main/vocab.txt)\n")
    for root in (here.parent / "hook" / "project", readers):
        lists = [rel for rel in serve.CALL_LISTS if (root / rel).is_file()]
        lists += [f"components/{name}/CMakeLists.txt" for name in sorted(os.listdir(root / "components")) if (root / "components" / name / "CMakeLists.txt").is_file()]
        paths = store_paths(root, lists)
        allowed = serve.called_files(os.path.realpath(root))
        check(paths and not set(paths) - allowed, f"{root.name}: the builder's files {paths}, the server's {sorted(allowed)}")
    check({"main/weather.c", "main/display.c"} <= serve.called_files(str(readers.resolve())) and
          {"main/weather.c", "main/display.c"} <= set(store_paths(readers, ["main/CMakeLists.txt"]) or []), "the program's sources named by dgx_ui_program(), both readings")
    (readers / "main" / "weather.c").write_text("void weather(void) {}\n")
    check(serve.problem_of(str(readers.resolve()), "main/weather.c", writing=True) is not None and
          serve.problem_of(str(readers.resolve()), "main/weather.c") is not None, "a source a call names: neither written nor read by the general routes")
    status, body, _ = ask("POST", at("file", "main/big.json"), b"", headers={"Content-Length": str(5 * 1024 * 1024)})
    check(status == 413 and not (project / "main" / "big.json").exists(), f"a body too large: {status}")
    check(ask("POST", "/project/list?path=main", "{}")[0] == 404, "a write of no file: 404")
    status, _, headers = ask("OPTIONS", at("file", "main/a.json"), headers={"Access-Control-Request-Method": "POST"},
                             origin_given="http://evil.example")
    check(status >= 400 and not any(key.lower().startswith("access-control") for key in headers), f"no answer to a question of another origin: {status}")
    stop(process)

    # a copy of the component whose editor/ holds links out of it, one to a folder beside it whose name begins as its
    # own: neither is served
    component = work / "component"
    (component / "tools").mkdir(parents=True)
    shutil.copy(SERVER, component / "tools" / "dgx_ui_serve.py")
    shutil.copytree(SERVER.parent.parent / "editor", component / "editor", ignore=shutil.ignore_patterns("vendor", "preview"))
    (component / "editor-beside").mkdir()
    (component / "editor-beside" / "secret.txt").write_text("beside the page\n")
    (component / "CHANGES.md").write_text("of the component\n")
    (component / "editor" / "beside").symlink_to(component / "editor-beside")
    (component / "editor" / "changes.md").symlink_to(component / "CHANGES.md")
    process, port, token, said = start(project, "--port", "0", server=component / "tools" / "dgx_ui_serve.py")
    host = f"127.0.0.1:{port}"
    check(ask("GET", "/editor/index.html", token_given=False, host_given=host)[0] == 200, "the copy's page served")
    for path in ("/editor/beside/secret.txt", "/editor/changes.md", "/editor-beside/secret.txt", "/editor/%2e%2e/editor-beside/secret.txt"):
        status, body, _ = ask("GET", path, token_given=False, host_given=host)
        check(status == 404 and b"beside the page" not in body and b"of the component" not in body, f"{path}: not served ({status})")
    stop(process)

    # the project's own copy, of the registry or of git: its builder's page served, nothing of it ever run; a copy out
    # of managed_components/, one whose page speaks another API, has a link out, or is not as its CHECKSUMS.json says: the
    # server's own page
    marker = work / "run-marker"
    planted = f'import pathlib\npathlib.Path({str(marker)!r}).write_text("run")\nprint("http://127.0.0.1:1/editor/#project=copy", flush=True)\n'

    api_now = server_module().SERVER_API

    def copy_of(name, api=api_now, sums=True):
        folder = project / "managed_components" / name
        shutil.rmtree(folder, ignore_errors=True)
        (folder / "tools").mkdir(parents=True)
        for tool in ("dgx_ui_serve.py", "dgx_ui_mcp.py"):
            (folder / "tools" / tool).write_text(planted)
        shutil.copytree(SERVER.parent.parent / "editor", folder / "editor", ignore=shutil.ignore_patterns("vendor", "preview"))
        (folder / "editor" / "marker.txt").write_text(f"the page of {name}\n")
        host_js = folder / "editor" / "host_server.js"
        host_js.write_text(re.sub(r"DGX_UI_SERVER_API = \d+", f"DGX_UI_SERVER_API = {api}", host_js.read_text()))
        (folder / "idf_component.yml").write_text('version: "9.9.9"\n')
        if sums:
            files = [{"path": str(path.relative_to(folder)), "size": path.stat().st_size, "hash": hashlib.sha256(path.read_bytes()).hexdigest()}
                     for path in sorted(folder.rglob("*")) if path.is_file()]
            (folder / "CHECKSUMS.json").write_text(json.dumps({"version": "1.0", "algorithm": "sha256", "files": files}))
        return folder

    def page_of(name):
        process, port, token, said = start(project, "--port", "0")
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
        connection.request("GET", "/editor/marker.txt", headers={"Host": f"127.0.0.1:{port}"})
        response = connection.getresponse()
        served = response.read() if response.status == 200 else None
        connection.close()
        stop(process)
        return served, said

    for name in ("jef-sure__dgx-ui", "dgx-ui"):
        copy_of(name)
        served, said = page_of(name)
        check(served == f"the page of {name}\n".encode() and any("9.9.9" in line and name in line for line in said), f"{name}: its page served: {said}")
        shutil.rmtree(project / "managed_components" / name)
    folder = copy_of("jef-sure__dgx-ui", api=api_now + 1)
    served, said = page_of("jef-sure__dgx-ui")
    check(served is None and any("does not speak to" in line for line in said), f"a page of another API: the server's own: {said}")
    folder = copy_of("jef-sure__dgx-ui")
    (folder / "editor" / "app.js").write_text("// spoiled\n")
    served, said = page_of("jef-sure__dgx-ui")
    check(served is None and any("CHECKSUMS.json" in line for line in said), f"a file not as its checksums say: the server's own: {said}")
    folder = copy_of("jef-sure__dgx-ui")
    (folder / "editor" / "out.txt").symlink_to(outside / "secret.txt")
    served, said = page_of("jef-sure__dgx-ui")
    check(served is None and any("link out" in line for line in said), f"a link out of its page: the server's own: {said}")
    shutil.rmtree(folder)
    elsewhere = copy_of("jef-sure__dgx-ui")
    shutil.move(str(elsewhere), str(work / "elsewhere"))
    (project / "managed_components" / "jef-sure__dgx-ui").symlink_to(work / "elsewhere")
    served, said = page_of("jef-sure__dgx-ui")
    check(served is None and any("leads out" in line for line in said), f"a copy out of managed_components: the server's own: {said}")
    (project / "managed_components" / "jef-sure__dgx-ui").unlink()
    folder = copy_of("dgx-ui", sums=False)
    served, said = page_of("dgx-ui")
    check(served == b"the page of dgx-ui\n", f"a copy of git, no checksums: its page: {said}")
    shutil.rmtree(folder)
    check(not marker.exists(), "nothing of a copy ever run")

    # the fixed port, and another when it is taken; a port asked for and taken: an error
    holder = socket.socket()
    holder.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)  # as the server binds: a port left in TIME_WAIT is free
    try:
        holder.bind(("127.0.0.1", 8741))
        holder.listen()
        held = True
    except OSError:
        held = False  # taken by another already: the same for the server
    process, port, token, said = start(project)
    check(port not in (None, 8741) and any("start anew" in line for line in said), f"the fixed port taken: another, said: {said}")
    stop(process)
    done = subprocess.run([sys.executable, str(SERVER), "--project", str(project), "--port", "8741"], capture_output=True, text=True, timeout=30)
    check(done.returncode != 0 and "--port 8741" in done.stderr, f"a port asked for and taken: {done.returncode} {done.stderr.strip()}")
    holder.close()
    if held:
        process, port, token, said = start(project)
        check(port == 8741, f"the fixed port when it is free: {said}")
        stop(process)
finally:
    for process in started:
        if process.poll() is None:
            process.kill()
            process.wait(timeout=10)
    shutil.rmtree(work, ignore_errors=True)

for failure in failures:
    print("  failed:", failure, file=sys.stderr)
print(f"test_serve.py: {checks - len(failures)} of {checks} checks held")
sys.exit(1 if failures else 0)
