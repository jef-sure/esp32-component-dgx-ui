#!/usr/bin/env python3
"""
build_cyd.py <work dir> <dgx-ui dir>: the two examples of dgx-ui that are not of the pool built for the CYD, in an
ESP-IDF shell. hello, its display set up by hand, is copied into the work dir with dgx-ui of the tree given and built
for an ESP32; controls, which takes dgx-ui from the tree it lies in and keeps the files of its boards, is built in
place, boards from the registry by its own line. Each prints ok or the end of its log; the run ends with 0 when both
built. The examples of the pool are built by test_built.py --board cyd_s028r.
"""
import pathlib
import shutil
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "examples"))
from test_built import IDF_PY, component_copy  # noqa: E402

BOARD = "cyd_s028r"


def run(command, where):
    """A command run in a folder: (code, the end of what it said)."""
    done = subprocess.run(command, cwd=where, capture_output=True, text=True, timeout=1800)
    return done.returncode, (done.stdout + done.stderr)[-3000:]


def hello(work, ui):
    """hello copied, its dgx-ui the tree's, built for an ESP32."""
    project = pathlib.Path(work) / "hello"
    shutil.rmtree(project, ignore_errors=True)
    shutil.copytree(ui / "examples" / "hello", project, ignore=shutil.ignore_patterns("build", "managed_components", "sdkconfig", "dependencies.lock*"))
    copy = component_copy(work, ui, "jef-sure__dgx-ui")
    (project / "main" / "idf_component.yml").write_text(
        f"dependencies:\n  jef-sure/dgx-ui:\n    version: \"*\"\n    override_path: \"{copy.resolve()}\"\n")
    return run([*IDF_PY, "-B", "build", "set-target", "esp32", "build"], project)


def controls(ui):
    """controls built in place for the CYD, whose board files it keeps: boards fetched by that build."""
    project = ui / "examples" / "controls"
    return run([*IDF_PY, "-B", f"build/{BOARD}", "-D", f"SDKCONFIG=sdkconfig.{BOARD}", "-D", f"BOARD={BOARD}", "build"], project)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    work, ui = sys.argv[1], pathlib.Path(sys.argv[2]).resolve()
    pathlib.Path(work).mkdir(parents=True, exist_ok=True)
    failed = 0
    for name, (code, said) in (("hello", hello(work, ui)), ("controls", controls(ui))):
        print(f"{name}: {'ok' if code == 0 else 'the build ended with ' + str(code)}")
        if code:
            failed += 1
            print(said, file=sys.stderr)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
