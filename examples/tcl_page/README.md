# Tcl: a page of the builder

The third of three examples of a program in Tcl: the page of the thermostat drawn in the builder of pages,
`main/app.json`, on its appearance `main/look.json`, and its logic in `main/app.tcl`. The line
`dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json)` makes the page a procedure of Tcl, `app`, compiled before
the script; the script calls it, and each widget of an id is then a widget of the script: `.room`, `.wanted_text`,
`.state`. A value the page names, `wanted` and `heat`, is the script's variable of that name; its handler,
`wanted_changed`, the script's procedure, given the value as its last word.

```sh
compote project create-from-example -p my_thermostat jef-sure/dgx-ui:tcl_page
cd my_thermostat
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/tcl_page.elf
```

- The builder edits the page and its appearance: the page "pages" of the editor of boards. On the tab Page it lists
  what the page names and the script lacks, a procedure for each handler and a variable for each value, and adds
  them empty before the line `app` by Add what is missing; nothing the script has is changed.
- A page drawn anew in the builder, New page, goes into the same line as one more `PAGE`.
- With `DGX_HOST_SCRIPT=script.txt` before it, the program on the computer is given the touches of `script.txt`: the
  dial's + held, the temperature wanted climbs to 30.0.
