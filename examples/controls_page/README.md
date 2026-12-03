# Controls

An example of the pool of dgx-ui's builder: a switch, a slider, a stepper of - and + and a choice of three, each telling
the program what the finger did. One page, `main/controls_page.json`, on its appearance `main/controls_page_look.json`;
the program's part is `main/controls_page.c`: the values `light`, `brightness` and `mode` the controls write, and four
functions, `light_changed`, `brightness_changed`, `timer_step` and `mode_chosen`, each writing what it was told into the
line at the bottom. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_controls jef-sure/dgx-ui:controls_page
cd my_controls
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/controls_page.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.
With `DGX_HOST_SCRIPT=script.txt` before it, the program on the computer is given the touches of `script.txt`, with
no one at it.

- The three choices are radio buttons of one place, `mode`, drawn by the look `choice`: as buttons, the chosen one in
  the colour `accent`.
- `-` and `+` are buttons of `"repeat"`: a finger held on one steps the timer again and again, within 1 to 120 minutes.
  Their `"ctx"`, -1 and 1, is the step `timer_step` is given.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
