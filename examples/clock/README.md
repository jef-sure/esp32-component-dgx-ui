# Clock

An example of the pool of dgx-ui's builder: the time in large digits, the date under it, and a bar that fills with the
seconds of the minute. One page, `main/clock.json`, on its appearance `main/clock_look.json`; the program's part is
`main/clock.c`, one function, `clock_tick`, which the label of the time is told every second, and the value `seconds`.
The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_clock jef-sure/dgx-ui:clock
cd my_clock
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/clock.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.

- The time is the system's, which counts from 00:00 until SNTP or a clock chip sets it: the first thing to change.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
