# The checks of the examples of the pool

The examples of `examples/` are whole projects. Two checks hold every one of them:

- `make -C test/host run-test_example_pages`: the page and the appearance of each, loaded by the preview at
  320 x 240, 480 x 320 and 800 x 480, every widget of an area and inside the screen.
- `python3 test/examples/test_built.py <work dir> <dgx-ui dir> <boards dir> [<key> ...]`, in an ESP-IDF shell: each
  built for the computer showing the CYD, its components the folders given, and run with no window, by its
  `script.txt` of touches when it has one; the run ends with 0, the log has no error, the picture is not of one colour.
  Settings is started twice more in the same build with no touch, as a board restarted: the switch its script turned
  on is on again, and on its flash made read-only it starts with its first values. Menu is run again with the first
  two touches of its script alone, which leave it on its second page. Weather is built with `board_sensor.c` beside
  this file in place of boards' sensor calls while the boards given has them not, and run on a board with no sensor
  and then with an SCD40 (`BOARD_SENSOR_STANDIN=scd40`). An example that asks for jef-sure/board-setup, Clock from
  the network, takes it from the folder `BOARD_SETUP` names, else from the registry. With `registry` in place of the
  boards dir, boards comes from the registry as a reader gets it; with `--board <board>` each example is built for that
  board itself and not run, as CI builds them for the CYD (`.github/workflows/check.yml`).

## The probe

`python3 test/examples/test_probe.py <work dir> <dgx-ui dir> <boards dir>`, in an ESP-IDF shell, builds `probe/` and
runs it with its touches. It answers five questions of what the examples lean on, under `board_dgx_ui_run()` of
boards, which runs `dgx_ui_run()`:

| Question | The answer | What the examples do |
| --- | --- | --- |
| **shown:** is the root's `on_event` told `DGX_UI_EVENT_SHOWN` before the first tick? | no | a start of the program's goes into `.started` of its `main.c`, one field more |
| **page:** does the action `page`, with a tree of the contexts' table, open a second page? | yes | a second page is a tree of its own, its root told `DGX_UI_EVENT_SHOWN` |
| **tile:** is an `own` told `DGX_UI_EVENT_ACTIVATED` by a touch on a label inside it? | no | a tile is a button of a picture, with its label under it |
| **bands:** does `dgx_ui_run()` draw a page by the bands of DGX, its field `drawing`? | yes | |
| **refused:** does it run nothing on a screen the bands cannot draw, one of 1 bit? | yes | |

The first three answered on 2026-12-03 with dgx-ui 0.1.15 and boards 0.2.5, the last two on 2026-12-29 with DGX 0.13.5.

A header of the program given to `dgx_ui_names(x_names.txt HEADERS ...)` is not named `x_names.h`: that is the name of
the header the call makes, which the made `.c` includes first.
