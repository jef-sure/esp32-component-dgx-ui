#!/usr/bin/env python3
"""
test_built.py [--pictures <dir>] <work dir> <dgx-ui dir> <boards dir> [<key> ...]: each example of examples/ (those
named, else every one with an example.json) built for the computer showing the CYD and run, in an ESP-IDF shell. With
--pictures, the picture of each that passes is written there as example-<key>.png, the documents' picture of it: of
Weather the one with a sensor.

The example is copied into the work dir, its components taken from the folders given (dgx-ui and boards by
override_path), the board chosen by boards' board_select.py host --as cyd_s028r, the program built and run with no
window (SDL_VIDEODRIVER=offscreen), the example's script.txt of touches when it has one, for QUIT_MS or until 1.5 s
after the script's last step, its glass written as <key>.ppm. It passes when the build and the run end with 0, the log has no line of an error of ESP-IDF ("E ("),
the picture is not of one colour, and the log holds every line of the example's expect.txt when it has one.

An example of RESTARTS is run again after it, in the same build, as the board started again with no touch: the flash
boards keeps in the build directory between runs is the one the run before left, and after the last restart the same
flash made read-only, which NVS cannot take. A pixel of the picture after each run is held to a colour of the
example's appearance.

An example of CUTS is run again with the first steps of its script alone, and a pixel of that picture and one of the
whole run's held to colours of its appearance: where the whole run comes back to the picture it began with, the cut
one shows that the way went somewhere.

Weather reads sensors by two calls, board_sensor_find() and board_sensor_read(). While the boards given has not the
second (from 0.2.6 it has a board_sensor_find() of its own, by role, and no read), its copy is built with the stand-in
board_sensor.c beside this file, its two calls under names of their own, and the line says so. It is run on a
board with no sensor, then on one with an SCD40 (BOARD_SENSOR_STANDIN=scd40): the two pictures differ.

An example that asks for jef-sure/board-setup takes it from the folder BOARD_SETUP names, copied as dgx-ui and boards
are; with none, from the registry by the example's own line; one that asks for jef-sure/dgx-tcl-extra, from the
folder TCL_EXTRA names in the same way. DGX, when the folder DGX names it, is taken from there, as
a release of DGX not yet in the registry is tried; else the registry's, by dgx-ui's line.

The boards dir may be "registry": boards comes from the ESP Component Registry by the example's own line, as a reader
gets it, the project configured once to fetch it before its board_select.py chooses the board.

With --board <board> each example is built for that board itself, a chip's, and not run: it passes when the build ends
with 0.
"""
import json
import os
import pathlib
import shutil
import struct
import subprocess
import sys
import zlib

BOARD = "cyd_s028r"
# idf.py by the Python of ESP-IDF, as the shell its activate script set up names them; else as found on the PATH
IDF_PY = ([os.path.join(os.environ["IDF_PYTHON_ENV_PATH"], "bin", "python"), os.path.join(os.environ["IDF_PATH"], "tools", "idf.py")]
          if os.environ.get("IDF_PYTHON_ENV_PATH") and os.environ.get("IDF_PATH") else ["idf.py"])
QUIT_MS = 4000
# (a point of the screen lying down, the colour it shows after the first run, after a start again, after a start on a
# flash that cannot be written): Settings keeps the switch Key clicks turned on by its script, the knob then at the right
# and the track in accent; on a flash it cannot have it starts with its first value, off, the knob in ink at the left
RESTARTS = {"settings": ((230, 156), ("accent", "accent", "ink"))}
# (the steps of the script kept, a point of the screen lying down, its colour after them, its colour after the whole
# script): Menu after the tile Light and the switch Ceiling shows that page, the edge of the knob of the switch off in
# ink; after < it is back on the six tiles, the point on the face of the tile Climate
CUTS = {"menu": (4, (228, 72), "ink", "fill")}
# examples that show time passing, run longer: the ms of their run
RUN_MS = {"dashboard": 25000, "weather": 5000}
# examples that read sensors of the board, run without one and with one
SENSORS = {"weather"}
# what ESP-IDF itself logs of a flash file it cannot open for writing
READ_ONLY_FLASH = ("linux_spiflash: Failed to open SPI FLASH emulation file", "partition: load_partitions returned")


