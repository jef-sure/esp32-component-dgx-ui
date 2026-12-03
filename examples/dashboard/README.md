# Dashboard

An example of the pool of dgx-ui's builder: four numbers of the program at a glance, the power with a graph of its
last minutes, the voltage, the current and the energy of today each with a level bar. One page, `main/dashboard.json`,
on its appearance `main/dashboard_look.json`; the program's part is `main/dashboard.c`: `dashboard_tick`, which the
page's root is told every second, and `trace`, a look of the program's own that draws the graph a column at a time.
The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_dashboard jef-sure/dgx-ui:dashboard
cd my_dashboard
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/dashboard.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.

- The numbers are a slow wave made up in `dashboard_tick`: a comment marks the three lines where a program puts its
  own, read from a meter.
- The graph is a widget of the program's own kind, `own`, whose look `trace` is defined in `dashboard.c`: the page names
  it, and the made header declares it. Its value is how many columns it has; at every new one the look writes that
  column alone, and when the graph is full it begins again.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards. It draws the
  graph as a stand-in, as it has not the program's look.
