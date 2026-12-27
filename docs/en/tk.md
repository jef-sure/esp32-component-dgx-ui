# Pages in Tcl

[По-русски](../ru/tk.md)

A page of dgx-ui can be written as a script of Tcl, in the words Tk uses for its widgets: `row`, `column`, `label`,
`button`, `checkbutton`, `scale`, `radiobutton`, `progressbar`, `toplevel`. The interpreter is DGX's: the script is
compiled when the firmware is built, a misspelt command or option stops the build at its line, and the module runs
from flash in the loop of dgx-ui. The whole program in C is then one call.

This page shows a thermostat written so, then each command, how a widget's value reaches the script and back, a second
page opened over the first, a page of the builder taken up by a script, and what it costs. The language itself, what
of Tcl 8.6 is there and what is not, is told by DGX in
[Tcl scripts](https://github.com/jef-sure/esp32-component-dgx/blob/main/docs/tcl-en.md).

## A thermostat

![The thermostat: a dial of the temperature wanted with the room's inside it, under it Heating and the switch Heat](../images/tcl-thermostat.png)

A dial of the temperature wanted, the finger turns it and its - and + step it; inside it the room's temperature; under
it what the heating does and the switch Heat. `main/thermostat.tcl`:

```tcl
set wanted 220   ;# tenths of a degree: the dial shows it, the finger and its - and + set it
set room 215     ;# the room's, from a sensor or from the net
set heat 1       ;# the switch Heat

# "21.5°" of tenths of a degree
proc degrees {tenths} {
    format "%s%d.%d°" [expr {$tenths < 0 ? "-" : ""}] [expr {abs($tenths) / 10}] [expr {abs($tenths) % 10}]
}

# what the heating does
proc heating {} {
    global room wanted heat
    expr {!$heat ? "Off" : $room < $wanted ? "Heating" : "Idle"}
}

# the dial moved: its value the last word
proc wanted_changed {value} {
    .wanted configure -text [degrees $value]
    .state configure -text [heating]
}

column -pad 12 -gap 8 {
    scale -look dial -variable wanted -from 100 -to 300 -resolution 5 -command wanted_changed -column -rest -pad 6 {
        box -rest
        label -style small -text Room
        label .room -style mid -text [degrees $room]
        label -style small -text wanted
        label .wanted -look wanted -style centre -text [degrees $wanted]
        box -rest
    }
    row -gap 4 -height 40 {
        label .state -style text -text [heating] -rest -stretch
        label -text Heat -width 44 -stretch
        checkbutton -variable heat -width 72 -height 40
    }
}

# every second: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
```

The script runs once from its first line. What it makes before its first pause is the page: here the column and all
in it, up to `after next 1000` in the loop at the end. From then on the loop of dgx-ui draws the page, takes the touch,
and runs the script a step at a time between its passes: the `while` wakes every second and writes two labels, and
`wanted_changed` runs whenever the finger moves the dial.

`-look dial`, `-style small` and the rest name looks and styles of the page's appearance,
[`thermostat_look.json`](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.0/examples/thermostat/main/thermostat_look.json)
of the example thermostat, a page made in the builder that is laid the same.

## Build it

The quickest start is the example [tcl_hello](../../examples/tcl_hello), a whole project whose one file to edit is
`main/app.tcl`, the thermostat above:

```sh
compote project create-from-example -p my_thermostat jef-sure/dgx-ui:tcl_hello
```

Its `main/main.c` is one line, `#include "dgx_ui_tcl_main.h"`, and its `main/CMakeLists.txt` two:

```cmake
idf_component_register(SRCS "main.c")
dgx_ui_tcl_program(app.tcl)
```

`dgx_ui_tcl_program(<script> [LOOK <appearance>] [PAGE <page>...])`:

- compiles the script against the commands of DGX and of dgx-ui: `scale -lok dial` stops the build with the file and
  the line;
- makes the appearance LOOK names, or else the one dgx-ui brings, `looks/default_look.json`: dark colours, the
  styles `text`, `centre`, `small`, `mid` and `large`, and the looks `accent`, `dim`, `card`, `button`, `choice`,
  `dropdown`, `switch`, `slider`, `dial`, `level` and `chart`;
- makes the fonts the appearance's styles name, with the letters of the script's lines and of its pages: DejaVu Sans
  of 4 bits, `text` at 16pt, `small` 13pt, `mid` 26pt, `large` 40pt, any other 16pt. A font with a line
  `dgx_font_need()` of its own in the CMakeLists, as the builder writes one, is made by that line;
- declares the scale of points, `dgx_fonts_scale(FIT 320 240 FRACTION)`, and the fonts as files, when the CMakeLists
  declares neither;
- names the appearance and the module to `main.c`. Its `app_main()` runs the loop of dgx-ui on the display and the
  touch of the board by jef-sure/boards, or, in a project without boards, on the screen `display_init()` of the
  program's gives.

The example's `sdkconfig.defaults` holds the three lines below; without `CONFIG_DGX_ENABLE_TCL=y` the build stops at
`dgx_ui_tcl_program()` and says so. The series goes on with [tcl_look](../../examples/tcl_look), the same script on an
appearance of its own, and [tcl_page](../../examples/tcl_page), a page drawn in the builder with its logic in Tcl.
A larger program is [tcl_aircon](../../examples/tcl_aircon), a panel that runs an air conditioner of the brand TCL by a
UART:

![The panel of an air conditioner: a dial at 22° in blue, over it the room's temperature; at the right the tiles Mode, Preset, Fan and Swing with their icons](../images/example-tcl_aircon.png)

### By hand

A program that does more in C before the loop writes its `app_main()` itself. dgx-ui builds its commands of Tcl only
when DGX's interpreter is on. In `sdkconfig.defaults`:

```
CONFIG_DGX_ENABLE_TCL=y
CONFIG_FREERTOS_HZ=1000
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

The loop of dgx-ui runs in `app_main`, and the scripts in it: a page drawn takes up to 3.4 KB of its stack, of the
3.5 KB ESP-IDF gives by default. `main/CMakeLists.txt`:

```cmake
idf_component_register(SRCS "main.c")
dgx_fonts_scale(FIT 320 240 FRACTION)  # the page in points of a frame of 320 x 240, as large as the display lets it
dgx_ui_appearance(thermostat_look.json)
dgx_tcl_need(thermostat.tcl)           # the script compiled into dgx_asset_thermostat
dgx_font_need(thermostat_mid SIZE 26pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "-0123456789.°")
dgx_font_need(text SIZE 16pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-+")
dgx_font_need(small SIZE 13pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")
dgx_fonts_files()
```

`dgx_tcl_need()` compiles the script against the commands of DGX and of dgx-ui: `scale -lok dial` stops the build
with the file and the line. A page in Tcl has no file of JSON for `dgx_ui_texts()` to read its texts from, so the
fonts name their letters. `main/main.c`, with the display and the touch of the board by
[jef-sure/boards](https://github.com/jef-sure/esp32-component-boards):

```c
#include "boards_dgx_ui.h"
#include "dgx_assets.h"      /* dgx_asset_thermostat: thermostat.tcl, compiled when the program is built */
#include "dgx_fonts.h"       /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */
#include "thermostat_look.h" /* made from thermostat_look.json: thermostat_look_appearance */

void app_main(void)
{
    /* the loop of dgx-ui on the display of the board, with its touch: it makes the interpreter, runs the script, and
       the widgets the script makes at its first step are the page */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance  = &thermostat_look_appearance,
                                     .unit16      = DGX_FONTS_SCALE16,
                                     .module      = dgx_asset_thermostat,
                                     .module_size = dgx_asset_thermostat_size});
}
```

With `module` and no `page`, [`dgx_ui_run()`](api.md#dgx_ui_runh) makes the interpreter itself in 16 KB of the common
heap (`module_kb` asks for more), adds the commands of dgx-ui to it, loads the module and starts it, and frees it all
when the loop ends. A module that cannot be loaded, or makes no page, is told in the log, and nothing runs.

The program runs on the computer too, in a window with the display of the board: choose the board `host` by boards'
`board_select.py`, as the [examples](../../examples/README.md) say.

## The commands

| Command | Tk's | What it makes |
| ------- | ---- | ------------- |
| `row`, `column` | `frame` with `pack -side left` or `top` | a box that lays its children in a row or in a column; they are made in its body, its last word |
| `box` | `frame` | a box of no direction; `-row` or `-column` makes it lay its children so |
| `label` | `label` | a text, `-text` |
| `button` | `button` | a button: `-text`, `-image` (a picture of the program's table), `-command` run at each click, `-repeat` to run it again and again while it is held |
| `checkbutton` | `checkbutton` | a switch: its `-variable` 0 or 1 |
| `scale` | `scale` | a slider: its `-variable` from `-from` to `-to` (0 to 100) in steps of `-resolution`, fractions too (below); with a `-look` that works itself, `ring_dial`, a dial, which holds widgets in its body |
| `radiobutton` | `radiobutton` | one of a group that shares a `-variable`: its `-value`, `-text` |
| `progressbar` | `ttk::progressbar` | a value shown and never moved by the finger: its `-variable` from `-from` to `-to`, a bar, or a ring by `-look`, which holds widgets in its body |
| `chart` | none | a chart of the script's values with axes and a legend: `-count`, `-series`, `-mode`; `push`, `values` and `clear` (below) |
| `toplevel` | `toplevel` | a page of its own, not shown till `wm deiconify` |
| `destroy` | `destroy` | a widget and everything in it taken away, their paths too |
| `winfo screenwidth`, `winfo screenheight` | the same | the size of the screen, by which a script chooses its page for a screen that lies or stands: `winfo screenwidth .`. In points, as `-width` is, where Tk tells pixels |
| `winfo screenmmwidth`, `winfo screenmmheight` | the same | the size of the screen in millimetres; 0 when the program has not told it |
| `winfo pointerx`, `winfo pointery` | the same | where the finger is, in points from the corner of the screen; -1 while no finger is on it, so in the `-command` of a button too, which runs when the finger is up |
| `winfo exists` | the same | 1 when a widget of the path is there, 0 when there is none or it was destroyed |
| `winfo width`, `winfo height`, `winfo x`, `winfo y` | the same | the size of a widget, and its place in the box it is in, in points. The page is laid after the script's first step: till then the size is 1 and the place 0 |
| `winfo ismapped`, `winfo viewable` | the same | whether a widget itself is not hidden, a `toplevel` whether it is open; whether it is seen: the boxes it is in are not hidden and its `toplevel` is open |
| `page` | | a page of JSON of the builder, loaded as dgx-ui loads one |

The numbers of `scale` and `progressbar` may be fractions, as in Tk:

```tcl
set wanted 21.5
set room 23.47
scale .dial -look dial -variable wanted -from 16 -to 31 -resolution 0.5
progressbar -look ring -variable room -from 16 -to 31
```

The finger moves the dial by half a degree, and `wanted` is then 22.0, a fraction, or a whole number when `-from` and
`-resolution` are whole. A value the script writes between two steps is shown at the nearest one, and the variable stays
as it was written. A scale has at most 32767 steps; more is an error, which says so. `progressbar` has no steps: it shows
23.47 where it is, and its range may be as large as a float holds. The bands of colour of a look are given in the units of
the variable.

A dial or a ring may show a second variable as a dot on the ring, `-mark`: the temperature in the room beside the one
asked for.

![A dial set to 22 degrees with a light dot on the rest of its ring, at 23.5: the temperature in the room](../images/dial-mark.png)

```tcl
set wanted 22
set room ""
scale .dial -look dial -variable wanted -mark room -from 16 -to 31 -width 80 -height 80
set room 23.5
```

The dot stands on the scale of `-from` and `-to` where the number is, fractions too, and at the nearer end when it is
outside. While the variable holds no number, as before the first reading of the sensor, there is no dot. The finger
never moves it. Its colour and its size are `"mark"` and `"mark_size"` of the look. A slider and a bar have no ring to
show it on, and `-mark` is an error there.

Every command that makes a widget takes:

| Option | Meaning |
| ------ | ------- |
| `-width`, `-height` | the size, in points of the page or in percent of the box, `58%` |
| `-rest` | the widget takes what is left of its box along the box's direction, shared with the others of `-rest` |
| `-stretch` | it takes the whole box across |
| `-hidden`, `-disabled` | not shown; shown and not worked by the finger |
| `-style`, `-look` | a style and a look of the appearance, by their names |
| `-in` | the box it goes into, by its path, in place of the box whose body runs |
| `-id` | the widget of that `"id"` of a page loaded by `page` taken up, in place of making one |

A box takes `-pad`, the room around its children, `-gap`, the room between them, and a column `-scroll`, when it may
be taller than its box and is moved by the finger.

## Paths, values and callbacks

A widget the script speaks to later has a path, its first word, `.room`. The path is then a command of it:

| Subcommand | Of | What it does |
| ---------- | -- | ------------ |
| `configure` | every widget | writes options, those it was made with: `.room configure -text 22.0°` |
| `cget -text` | `label` | its text |
| `invoke` | `button` | runs its `-command`, as a click |
| `get`, `set` | `scale` | its value |
| `select` | `radiobutton` | chooses it |

A widget's `-variable` is a global variable of the script, an integer. The script writes it, and the widget shows it
at the next pass; the finger writes it, and the widget's `-command` runs. Several widgets may show one variable: the
radios of a group do. A `-command` of `button`, `checkbutton` and `radiobutton` is a script; that of `scale` is a
command and its first words, to which the value is added as the last word, as Tk does:
`-command wanted_changed` calls `wanted_changed 225`.

Time is the script's own: `after 900` pauses only the script that calls it, `after next 1000` keeps a step of a second
from its last deadline, and the loop of dgx-ui sleeps till the nearest of a widget's moment and a script's.

## A second page

![The menu: six tiles in two rows, Clock, Light, Climate, Music, Timer, Settings](../images/example-menu.png)

`toplevel` makes a page of its own; its body makes its widgets, and it is not shown till `wm deiconify` opens it over
the page under it. `wm withdraw` closes it, as the key back does. A procedure makes a composite of several widgets:

```tcl
set ceiling 1         ;# the switch Ceiling, 0 or 1
set ceiling_level 70  ;# the slider, 0 to 100 in steps of 5

toplevel .light {
    column {
        row -look bar -height 40 {
            button -look back -style title -text < -width 48 -height 40 -command {wm withdraw .light}
            label -style title -text Light -rest -stretch
        }
        column -rest -pad 12 -gap 6 {
            row -height 40 {
                label -text Ceiling -rest -stretch
                checkbutton -variable ceiling -width 80 -height 40
            }
            scale -variable ceiling_level -to 100 -resolution 5 -width 100% -height 32
        }
    }
}

# a tile: its picture, a button that runs command, over its name
proc tile {name image {command {}}} {
    column -rest -gap 2 {
        button -look tile -image $image -rest -stretch -command $command
        label -style centre -text $name
    }
}

column -pad 8 -gap 8 {
    row -rest -gap 8 {
        tile Clock clock
        tile Light light {wm deiconify .light}
        tile Climate climate
    }
    row -rest -gap 8 {
        tile Music music
        tile Timer timer
        tile Settings settings
    }
}
```

The pictures `-image` names are the program's: a table of names and pictures, given by `pictures` and
`picture_count` of `dgx_ui_run_t`.

## A chart

Tk has no chart; dgx-ui has one, and in Tcl it is the command `chart`. The script gives its series and pushes their
values; the chart keeps them itself, `-count` places in each series. This is the graph of the Dashboard example, the
power of the last minute:

```tcl
chart .graph -rest -count 60 -mode sweep -series {{-name Power -kind line -area 1 -decimals 1}}

while 1 {
    after next 1000
    .graph push [list [expr {$watts / 100}]]   ;# tenths of a kW, written as 1.8 by -decimals 1
}
```

Each series is a list of options: `-name`, its name in the legend; `-kind`, `line`, `curve` or `bars`; `-area 1`, the
area under a line filled; `-right 1`, the scale on the right; `-hidden 1`; `-decimals` and `-unit`, how the labels of
its scale are written. Up to four series; `push` takes a list of a value for each, `{}` where one has none. `-mode
shift` puts the newest at the right and moves the others left; `-mode sweep` writes from the left and round again,
leaving the place after the newest empty, and only the columns about the new value are drawn. `-step 6` draws a line
of the grid and a mark of the bottom axis at every sixth place; `-from` and `-to` fix the left scale, which is found
from the values otherwise. `clear` empties them all.

`values` gives one series all its places at once: the number of the series, from 0, and `-count` values from the left,
a list with `{}` where there is none, or a vector, the array of numbers of the Tcl of DGX. A float loses its fraction:

```tcl
set wave [vector new float 60]
vector for $wave x {50.0 + 40.0 * sin($x / 5.0)}
.graph values 0 $wave
```

The colours, the axes, the legend and the font are the look's, `chart` of the appearance:

```json
"chart": {"draw": "chart", "params": {"paper": null, "field": "paper", "grid": "fill", "axis": "border", "ink": "dim",
                                      "color1": "accent", "color2": "ink", "color3": "dim", "color4": "border",
                                      "axes": ["left", "bottom"], "legend": "none", "width": 2, "area": 72, "soft": true,
                                      "font": "small"}}
```

On a display behind a bus, SPI or QSPI, a chart that changes is drawn in memory first, with no flicker, when the
`sdkconfig.defaults` of the program has the virtual screens of DGX, about 60 KB of flash on an ESP32:

```
CONFIG_DGX_ENABLE_VSCREEN=y
```

## A page of the builder in a script

The builder of pages writes a page as JSON. A script can load it as it is and work its widgets, the same as those it
makes itself: `dgx_ui_tcl_page()` of CMake makes of the page a procedure of Tcl named as its file, which loads it and
takes up each widget of an `"id"` by a path of that id. A value of the page is then a variable of that name, a handler
of the page the procedure of that name, given the value as its last word:

```cmake
dgx_ui_tcl_page(thermostat.json APPEARANCE thermostat_look.json)
dgx_tcl_need(${thermostat_tcl_page} code.tcl)  # dgx_asset_thermostat: the procedure first, then the script
```

```tcl
set wanted 220
proc wanted_changed {value} {
    .wanted_text configure -text [degrees $value]
}
thermostat                                     ;# the page loaded, its widgets of ids taken up: .wanted_text, .room
.wanted_text configure -text [degrees $wanted]
```

So the look of a page is drawn in the builder, and its logic is written in Tcl in place of C. The calls
`page` and `-id` that the procedure makes are in [the API](api.md#dgx_ui_tclh).

`dgx_ui_tcl_program()` does the two lines above by one word, `PAGE`, as the example
[tcl_page](../../examples/tcl_page) does: `dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json)`. The builder
reads that line: its tab Page lists what the page names and the script lacks, a procedure for each handler and a
variable for each value, and Add what is missing writes them empty before the line that loads the page, never changing
what the script has. A new page of the builder goes into the same line as one more `PAGE`; the appearance dgx-ui
brings becomes the program's own, to be edited, by Make it this program's on the tab Appearance.

A chart of the page is left to the script, as only the script knows how many places its values have; the procedure
says so in a comment. After the procedure, the script takes it up and pushes its values:

```tcl
dashboard                                      ;# the page of the Dashboard example loaded
chart .graph -id graph -count 60 -mode sweep   ;# its chart, the page's series, sixty places
.graph push [list 18]
```

## A program with its own interpreter

A program that keeps an interpreter of its own, with commands of its own in C, gives it to the loop by `tcl` in place
of `module`: it begins the commands of dgx-ui in it by `dgx_ui_tcl_begin()` with no tree and no appearance, which the
loop gives, and sets its configuration's `queue` to `dgx_ui_tcl_queue()` before `dgx_tcl_init()`, so that an event of
a pin wakes the loop at once. The calls are in [the API](api.md#dgx_ui_tclh).

## What it costs

- A program without `CONFIG_DGX_ENABLE_TCL` carries nothing of it. With it, the firmware keeps only the commands its
  scripts call.
- Each widget a script makes lives in memory of its own, taken by `malloc()` when the script makes it and freed when
  it is destroyed or the loop ends; a page of JSON loaded by `page`, till the loop ends.
- The script runs 1000 steps at each turn of the loop, `DGX_UI_RUN_TCL_STEPS`, and up to 100000 at its first, which
  makes the page.

## What differs from Tk

- There is no `pack` and no `grid`: a widget goes into the box whose body makes it, or the one `-in` names, and the
  box lays it by `-width`, `-height`, `-rest` and `-stretch`.
- A `-variable` holds an integer. A temperature is kept in tenths, as above, and written as text by the script.
- Colours, fonts and the way a widget is drawn are not options of the widget: they are the appearance's, named by
  `-style` and `-look`.
- There is no `bind`, no `canvas` and no `entry`; a widget of the program's own kind is made in C.