def component_copy(work, folder, name):
    """A copy of a component under the name the component manager knows it by, as its folder must be named: its tests,
    examples, documents and what was built left out. Made once in the work dir."""
    copy = pathlib.Path(work) / "components" / name
    if not copy.is_dir():
        files = shutil.ignore_patterns("*.ppm")
        folders = shutil.ignore_patterns(".git", "build", "build-*", "build_*", "managed_components", "test", "examples", "docs", "node_modules", "dist")

        def left_out(where, names):
            """What a build left and what a program needs not: folders by their names (DGX's src/tcl/build_all.c is a
            source, not a build), files by theirs."""
            return files(where, names) | {name for name in folders(where, names) if os.path.isdir(os.path.join(where, name))}

        shutil.copytree(folder, copy, ignore=left_out)
    return copy


def copy_example(source, work, ui, boards):
    """The example copied into the work dir, its components the folders given, boards the registry's when boards is
    "registry": the project's folder."""
    ui = component_copy(work, ui, "jef-sure__dgx-ui")
    boards = None if boards == "registry" else component_copy(work, boards, "jef-sure__boards")
    project = pathlib.Path(work) / source.name
    shutil.rmtree(project, ignore_errors=True)
    shutil.copytree(source, project, ignore=shutil.ignore_patterns("build", "managed_components", "sdkconfig", "sdkconfig.*", "dependencies.lock*",
                                                                   "CMakePresets.json", ".boards"))
    for kept in source.glob("sdkconfig.defaults*"):
        shutil.copy(kept, project / kept.name)
    # board-setup, when the example asks for it: the folder of BOARD_SETUP, else the registry's by its line
    asked = (source / "main" / "idf_component.yml").read_text()
    setup = ""
    if "jef-sure/board-setup" in asked:
        if os.environ.get("BOARD_SETUP"):
            folder = component_copy(work, os.environ["BOARD_SETUP"], "jef-sure__board-setup")
            setup = f"  jef-sure/board-setup:\n    version: \"*\"\n    override_path: \"{folder.resolve()}\"\n"
        else:
            setup = next(line for line in asked.splitlines() if "jef-sure/board-setup" in line) + "\n"
    # DGX Tcl Extra likewise: the folder of TCL_EXTRA, else the registry's
    if "jef-sure/dgx-tcl-extra" in asked:
        if os.environ.get("TCL_EXTRA"):
            folder = component_copy(work, os.environ["TCL_EXTRA"], "jef-sure__dgx-tcl-extra")
            setup += f"  jef-sure/dgx-tcl-extra:\n    version: \"*\"\n    override_path: \"{folder.resolve()}\"\n"
        else:
            setup += next(line for line in asked.splitlines() if "jef-sure/dgx-tcl-extra" in line) + "\n"
    boards_line = (next(line for line in asked.splitlines() if "jef-sure/boards" in line) + "\n" if boards is None else
                   f"  jef-sure/boards:\n    version: \"*\"\n    override_path: \"{pathlib.Path(boards).resolve()}\"\n")
    # DGX, when DGX names a folder: that copy, as a release of DGX not yet in the registry is tried; else dgx-ui's line
    dgx = (f"  jef-sure/dgx:\n    version: \"*\"\n    override_path: \"{component_copy(work, os.environ['DGX'], 'jef-sure__dgx').resolve()}\"\n"
           if os.environ.get("DGX") else "")
    (project / "main" / "idf_component.yml").write_text(
        "dependencies:\n  idf:\n    version: \">=5.5\"\n" + boards_line +
        f"  jef-sure/dgx-ui:\n    version: \"*\"\n    override_path: \"{pathlib.Path(ui).resolve()}\"\n" + setup + dgx)
    return project


def run(project, quit_ms=QUIT_MS, script=None, shot_name=None, more=None):
    """The program built for the computer run with no window, more in its environment: (code, log, ppm path or None)."""
    elf = next((project / "build" / f"host_{BOARD}").glob("*.elf"), None)
    shot = project / (shot_name or f"{project.name}.ppm")
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", DGX_HOST_QUIT_MS=str(quit_ms), DGX_HOST_SHOT=str(shot), **(more or {}))
    if script:
        env["DGX_HOST_SCRIPT"] = str(script)
    ran = subprocess.run([str(elf)], capture_output=True, text=True, timeout=quit_ms / 1000 + 60, env=env, cwd=project)
    return ran.returncode, ran.stdout + ran.stderr, shot if shot.exists() else None


def boards_of(project, boards):
    """The folder of boards the project builds with: the one given, or, for "registry", the copy the component manager
    fetched into the project, configured once with no board to fetch it. (folder or None, log)"""
    if boards != "registry":
        return pathlib.Path(boards), ""
    if (project / "managed_components" / "jef-sure__boards").is_dir():
        return project / "managed_components" / "jef-sure__boards", ""
    fetched = subprocess.run([*IDF_PY, "-C", str(project), "-B", str(project / "build" / "fetch"), "reconfigure"], capture_output=True, text=True,
                             timeout=1800)
    folder = project / "managed_components" / "jef-sure__boards"
    return (folder if fetched.returncode == 0 and folder.is_dir() else None), fetched.stdout[-3000:] + fetched.stderr[-3000:]


