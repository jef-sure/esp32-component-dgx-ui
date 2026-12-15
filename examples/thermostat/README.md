# Thermostat

An example of the pool of dgx-ui's builder: a ring scale of the temperature wanted, the room's temperature inside it,
and buttons + and - beside it. One page, `main/thermostat.json`, on its appearance `main/thermostat_look.json`; the
program's part is `main/thermostat.c`: two numbers in tenths of a degree, `wanted` and `room`, the switch's `heat`, and
two functions, `wanted_step` for + and - and `room_tick`, which writes every second, the first time at the start, the
room's temperature, the temperature wanted and what the heating does. The display and the touch are the board's, by jef-sure/boards.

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
- The ring is a widget of the program's own kind, `own`, of the library's look `ring`, its value `wanted` within 10
  and 30 degrees. The labels inside it are its children; its pad, 27 % of its width, keeps them inside the circle.
- `+` and `-` are buttons of `"repeat"`: a finger held on one steps half a degree again and again, and stops at the
  end of the range.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
