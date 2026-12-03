# Settings

An example of the pool of dgx-ui's builder: rows of settings under a title, which scroll under a finger, with values
kept in flash, so they stay after a restart. One page, `main/settings.json`, on its appearance
`main/settings_look.json`; the program's part is `main/settings.c`: the five values the rows show and two functions,
`settings_started`, which reads them from flash before the page is first drawn, and `setting_changed`, which keeps one
there when the finger changed it. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_settings jef-sure/dgx-ui:settings
cd my_settings
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/settings.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.
With `DGX_HOST_SCRIPT=script.txt` before it, the program on the computer is given the touches of `script.txt`, with
no one at it.

- The values are kept by NVS, in its namespace `settings`. On the computer boards keeps the flash in the build
  directory, `flash.bin`, between runs; removing the file erases it.
- With no NVS, a flash of no partition for it or one that cannot be written, the page comes up with the first values
  and works; nothing is kept.
- `settings_started` is the field `.started` of `main.c`: it runs after the page is added and before its first paint.
- A dropdown opens its list when it is clicked: `setting_changed` calls `dgx_ui_dropdown_open()`.
- A comment at each value in `settings.c` says where a program would act on it.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
