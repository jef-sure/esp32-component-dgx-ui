# Thermostat

An example of the pool of dgx-ui's builder: a dial of the temperature wanted, the room's temperature inside it, its
buttons - and + in the gap of its ring, and under it what the heating does and the switch Heat. One page,
`main/thermostat.json`, on its appearance `main/thermostat_look.json`; the program's part is `main/thermostat.c`: two
numbers in tenths of a degree, `wanted` and `room`, the switch's `heat`, and two functions, `wanted_changed`, told when
the dial moved, and `room_tick`, which writes every second, the first time at the start, the room's temperature, the
temperature wanted and what the heating does. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_thermostat jef-sure/dgx-ui:thermostat
cd my_thermostat
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/thermostat.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.
With `DGX_HOST_SCRIPT=script.txt` before it, the program on the computer is given the touches of `script.txt`, with
no one at it.

- `room` is yours to set, from a sensor or from the net: `room_tick` shows it as it is.
- The dial is a widget of the program's own kind, `own`, of the library's look `ring_dial`, its value `wanted` within
  10 and 30 degrees in steps of half a degree. A finger on the ring sets the value by its angle and moves it as it is
  dragged; - and + step it, again and again while held. The labels inside it are its children, laid within the ring's
  inner circle, each row as wide as the circle at its height.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
