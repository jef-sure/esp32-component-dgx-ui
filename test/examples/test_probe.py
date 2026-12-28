#!/usr/bin/env python3
"""
test_probe.py <work dir> <dgx-ui dir> <boards dir>: the probe of what the examples lean on, built for the computer
showing the CYD and run with its touches, in an ESP-IDF shell. It prints a line for each question, yes or no:

    shown: is the root's on_event told DGX_UI_EVENT_SHOWN under dgx_ui_run() before the first tick?
    page:  does the action page, with a tree of the contexts' table, open a second page under dgx_ui_run()?
    tile:  is an own widget told DGX_UI_EVENT_ACTIVATED by a touch on the label inside it?
    bands: does dgx_ui_run() draw a page by the bands of DGX, its field drawing?
    refused: does it run nothing on a screen the bands cannot draw?

The answers and the way each example takes are in README.md beside it.
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from test_built import build_and_run, copy_example  # noqa: E402


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    work, ui, boards = sys.argv[1:]
    project = copy_example(pathlib.Path(__file__).resolve().parent / "probe", work, ui, boards)
    code, log, _ = build_and_run(project, boards, quit_ms=4000, script=project / "script.txt")
    if code:
        print(log[-4000:], file=sys.stderr)
        sys.exit(f"test_probe.py: the probe did not build or run: {code}")
    for question in ("shown", "page", "tile", "bands", "refused"):
        said = next((line for line in log.splitlines() if line.startswith(question + ":")), f"{question}: no")
        print(said)
    sys.exit(0)


if __name__ == "__main__":
    main()
