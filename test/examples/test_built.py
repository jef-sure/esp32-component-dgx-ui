#!/usr/bin/env python3
"""
test_built.py <work dir> <dgx-ui dir> <boards dir> [<key> ...]: each example of examples/ (those named, else every one
with an example.json) built for the computer showing the CYD and run, in an ESP-IDF shell.

The example is copied into the work dir, its components taken from the folders given (dgx-ui and boards by
override_path), the board chosen by boards' board_select.py host --as cyd_s028r, the program built and run with no
window (SDL_VIDEODRIVER=offscreen), the example's script.txt of touches when it has one, for QUIT_MS, its glass written
as <key>.ppm. It passes when the build and the run end with 0, the log has no line of an error of ESP-IDF ("E ("),
the picture is not of one colour, and the log holds every line of the example's expect.txt when it has one.
"""
import os
import pathlib
import shutil
import subprocess
import sys

BOARD = "cyd_s028r"
# idf.py by the Python of ESP-IDF, as the shell its activate script set up names them; else as found on the PATH
IDF_PY = ([os.path.join(os.environ["IDF_PYTHON_ENV_PATH"], "bin", "python"), os.path.join(os.environ["IDF_PATH"], "tools", "idf.py")]
          if os.environ.get("IDF_PYTHON_ENV_PATH") and os.environ.get("IDF_PATH") else ["idf.py"])
QUIT_MS = 4000


def component_copy(work, folder, name):
    """A copy of a component under the name the component manager knows it by, as its folder must be named: its tests,
    examples, documents and what was built left out. Made once in the work dir."""
    copy = pathlib.Path(work) / "components" / name
    if not copy.is_dir():
        shutil.copytree(folder, copy, ignore=shutil.ignore_patterns(".git", "build", "build-*", "build_*", "managed_components", "test", "examples", "docs",
                                                                     "node_modules", "dist", "*.ppm"))
    return copy


def copy_example(source, work, ui, boards):
    """The example copied into the work dir, its components the folders given: the project's folder."""
    ui, boards = component_copy(work, ui, "jef-sure__dgx-ui"), component_copy(work, boards, "jef-sure__boards")
    project = pathlib.Path(work) / source.name
    shutil.rmtree(project, ignore_errors=True)
    shutil.copytree(source, project, ignore=shutil.ignore_patterns("build", "managed_components", "sdkconfig", "sdkconfig.*", "dependencies.lock*",
                                                                   "CMakePresets.json", ".boards"))
    for kept in source.glob("sdkconfig.defaults*"):
        shutil.copy(kept, project / kept.name)
    (project / "main" / "idf_component.yml").write_text(
        "dependencies:\n  idf:\n    version: \">=5.5\"\n"
        f"  jef-sure/boards:\n    version: \"*\"\n    override_path: \"{pathlib.Path(boards).resolve()}\"\n"
        f"  jef-sure/dgx-ui:\n    version: \"*\"\n    override_path: \"{pathlib.Path(ui).resolve()}\"\n")
    return project


def build_and_run(project, boards, quit_ms=QUIT_MS, script=None):
    """The project built for the computer showing the board and run: (code, log, ppm path or None)."""
    log = []
    chose = subprocess.run([sys.executable, str(pathlib.Path(boards) / "tools" / "board_select.py"), "host", "--as", BOARD, str(project)],
                           capture_output=True, text=True, timeout=300)
    log.append(chose.stdout + chose.stderr)
    if chose.returncode:
        return chose.returncode, "\n".join(log), None
    host = f"host_{BOARD}"
    built = subprocess.run([*IDF_PY, "-C", str(project), "-B", str(project / "build" / host), "-D", f"SDKCONFIG={project / ('sdkconfig.' + host)}",
                            "-D", f"BOARD={host}", "build"], capture_output=True, text=True, timeout=1800)
    log.append(built.stdout[-4000:] + built.stderr[-4000:])
    if built.returncode:
        return built.returncode, "\n".join(log), None
    elf = next((project / "build" / host).glob("*.elf"), None)
    shot = project / f"{project.name}.ppm"
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", DGX_HOST_QUIT_MS=str(quit_ms), DGX_HOST_SHOT=str(shot))
    if script:
        env["DGX_HOST_SCRIPT"] = str(script)
    ran = subprocess.run([str(elf)], capture_output=True, text=True, timeout=quit_ms / 1000 + 60, env=env, cwd=project)
    log.append(ran.stdout + ran.stderr)
    return ran.returncode, "\n".join(log), shot if shot.exists() else None


def one_colour(ppm):
    """Whether a picture of PPM is of one colour."""
    data = ppm.read_bytes()
    parts, at = [], 0
    while len(parts) < 4:  # P6, width, height, the most
        while data[at:at + 1].isspace():
            at += 1
        if data[at:at + 1] == b"#":
            at = data.index(b"\n", at)
            continue
        end = at
        while not data[end:end + 1].isspace():
            end += 1
        parts.append(data[at:end])
        at = end
    pixels = data[at + 1:]
    return len({pixels[k:k + 3] for k in range(0, len(pixels), 3)}) <= 1


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    work, ui, boards = sys.argv[1], pathlib.Path(sys.argv[2]), sys.argv[3]
    pool = ui / "examples"
    keys = sys.argv[4:] or sorted(folder.name for folder in pool.iterdir() if (folder / "example.json").is_file())
    failures = []
    for key in keys:
        source = pool / key
        if not (source / "example.json").is_file():
            failures.append(f"{key}: no such example")
            continue
        project = copy_example(source, work, ui, boards)
        script = project / "script.txt"
        code, log, shot = build_and_run(project, boards, script=script if script.is_file() else None)
        expected = (source / "expect.txt").read_text().splitlines() if (source / "expect.txt").is_file() else []
        problems = [what for what, held in (("the run ended with " + str(code), code == 0), ("an error in the log", not any(line.startswith("E (") for line in log.splitlines())),
                                             ("no picture", shot is not None), ("a picture of one colour", shot is None or not one_colour(shot)))
                    if not held] + [f"not in the log: {line}" for line in expected if line and line not in log]
        print(f"{key}: {'ok' if not problems else '; '.join(problems)}")
        if problems:
            failures.append(key)
            print(log[-3000:], file=sys.stderr)
    print(f"test_built.py: {len(keys) - len(failures)} of {len(keys)} examples built and run")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
