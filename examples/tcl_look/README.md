# Tcl: an appearance of its own

The second of three examples of a program in Tcl: the script of [tcl_hello](../tcl_hello), `main/app.tcl`, on an
appearance of its own, `main/look.json`: light colours, a green accent, and the room's temperature in the font `big`,
larger. The script names looks and styles by their names, `dial`, `accent`, `mid`; the appearance says how each one
looks, and the builder of pages edits it, the page "pages" of the editor of boards.

```sh
compote project create-from-example -p my_thermostat jef-sure/dgx-ui:tcl_look
cd my_thermostat
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/tcl_look.elf
```

- `main/CMakeLists.txt` names the appearance, `dgx_ui_tcl_program(app.tcl LOOK look.json)`, and the size of the font
  `big`: the lines `dgx_ui_texts()` and `dgx_font_need()` the builder writes when a font is made larger. A font of the
  appearance with no line of its own is made at 16pt, `text`, `small`, `mid` and `large` at the sizes of the appearance
  dgx-ui brings.
- Next: [tcl_page](../tcl_page), a page drawn in the builder with its logic in Tcl.