def build_for(project, boards, board):
    """The project built for a board itself, not run: (code, log)."""
    folder, said = boards_of(project, boards)
    if folder is None:
        return 1, said + "\nboards not fetched"
    chose = subprocess.run([sys.executable, str(folder / "tools" / "board_select.py"), board, str(project)], capture_output=True, text=True, timeout=300)
    if chose.returncode:
        return chose.returncode, chose.stdout + chose.stderr
    built = subprocess.run([*IDF_PY, "-C", str(project), "-B", str(project / "build" / board), "-D", f"SDKCONFIG={project / ('sdkconfig.' + board)}",
                            "-D", f"BOARD={board}", "build"], capture_output=True, text=True, timeout=1800)
    return built.returncode, built.stdout[-4000:] + built.stderr[-4000:]


def build_and_run(project, boards, quit_ms=QUIT_MS, script=None):
    """The project built for the computer showing the board and run: (code, log, ppm path or None)."""
    log = []
    boards, said = boards_of(project, boards)
    log.append(said)
    if boards is None:
        return 1, "\n".join(log) + "\nboards not fetched", None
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
    code, said, shot = run(project, quit_ms, script)
    log.append(said)
    return code, "\n".join(log), shot


def script_ms(script):
    """How long a run with the script lasts: QUIT_MS, or 1.5 s after its last step when that is later."""
    steps = [int(line.split()[0]) for line in script.read_text().splitlines() if line.strip() and not line.lstrip().startswith("#")]
    return max([QUIT_MS] + [last + 1500 for last in steps[-1:]])


def pixels_of(ppm):
    """A picture of PPM: (width, the bytes of its pixels, three a pixel)."""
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
    return int(parts[1]), data[at + 1:]


def write_png(ppm, png):
    """A picture of PPM written as a PNG of 8 bits a colour, with no library but Python's."""
    width, pixels = pixels_of(ppm)
    height = len(pixels) // (3 * width)
    rows = b"".join(b"\0" + pixels[3 * width * row:3 * width * (row + 1)] for row in range(height))
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    png.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
                    chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def one_colour(ppm):
    """Whether a picture of PPM is of one colour."""
    _, pixels = pixels_of(ppm)
    return len({pixels[k:k + 3] for k in range(0, len(pixels), 3)}) <= 1


def shows(ppm, point, colour):
    """Whether a point of a picture of PPM is of a colour "#rrggbb", within what 16 bits a pixel keep of it."""
    width, pixels = pixels_of(ppm)
    at = 3 * (point[1] * width + point[0])
    return all(abs(pixels[at + k] - int(colour[1 + 2 * k:3 + 2 * k], 16)) <= 12 for k in range(3))


def sensors_stood_in(project, boards):
    """Whether the copy of an example that reads sensors was given the stand-in, as the boards given has not the calls."""
    folder, _ = boards_of(project, boards)
    if folder is None or "board_sensor_read" in (folder / "include" / "boards.h").read_text():
        return False
    here = pathlib.Path(__file__).resolve().parent
    for name in ("board_sensor.h", "board_sensor.c"):
        shutil.copy(here / name, project / "main" / name)
    with open(project / "main" / "CMakeLists.txt", "a") as lines:
        lines.write("target_sources(${COMPONENT_LIB} PRIVATE board_sensor.c)\n"
                    "target_compile_options(${COMPONENT_LIB} PRIVATE -include ${CMAKE_CURRENT_LIST_DIR}/board_sensor.h)\n")
    return True


def with_a_sensor(project, key):
    """The problems of an example of SENSORS run again on a board with an SCD40: its picture is not the first's."""
    code, log, shot = run(project, RUN_MS.get(key, QUIT_MS), shot_name=f"{key}-scd40.ppm", more={"BOARD_SENSOR_STANDIN": "scd40"})
    errors = [line for line in log.splitlines() if line.startswith("E (")]
    return [f"with an SCD40: {what}" for what, held in (("the run ended with " + str(code), code == 0), ("an error in the log", not errors),
                                                        ("the picture the same as with none", shot is not None and shot.read_bytes() != (project / f"{key}.ppm").read_bytes()))
            if not held]


