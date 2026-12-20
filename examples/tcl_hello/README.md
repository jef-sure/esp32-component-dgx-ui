# Tcl: a thermostat

The first of three examples of a program in Tcl. The whole program is one script, `main/app.tcl`: a dial of the
temperature wanted, the room's temperature inside it, under it what the heating does and the switch Heat. It is the
thermostat of [Pages in Tcl](../../docs/en/tk.md), on the appearance dgx-ui brings, `looks/default_look.json`: its
colours, the styles `text`, `centre`, `small`, `mid` and `large`, and the looks `dial`, `accent`, `switch`, `button`,
`slider` and the rest. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_thermostat jef-sure/dgx-ui:tcl_hello
cd my_thermostat
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/tcl_hello.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.

- `main/app.tcl` is the file to edit. A misspelt command or option stops the build at its line.
- `main/CMakeLists.txt` is two lines: `dgx_ui_tcl_program(app.tcl)` compiles the script, makes the appearance and
  the fonts, and names them to `main/main.c`, whose one line `#include "dgx_ui_tcl_main.h"` is the program's
  `app_main()`. Neither needs a change.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine, with the letters of the script's lines:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- Next: [tcl_look](../tcl_look), the same script on colours and styles of its own.