def cut(source, project, key, script):
    """The problems of an example of CUTS: the whole run's picture, then a run of the first steps of its script."""
    steps, point, after_cut, after_all = CUTS[key]
    colours = json.loads(next((source / "main").glob("*_look.json")).read_text())["colors"]
    problems = [] if shows(project / f"{key}.ppm", point, colours[after_all]) else [f"the whole script: {point} not {after_all}"]
    lines = [line for line in script.read_text().splitlines() if line.strip() and not line.lstrip().startswith("#")]
    part = project / "script-cut.txt"
    part.write_text("\n".join(lines[:steps]) + "\n")
    code, log, shot = run(project, script_ms(part), part, f"{key}-cut.ppm")
    errors = [line for line in log.splitlines() if line.startswith("E (")]
    return problems + [f"the cut script: {what}" for what, held in (("the run ended with " + str(code), code == 0), ("an error in the log", not errors),
                                                                    (f"{point} not {after_cut}", shot is not None and shows(shot, point, colours[after_cut]))) if not held]


def restarts(source, project, key):
    """The problems of an example of RESTARTS: its first picture, then two starts again, the last on its flash read-only."""
    point, names = RESTARTS[key]
    colours = json.loads(next((source / "main").glob("*_look.json")).read_text())["colors"]
    flash = project / "build" / f"host_{BOARD}" / "flash.bin"
    problems = [] if shows(project / f"{key}.ppm", point, colours[names[0]]) else [f"the first run: {point} not {names[0]}"]
    for again, name in enumerate(names[1:], 1):
        read_only = again == len(names) - 1
        if read_only:
            flash.chmod(0o444)
        try:
            code, log, shot = run(project, shot_name=f"{key}-{again}.ppm")
        finally:
            flash.chmod(0o644)
        errors = [line for line in log.splitlines() if line.startswith("E (") and not (read_only and any(said in line for said in READ_ONLY_FLASH))]
        problems += [f"start {again + 1}: {what}" for what, held in (("the run ended with " + str(code), code == 0), ("an error in the log", not errors),
                                                                     (f"{point} not {name}", shot is not None and shows(shot, point, colours[name]))) if not held]
    return problems


def main():
    args, pictures, board = sys.argv[1:], None, None
    while args[:1] in (["--pictures"], ["--board"]) and len(args) > 1:
        if args[0] == "--pictures":
            pictures = pathlib.Path(args[1])
        else:
            board = args[1]
        args = args[2:]
    if len(args) < 3:
        sys.exit(__doc__)
    work, ui, boards = args[0], pathlib.Path(args[1]), args[2]
    pool = ui / "examples"
    keys = args[3:] or sorted(folder.name for folder in pool.iterdir() if (folder / "example.json").is_file())
    failures = []
    for key in keys:
        source = pool / key
        if not (source / "example.json").is_file():
            failures.append(f"{key}: no such example")
            continue
        project = copy_example(source, work, ui, boards)
        if key in SENSORS and sensors_stood_in(project, boards):
            print(f"{key}: built with a stand-in for boards' sensors")
        if board:
            code, log = build_for(project, boards, board)
            print(f"{key}: {'ok' if code == 0 else 'the build ended with ' + str(code)} for {board}")
            if code:
                failures.append(key)
                print(log[-3000:], file=sys.stderr)
            continue
        script = project / "script.txt"
        code, log, shot = build_and_run(project, boards, script_ms(script) if script.is_file() else RUN_MS.get(key, QUIT_MS), script if script.is_file() else None)
        expected = (source / "expect.txt").read_text().splitlines() if (source / "expect.txt").is_file() else []
        problems = [what for what, held in (("the run ended with " + str(code), code == 0), ("an error in the log", not any(line.startswith("E (") for line in log.splitlines())),
                                             ("no picture", shot is not None), ("a picture of one colour", shot is None or not one_colour(shot)))
                    if not held] + [f"not in the log: {line}" for line in expected if line and line not in log]
        if not problems and key in RESTARTS:
            problems = restarts(source, project, key)
        if not problems and key in CUTS:
            problems = cut(source, project, key, script)
        if not problems and key in SENSORS:
            problems = with_a_sensor(project, key)
        if not problems and pictures:
            pictures.mkdir(parents=True, exist_ok=True)
            write_png(project / (f"{key}-scd40.ppm" if key in SENSORS else f"{key}.ppm"), pictures / f"example-{key}.png")
        print(f"{key}: {'ok' if not problems else '; '.join(problems)}")
        if problems:
            failures.append(key)
            print(log[-3000:], file=sys.stderr)
    print(f"test_built.py: {len(keys) - len(failures)} of {len(keys)} examples built" + (f" for {board}" if board else " and run"))
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
