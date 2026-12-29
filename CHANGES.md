# Changes

## 0.2.1 - 2026-12-29

- `dgx_ui_set_look()`: a widget drawn by another look while the program runs, as `configure -look` does in Tcl. The header
  of an appearance made C names its looks, `<prefix>_look_<name>`.
- The example thermostat cools as well as heats: orange while it heats, blue while it cools, grey while it does nothing;
  its switch Heat is now On.
- The example Bands: a page in constant motion, drawn in memory and sent by the bands of DGX, `dgx_bands.h`, with a switch
  that turns to straight drawing and back.
- `dgx_ui_run()` draws by the bands of DGX: `.drawing = &dgx_ui_drawing_bands`. A loop of the program's own calls
  `dgx_ui_paint_bands()`, `dgx_ui_bands.h`. `CONFIG_DGX_UI_RUN_BANDS` tells other components the field is there.
- A text of one line that changes tells `dgx_ui_paint_changes()`, and so the bands of DGX, only the place of its letters,
  before and after, not its whole field.
- `winfo` of Tcl, as Tk has it, in points where Tk tells pixels: `screenwidth` and `screenheight`, by which a script
  chooses its page for a screen that lies or stands, `screenmmwidth` and `screenmmheight`; of a widget `exists`, `width`,
  `height`, `x`, `y`, `ismapped` and `viewable`; of the finger `pointerx` and `pointery`.
- `dgx_ui_tcl_pointer()`: a program with a loop of its own tells `winfo` by it where the finger is.
- `values` of a chart in Tcl gives a series all its values at once, a list or a vector of DGX.
- The example tcl_aircon has a page for a screen that stands: the tiles two by two under the dial; the
  texts in the dial are sized by the dial.
- dgx-ui takes DGX 0.13.5 or a later 0.13; the preview module is made on it. It refuses scripts of Tcl compiled by an
  earlier DGX: a pack of files that holds some is made again with the firmware.
- Charts are drawn 1.5 to 19 times faster in strips of 16 rows on an ESP32, bars the most, the picture the same: DGX
  0.13.4 works out only what reaches each strip.
- By the bands on a DSI display with one frame buffer large moving parts get up to twice the frames: DGX 0.13.5 copies a
  piece while the next one is drawn, and takes 123 KB of internal memory for it at 800x1280 in place of 41.
- Fixed: a chart with a fixed scale, `-from` and `-to` in Tcl, `min` and `max` in C and in a page of JSON, stopped being
  drawn once its values had changed more times than the top of the scale.
- A chart is redrawn sooner: the axes and the legend stay while the scale does, and its strips take up to 16 KB of the heap
  in place of 4 while it is drawn. Without `CONFIG_DGX_ENABLE_VSCREEN` it flickers on a display behind a bus, and the log
  says so; the example Dashboard has it on.
- A ring scale with soft edges is drawn 3 to 4 times faster on an ESP32-S3, its buttons too, the picture the same. It
  takes 1.5 KB of flash more.
- `dgx_ui_paint_changes()` tells only what changed, and no longer all of the box, when the value alone moved of a ring
  scale, a level bar, a slider, a list, a radio button or a checkbox. The slider, the radio button and the checkbox are
  drawn by `dgx_ui_paint()` so too.
- A text of several lines is drawn 1.4 to 1.6 times faster in strips of 16 rows: a word is measured once.
- A step of a spinner draws, and `dgx_ui_paint_changes()` tells, only where the ends of its arc went, not all of its ring: a
  soft one 4 times faster on an ESP32 drawn in strips of 16 rows. It takes 0.6 KB of flash more.
- Fixed: the builder's gallery drew the example in Tcl without its appearance, its fonts and its scale; it draws it now as
  the device does.
- Fixed: in the builder's gallery a page drawn smaller than it is lost its thin lines, the minus of a button among them,
  and a screen chosen while the gallery was being drawn could leave the pictures of the screen before it.

## 0.2.0 - 2026-12-25

- dgx-ui takes DGX 0.13.0 or a later 0.13. Nothing of dgx-ui itself is renamed. A script that calls the commands `dgx`
  of DGX takes their new names, `dgx text size` for `dgx textsize` among them: see the CHANGES of DGX. A C program
  that calls DGX itself, `dgx_spi_init()` for one, finds what changed in
  [The API of DGX 1.0](https://github.com/jef-sure/esp32-component-dgx/blob/main/docs/changes-1.0-en.md). A program
  that stays on DGX 0.12 stays on dgx-ui 0.1.
- The examples take boards 0.2.11, DGX-DI 0.3.0, board-setup 0.2.0 and DGX Tcl Extra 0.2.0, the first of each that
  take DGX 0.13; the beginner's guide takes that board-setup.
- The example tcl_aircon tells which air conditioners it works with, the wiring of a USB-A socket of TCL, which is not
  USB, and the level of 5 V on the lines.

## 0.1.23 - 2026-12-24

- `dgx_ui_pixels_half()`: at a point of a pixel and a half pictures, frames of nine pictures and pixel fonts grow by it
  too, as `DGX_VSCREEN_SCALE(1.5)` of DGX shows a game of 320x200 on a display of 480x320.
- `dgx_ui_picture_scale16()` and `dgx_ui_picture_span()`: the scale of a picture in sixteenths of a pixel, and the pixels
  a side of it takes.
- Fixed: in a text of lines at a point of 2 pixels and more, centred or set to the right, the letters coming one by one
  stood up to a pixel of the font off their places and moved when the last one came.
- dgx-ui takes DGX 0.12.25 or later.

## 0.1.22 - 2026-12-24

- `scale` and `progressbar` of Tcl take fractions: `-from 16 -to 31 -resolution 0.5`. A scale has at most 32767 steps,
  wherever its range lies; more is an error.
- A mark on the ring: a ring scale and a dial show a second value as a dot, the temperature in the room beside the one
  asked for. `DGX_UI_RING_MARK()` in C, `"mark"` in a page, `-mark` in Tcl, a property in the builder.
- The colour and the size of the mark, `"mark"` and `"mark_size"` of the draws `"ring"` and `"ring_dial"`, may be left
  out of an appearance; a field of a draw of the program's own may be such a colour, `DGX_UI_COLOR_FIELD_OR`.
- Example `tcl_aircon`: a panel in Tcl that runs a split air conditioner of the brand TCL by a UART, on a board and on
  the computer, with DGX Tcl Extra 0.1.1.
- On a computer of 64 bits the interpreter of a module may hold twice the KB of `module_kb`, as its values take twice
  the room there.
- Fixed: `scale` wrote its own number over a fraction the script had put in its variable.
- Fixed: a `-to` past 32767 of `scale` and `progressbar` was cut short with no word.
- Fixed: `page` in a box of a `toplevel` put its widgets into the main page.
- Fixed: the hash of the sources in the head of the preview's module depended on the folder DGX lay in, so that making
  the module again could give another file.

## 0.1.21 - 2026-12-21

- A program in Tcl builds for the computer too: `dgx_ui_run.h` with `CONFIG_DGX_ENABLE_TCL` stopped the build for the
  linux target of ESP-IDF.
- The page "Pages in Tcl" (`docs/en/tk.md`, `docs/ru/tk.md`): a thermostat in Tcl, the commands, a second page, a
  page of the builder worked by a script.
- Charts with axes and a legend, `dgx_ui_chart.h`: up to four series of the program's values as lines, curves or bars,
  drawn by DGX's charts through the paint's buffer; `dgx_ui_chart_push()` draws only the columns a value takes.
- A page names a chart by `"data"` and `"series"`; the appearance's draw `"chart"`; `dgx_ui_c` makes it C; Tcl has the
  command `chart`, with `push` and `clear`; the builder adds a chart from its palette and edits its series.
- The Dashboard example draws its graph as a chart; its level bars have ids, so its page is taken up whole in Tcl.
- `page` of Tcl names the values of a page's charts, and `chart -id` takes a chart up, its values given `-count` places;
  `dgx_ui_tcl_page()` names them and says how in a comment.
- A font of a look's parameters may be `null` where the look takes none: a chart's labels.
- README in common terms and shorter: the quick start comes first, with the stack `app_main` needs; the chips and
  displays, and dgx-ui beside LVGL. The full list of features and the size of every part are in How it works.
- A program in Tcl from one script: `dgx_ui_tcl_program()` makes its appearance (`looks/default_look.json` without
  LOOK) and its fonts, and `#include "dgx_ui_tcl_main.h"` is its whole `main.c`.
- Three examples of it: `tcl_hello` (the script alone), `tcl_look` (an appearance of its own), `tcl_page` (a page of
  the builder with its logic in Tcl).
- The builder reads a program in Tcl and adds what its script lacks, empty procedures and variables, before the line
  that loads the page; the appearance dgx-ui brings it copies into the project to be edited.
- Fixed: `dgx_ui_texts()` knew only the pages of `dgx_ui_tree()`: a program in Tcl whose page is given to
  `dgx_ui_tcl_page()` alone stopped the build. Its page gives its texts too.

## 0.1.20 - 2026-12-20

- Pages in Tcl: with DGX's `DGX_ENABLE_TCL`, `dgx_ui_tcl.h` gives the Tcl of DGX commands as Tk's, `row`, `column`,
  `label`, `button`, `scale` and the rest; `dgx_ui_run()` runs the scripts in its task (`.tcl`).
- A program in Tcl in one call of C: `.module` of `dgx_ui_run_t` makes, runs and ends the interpreter itself.
- `page` loads a page of JSON of the builder in Tcl, and `-id` takes its widgets up; `dgx_ui_tcl_page()` of CMake
  writes these calls from the page.
- `ring_dial`: a ring scale with − and + in its gap, the finger on the ring setting the value; the thermostat example
  is built on it.
- A look may have a shape (`dgx_ui_shape_t`): a column of it lays its rows within it, as a ring's inner circle.
- A box of no look among the children of a ring shows the ring.
- A widget of the program's own repeats while held (`dgx_ui_behavior_t.held`); `dgx_ui_screen_mm()` and
  `dgx_ui_mm()` measure what a finger reaches.
- The idle shared by trees of several tasks with no race; the modules' hooks atomic.
- A scrolling column past 32767 pixels ends there.
- The builder writes no text of a save while an imported PNG is not written; the server puts back the files of a write
  that fails part way.
- dgx-ui takes DGX 0.12.21 or later.
- README: what dgx-ui has at a glance, and LVGL beside it; docs: the beginner's guide on Windows, by WSL 2.

## 0.1.19 - 2026-12-08

- A point a fraction of pixels: `dgx_ui_init16()`, `dgx_ui_unit16()`, `dgx_ui_points()` and `.unit16` of
  `dgx_ui_run_t`; a page in points grows with its fonts in pt by the scale DGX makes them at (`DGX_FONTS_SCALE16`).
- The examples of the gallery are drawn in points of a frame of 320 x 240, `dgx_fonts_scale(FIT 320 240 FRACTION)`,
  and grow with any display, standing or lying; on a board from boards 0.2.9, which tells DGX its display.
- dgx-ui takes DGX 0.12.20 or later.
- The builder draws a page, the gallery and an example at the scale of the screen shown, and takes a font's size in
  points of the frame.
- The builder: a project of no page yet draws the gallery and starts an example on the board's screen, not on 320 x 240.
- The examples' pages are checked standing at 320 x 480 too.
- docs: the beginner's guide: the empty page is made in the gallery's card; where an example leads; step 1 without
  `sdkconfig.defaults` (boards 0.2.6 gives `app_main` its stack); step 11 says it takes dgx-ui 0.1.18; step 13 joins
  `climate.c` by `dgx_ui_program()`.

## 0.1.18 - 2026-12-06

- Icons: Material Symbols Rounded of Google, filled, in `icons/` (Apache 2.0), and `dgx_ui_icons.h`, each icon by its name,
  `DGX_UI_ICON_WIFI`. A font of them is made by DGX of `DGX_UI_ICONS_FONT`; `dgx_ui_texts(... ICONS)` gives it the icons
  of the pages alone, and `dgx_ui_icons()` the icons the program writes, by their names.
- The builder of pages offers the icons as a face of "Add a font", and chooses an icon by its name, drawn in the font,
  for a text or for the icons the program writes.
- The builder: "in a row" checked unchecks "in a column", and back; "stretch" of a widget in a row is called "to the
  full height".
- docs: the beginner's guide goes on to step 13, the temperature and the humidity of an AHT10 sensor in the lower third
  of the clock, read by the program in a task of its own; with boards 0.2.7.
- docs: in the beginner's guide the Wi-Fi sign of step 11 and the signs of the readings of step 13 are icons, the
  readings in two lines; step 3 tells what to do with a board the catalog of boards has not, a development board with
  a display module among them (with touch from boards 0.2.8).

## 0.1.17 - 2026-12-04

- The README's quick start and `examples/hello` run by `dgx_ui_run()`; How it works keeps the loop written by hand.
- docs: How it works gives the usual names of the pages' words, and the README and the API page point to them; the
  README in a new order, its status at the end.
- The headers mark each member public, read-only unless said, or private, the library's own; a node's `marks` are
  private. A widget's number holds for the turn of the loop it was taken in, where widgets are removed.
- The tests run on GitHub at every push: the suite on the computer, the pages' check, the cookbook, and the examples
  built for a CYD.

## 0.1.16 - 2026-12-04

- The builder starts a page from an example: a gallery of pages that work as they are, each tried live, and Start
  writes its page, appearance, fonts, pictures and program's part; a main source as the project was made is given the
  example's, one of the person's gets the lines to paste.
- Seven examples to start from: Clock, Clock from the network, Controls, Settings, Thermostat, Dashboard, Menu with
  pages; each run on a CYD, pictures in the README.
- `dgx_ui_program(<source>...)`: a source of the program joined to the component by a line, as the builder writes it.
- A look `dgx_ui_look_choice`, the draw `"choice"`: a radio button or a switch drawn as a button with its text.
- The made `dgx_ui_program/<files>.h` declares a look of the program's own that a page names.
- The builder: Undo of what its forms write; the program's files on the Page tab with what they lack; a palette of
  kinds, properties grouped, a refusal said with what to do; the font form beside the panel; a PNG imported where the
  picture is chosen.
- The builder's agent: `examples` and `propose_example`.
- The examples give `app_main` 8 KB of stack, `CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192`: the loop of dgx-ui runs there,
  and a page drawn takes up to 3.4 KB of it on an ESP32. Getting started and the guide say so.
- Fixed: a frame of `"fill": null` painted the inside of its border in colour 0; it shows what lies under it.
- docs: the guide starts a page from an example and makes `sdkconfig.defaults` in step 1; its pictures and the
  builder's in the dark theme.
- The preview module made on DGX 0.12.16.

## 0.1.15 - 2026-12-03

- The builder: the size of a font in pixels or in percent of the screen's width or height, the pixels in the CMakeLists
  and the percent in a comment at its line's end; Recount for another screen; Size… for a font there already. Fonts of up
  to 1000 pixels, 256 before.
- A spinner, `dgx_ui_look_spinner`: an arc of a ring that turns by itself while the widget is shown, with no code; in an
  appearance the draw `"spinner"`, so the builder adds it. It shares the ring scale's code: 0.9 KB beside a ring scale,
  3.4 KB alone.
- The builder: "On the panel" under a widget's value, a number the panel shows it at, as if the program wrote it; nothing
  is written into the page.
- The builder: properties named in words, the key and what it does in the title; only the flags that work on the
  widget offered. The tree and the stand-ins said in words; Add says where the widget goes.
- The builder: an empty page says how to add a widget, a font being made is said over the panel, the zoom fits the room,
  the unit of a font's size comes before its number, a font is asked before an appearance; the screen is one button.
- The builder's agent: propose_page, propose_font and propose_appearance fill the forms of a new page, a font and an
  appearance for the person to press; the why of its edits at the foot of a builder another page hosts.
- docs: the beginner's guide in two parts, the way with an agent first and the way by hand after it; named in the README.
- The preview module made on DGX 0.12.15.

## 0.1.14 - 2026-11-29

- docs: the beginner's guide, a clock on a board step by step, with an agent and without.
- dgx_ui_texts(<variable> <font>) in CMake: the texts of the pages drawn in a font, for TEXTS of dgx_font_need(). A page
  named there itself gives the letters of its names too. The builder's Add a font writes it; lines already written stay.
- The builder: a new name typed for a key that is null, as the look of a widget of the program's own just added.

## 0.1.13 - 2026-11-28

- Ticks of widgets: "tick_ms" of a description and dgx_ui_tick() tell the widget's on_event DGX_UI_EVENT_TICK every
  so many ms; dgx_ui_wake() wakes the loop for it. A tree is 108 bytes (was 100), a dropdown's popup 296 (was 288).
- dgx_ui_run.h: the loop of a program of one tree, ready: its page, its appearance, DGX-DI's touch, its tickers.
- The builder: New page; Fonts, a face of the computer made at once by the project's DGX and kept in a pool; Make an
  appearance; a style's font picked of the project's; a switch of points or percent; looks named, those of the
  widget's kind first; notes under at, id, text_size and tick_ms.
- The builder's server writes a new file of the mode a new file takes, not 0600.
- dgx_ui_tree() and dgx_ui_appearance() with no HEADERS declare what they name by the rule, the handlers, takes, values,
  styles, pictures and fonts, in dgx_ui_program/<files>.h, included by their .h. With HEADERS it is empty.
- Setting a text of a string constant logs once that it changes nothing.
- A program that uses none of this is about 0.2 KB larger: the getting-started page 260848 -> 261072 bytes on an
  ESP32-C3, 242096 -> 242288 on an ESP32.

## 0.1.12 - 2026-11-27

- The version of 0.1.10 and 0.1.11 in the ESP Component Registry: the builder mounted in boards' page, and one MCP
  server for both. No change to the code.

## 0.1.11 - 2026-11-27

- One MCP server for boards' page and the builder in it: mounted_agent() and skill_part() of tools/dgx_ui_mcp.py.
  --install in a project of boards points to boards' server; --install --standalone installs dgx-ui's own anyway.
- The mount options dialog and languageSelector, and setLanguage(); the project named by its CMake project(). No
  change to the firmware.

## 0.1.10 - 2026-11-27

- The builder mounted by the page of another server on this computer, under a prefix of its paths: mounted() of
  tools/dgx_ui_serve.py, and the options agent and boardsLine of dgxUiBuilderMount(). boards' page mounts it so.
- The builder takes the screen from CONFIG_BOARD_DISPLAY_* of a board of jef-sure/boards, and in a project that has
  boards says that boards' page is its main one. No change to the firmware.

## 0.1.9 - 2026-11-27

- DGX-DI's keyboard for a field, dgx_ui_di_keyboard_* in dgx_ui_di.h: opened when the field is edited, away from it and
  in its font, what it types typed into the field, closed on done, on cancel and when the field is no longer edited.
  One call a pass; about 0.6 KB for a program that calls it, nothing for one that does not.

## 0.1.8 - 2026-11-27

- A picture of 4 or 8 bits over a drawn background on a display of 18 bits is drawn with no strips too.
- DGX 0.12.13 or a later 0.12.

## 0.1.7 - 2026-11-27

- A button in one line: DGX_UI_BUTTON(caption, style, command) and DGX_UI_LABEL(caption, style), C only. The button
  sends its command as a message to the program's queue, named once by dgx_ui_commands_to(), so one switch serves every
  button. About 0.3 KB for the first button, nothing for a program that names neither.
- The action command for descriptions, `"on_event": "command"` with a number in `"ctx"`; the loader refuses a name there.
- dgx_ui_enable_tag() turns every widget of a tag on or off, so every button of a command.

## 0.1.6 - 2026-11-27

- Pictures of 4 and 8 bits (dgx_ui_look_indexed) are drawn by DGX in their colours on a screen of any depth, with no
  buffer and no virtual screen; faster on paper and at a scale. A picture of 8 bits keeps a table of 1280 bytes. On a
  display of 18 bits over a drawn background such a picture needs dgx_ui_strips until DGX fixes its runs there.
- On a screen of one bit such a picture draws in the colours 0 and 1, the hatch lit, its 0 showing a hatched paper.
- DGX 0.12.12 or a later 0.12.

## 0.1.5 - 2026-11-27

- Soft pictures: dgx_ui_look_soft_picture draws a mask in its ink, or a picture of 16 bits with its opacity, the edges
  mixed with the paper, every pixel once. A picture of a file may be either: MASK in its need, or 16 bits of a PNG with
  transparency. About 0.75 KB for a program that names the look, nothing for one that does not. DGX 0.12.11 or a
  later 0.12.
- The builder imports a PNG with soft edges as a mask of one colour, or as 16 bits with its opacity.
- The recipe "An icon with soft edges".

## 0.1.4 - 2026-11-27

- A picture may come from a PNG file: DGX makes it a file at build time, and a names file names it,
  `picture <name> @<asset>`, beside `dgx_image_needs_file()`. About 2.2 KB for a program that names one, nothing for one
  that does not. DGX 0.12.10 or a later 0.12.
- The builder imports PNG files when it is opened through dgx_ui_serve.py, and draws the picture as the board reads it.
- The recipe "A picture from a PNG file".

## 0.1.3 - 2026-11-26

- A dim fill on a display of one bit is hatched, a pixel through a pixel: DGX_UI_HATCH in the table of colours.
  CONFIG_DGX_UI_HATCH turns it on, by itself with DGX's drivers of 1-bit panels; about 0.3 KB, nothing for a colour
  display. A scrolling box there is drawn whole, which is faster than moving its pixels.
- The recipe "A monochrome screen".

## 0.1.2 - 2026-11-26

- A ring scale may have soft edges, `.soft = &dgx_ui_ring_soft`, or `"soft": true` in an appearance: about 1.7 KB for
  a program that names it, nothing for one that does not.
- A field of an appearance may name a part of the library, DGX_UI_PART_FIELD: true gives the part, false none.
- The pages say what a transition costs, measured on an ESP32.

## 0.1.1 - 2026-11-26

- dgx_ui_lines_count() and dgx_ui_hand_lines_count(): the lines a text takes in a style at a width, laid as
  dgx_ui_look_lines and dgx_ui_look_hand_lines lay it, for a label as tall as its text.
- A scrolling box whose place a program wrote at an end of int32_t is drawn with no overflow.
- dgx_ui_mcp.py hands a page that opens again only the requests still waited for: a reload no longer applies the
  agent's past edits over newer work. It reads and writes UTF-8 whatever the locale, so Cyrillic works on Windows.
- The README's links and pictures name the version by full address, so they work on the registry's page too.
- The layer recipe says the table of colours is in the screen's format, RGB565 in the processor's order for a
  16-bit strip.

## 0.1.0 - 2026-11-26

- The first version in the ESP Component Registry, as `jef-sure/dgx-ui`; the example hello takes it from there.
- A soft pen of handwriting on a screen of 18 or 24 bits, or with DGX built without its virtual screens, is the hard
  pen of its width, said once in the log; before, the first showed a box of paper and the second did not link.
- dgx_ui_mcp.py comes with a skill for the agent, dgx-ui-builder, which `--install` copies for Claude Code.
- The handwriting recipe is written by the soft pen throughout, its figures measured again; the testing recipe tells
  the build on the computer; the Russian pages say «указан» and «пользуется» where they said «называет» and «несёт».

## 0.0.73 - 2026-11-26

- The C made of an appearance writes a colour DGX names by its name, DGX_ORANGE(DGX_RGB_24), the first name in DGX's
  dgx_colors.h; any other stays hex. The numbers are the same.
- The frame of nine pictures has a clearer picture in the cookbook.
- The Russian pages and the builder say «вложенный виджет» where they said «ребёнок»; the README's notes on the
  builder's servers and on what is left to DGX-LVGL are corrected.

## 0.0.72 - 2026-11-26

- Pictures of the recipes in the cookbook, 24 of them, each drawn by its recipe's own code. The icon, the buttons of
  pictures and the battery keep their size beside the text at any unit; the field's recipe sets up its text box.

## 0.0.71 - 2026-11-26

- Pictures of the builder in its page, editor/README.md: the page, the appearance, the names, the texts, the agent's
  dialog and a rename's question.

## 0.0.70 - 2026-11-26

- A widget's flags are 32 bits, room for more: a widget is 60 B. The tree's members regrouped, the program's first:
  100 B. Programs are smaller all the same: hello -48 B, controls -160 B.
- A look's fill is an index or DGX_UI_PAPER, as the looks' params; DGX_UI_PAPER is declared in dgx_ui.h.
- dgx_ui_node() gives a node to read; the members of the tree and the paint are marked: the program's, a look's, the
  library's.
- Docs: the listings of the widget, the tree and the paint, and the look's fill.

## 0.0.69 - 2026-11-25

- A handwritten variant's height and pen are in points of the tree, as every other size: one description draws alike on
  every board; a handwritten line at unit 2 is now twice as tall as before.
- The caret's blink is blink_ms, in ms (500 by default); a text box's letter_ms goes past 255, the box still 28 B.
- Docs: the units in the API page, the handwritten and field recipes.

## 0.0.68 - 2026-11-25

- One word for one thing in the looks' parameters and their appearance keys:
  - `ink`/`ink_disabled` for a text (button, dropdown, a list's disabled rows);
  - `fill`/`track` for a value's filled part and the rest (switch, level, ring);
  - `knob` for a list's scroll mark;
  - `width` for the scroll bar's width.
- Docs: the listings, the appearance tables and the recipes in the new words.

## 0.0.67 - 2026-11-25

- Names that could be mixed up silently: the events are DGX_UI_EVENT_*, the loader's limits DGX_UI_LOAD_MAX_*, the text
  style flags DGX_UI_STYLE_*, the game pad's buttons DGX_UI_GAMEPAD_*.
- Names that misled:
  - a widget's handler is `on_event`, in C, descriptions and names files;
  - dgx_ui_set_value_as_user, dgx_ui_paint_changes, ctx_kind with DGX_UI_CTX_*, DGX_UI_RELATIVE ("relative"),
    DGX_UI_LIST_ROW_EDGE, dgx_ui_id_name_t, dgx_ui_on_event_name_t, dgx_ui_action_back/_page,
    DGX_UI_PARAMS_WITH_BEHAVIOR, a behaviour's `lay`.
- Docs: every page in the new names; the README's measures and lists brought up to date.

## 0.0.66 - 2026-11-25

- Fixed: the example hello took the component twice inside the repository, and asked the registry for a dgx-ui it does
  not have yet; it now takes the tag from GitHub, or the checkout inside the repository.
- Fixed: tools/Makefile is in the package, so `make -C tools` from tools/README works in a project.
- Fixed: the links of the fonts' notice in editor/preview/licenses lead to DGX on GitHub.
- CHANGES: 0.0.21 dated by its tag.

## 0.0.65 - 2026-11-25

- Pictures of colours on a display of 18 or 24 bits through dgx_ui_strips_pictures: indexed, RGB565 and the nine frame,
  RGB565 spread to white 255.
- A field's caret blinks every 500 ms; `blink` 0 keeps it steady.
- Docs: pictures at 18/24 bits and the caret in the API page and the recipes; the README's list of what is missing is
  empty.

## 0.0.64 - 2026-11-25

- A scrolling box: a box of DGX_UI_COLUMN | DGX_UI_SCROLL is a window over a taller column, its offset in pixels in its
  place, a bar, the finger and keys as DGX-GE's; the rows still seen are moved by the screen where it can, else drawn
  again; dgx_ui_scroll_to().
- Docs: the scrolling box in the API page, how it works, and a recipe with its picture.

## 0.0.63 - 2026-11-25

- Pictures in an appearance: a look's field names a picture of the program's, the "pieces" of "nine" nine of them at
  least; the names file's picture lines serve pages and appearance alike; the builder chooses them from a list.
- Docs: pictures in an appearance in the API page, the tool's page and the frame's recipe.

## 0.0.62 - 2026-11-25

- A look of a frame of nine pictures, dgx_ui_look_nine: corners as they are, edges and middle repeated and cut, each
  piece at its own scale, every pixel once over the paint's buffer at 16 bits.
- Docs: the frame of nine pictures in the API page and a recipe with its picture.

## 0.0.61 - 2026-11-25

- tools/dgx_ui_mcp.py: the builder with an agent beside it over MCP: it sees the page, its panel and the loader's
  verdicts, edits the descriptions, names file and appearance in the builder as steps the person undoes, and talks in
  the builder's dialog; the person saves. --install for Claude Code or .mcp.json, --serve with no agent.
- The builder's server runs nothing of a project: a project's own copy of dgx-ui gives its page alone, checked; it reads
  only what the builder reads; every page under a Content-Security-Policy.
- Docs: the builder with an agent; what the server reads; the README's lists of what is there and what is not.

## 0.0.60 - 2026-11-25

- The builder edits the names file by forms: each line's columns and comment kept, the names a page misses added one by
  one or all at once, a name renamed in the pages and appearances on the file and undone together; a names file a call
  names but the disk has not yet is begun empty.
- Docs: the builder's names forms, the preview's namesFormat() and namesMissing().

## 0.0.59 - 2026-11-25

- The builder edits the appearance by forms: colours by hex, a picker or a DGX name, styles and looks by their draw's
  fields, drawn at once; a look or style renamed in the pages that name it, undone together.
- The builder's server writes an appearance already there; hello packs its colours for the screen it finds.
- Docs: the builder's appearance forms, the preview's appearanceFormat() and colorNames(), a named colour packed for a
  screen of any depth.

## 0.0.58 - 2026-11-25

- A picture's `scale` in dgx_ui_picture_t: 0 draws it pixel for pixel, 1 a pixel of it as a point of the tree, more as
  so many points; every look of a picture and its widget's size count it.
- Docs: the picture's scale in the API page and the recipe of a picture from flash.

## 0.0.57 - 2026-11-25

- A list or a dropdown picks only within its rows, one row too; with none, nothing.
- A control of no range draws and steps without overflow at any value.
- A held key ends when the focus moves to what does not repeat.
- No crossfade of a hidden place; a square panel turned in any way is drawn again.
- Docs: the rule of a list's and a dropdown's value.

## 0.0.56 - 2026-11-25

- A handler and a context of the names tables say their kind: the library's page action takes only a page's tree;
  `takes` in place of `takes_number`, `page` on a context, `ctx <name> <expr> page` in a names file.
- The loader refuses more than 32,767 widgets before it adds any.
- dgx_ui_c makes trees on a 32-bit computer too.
- Docs: the kinds of a context in the API page and the tool's, and the word `page` of a names file.

## 0.0.55 - 2026-11-25

- The text style's list of fonts is named `fonts`, as the appearance's JSON names it; `variants` is gone.
- Docs: the pages' code and the listing of the style name `fonts`.

## 0.0.54 - 2026-11-24

- The builder's server writes only the files the project's dgx_ui_tree(), dgx_ui_appearance() and dgx_ui_names()
  calls name, and pages already there.
- It refuses a body cut short.
- Docs: the builder from a terminal, what its server writes.

## 0.0.53 - 2026-11-24

- An example to start a project from, examples/hello: a text and a count another task sends once a second, in fonts
  DGX ships and its named colours, for a CYD and a window on the computer.
- A switch or a radio whose handler removes it or frees its tree at a click: nothing of it read after.
- `dgx_ui_dump()` no longer stops a build for a chip on ESP-IDF 5.2 to 5.4.
- Docs: plainer Russian in three pages.

## 0.0.52 - 2026-11-22

- The builder served from a terminal, for a browser that gives a page no folder to open, as VS Code's:
  `tools/dgx_ui_serve.py`, run in a project's folder, prints a link that opens the project at once; reached from this
  computer only, it writes the builder's descriptions, appearances and names files, nothing else.
- DGX ^0.12.3: its colours' names of CSS with CSS's values.
- Docs: the builder from a terminal; the getting-started program in `DGX_LIME` and `DGX_GRAY`.

## 0.0.51 - 2026-11-22

- A bitmap variant of points: `.points = true` in `dgx_ui_font_variant_t` draws every pixel of its font as a square of
  the tree's unit, crisp, and every measure of the text counts it; in an appearance `"points": true`, refused beside
  `"hand"`. The variant is 20 bytes.
- `dgx_ui_variant_line()` and `dgx_ui_textbox_height()` take the tree; NULL for a unit of 1.
- Docs: a font as it is in the API page and in the recipe of one tree for every board.

## 0.0.50 - 2026-11-22

- A text's state for the program: `dgx_ui_text_state()`, whether its letters are still coming and whether its look has
  shown all of it; `dgx_ui_text_whole()`, its letters shown at once, its scroll left to run.
- A modal popup takes a finger's press inside it as it takes its move and its lift: `dgx_ui_pointer()` true for each.
- Docs: a new getting-started page: a round CO2 scale on a GC9A01 fed by an SCD41 sensor, on an ESP32-C3 or in a window
  on the computer, in fonts made at build time with soft edges.

## 0.0.49 - 2026-11-22

- Sizes, places, pads and gaps in percent: `DGX_UI_PERCENT_W`, `_H`, `_X`, `_Y`, `_PAD`, `_GAP` and `DGX_UI_PERCENT()`;
  in a description `"50%"`, which a loader before 0.0.49 refuses as SYNTAX.
- A widget's `state` follows its `kind`, its `flags` are 16 bits, and `pad` and `gap` 16 bits, up to 32767 points;
  still 56 bytes.
- dgx_ui_c writes percents; the preview and the builder take them.
- Docs: the recipe of one tree on every board.

## 0.0.48 - 2026-11-22

- The builder of pages, editor/index.html, a first cut opened from the disk: a project's pages found by its
  CMakeLists' calls and drawn by the preview at the board's size, their widgets selected, set, added, moved and
  wrapped with undo; only the files edited are saved.
- The preview reads an appearance on its own names file as dgx_ui_c does (`preview_appearance_on()`,
  `appearance(text, names)`), and its class gives `format()`, `tables()` and `json()`.
- Docs: the recipes, the pictures and the keypad of examples/controls in soft-edged fonts made at build time; the docs
  check needs FreeType's development files, pkg-config and fontconfig.

## 0.0.47 - 2026-11-22

- DGX 0.12.1 at least, whose glyphs give their data by offsets: a font built by hand takes its new form, a glyph's
  `.offset` and the font's `.glyphs` and `.data`.
- The preview of a description in a browser, editor/preview: dgx-ui built to WebAssembly in one file a page loads with
  no server, a page to try it by hand, and the fonts of a project given as the files DGX writes for it.
- dgx_ui_c's reading of a names file in a source of its own, tools/dgx_ui_names.c.
- Docs: the recipe of a line between rows.

## 0.0.46 - 2026-11-21

- DGX 0.12.0 at least, whose fonts are constants. A font in a variant or in a table of fonts is `&Name` where it was
  `Name()` or `Name`: a table of fonts holding `Name` no longer compiles, and `Name()` elsewhere builds with DGX's
  warning until DGX 1.0. A variant and a style may now be constants in flash.
- `dgx_ui_c -A` makes an appearance of constants alone: `<prefix>_start()` is gone, so delete its call, and
  `<prefix>_style[]` is `const`, taken by a `const dgx_ui_text_style_t *`.
- A names file's `font <name> <C name>` names the font's constant, as font2c makes it since DGX 0.12.

## 0.0.45 - 2026-11-21

- `dgx_ui_c -A`: an appearance made C, its looks and their parameters constants, its styles' fonts filled by
  `<prefix>_start()`; `-a` makes a tree, or the loader's tables, on such an appearance, its looks and styles first,
  held to that very appearance by a stamp at compile time.
- A names file names an appearance's draws, fonts and hands too; with `-t` it gives the tables an appearance is loaded
  on as well.
- `dgx_ui_appearance()` in a component's CMakeLists, and `APPEARANCE` for `dgx_ui_tree()` and `dgx_ui_names()`.

## 0.0.44 - 2026-11-21

- The appearance as data, `dgx_ui_appearance.h`: colours by name, text styles and looks in one document of JSON for a
  program's pages, loaded into its memory. Its looks and styles stand before the program's own in the tables a page
  loads on, so a look named by a kind's word restyles every widget of that kind.
- The parameters of every draw of the library, of a text style and of a variant of a font described field by field;
  a program describes its own draw the same way.

## 0.0.43 - 2026-11-21

- A load takes the same stack however deep the description: about 1 KB on an ESP32, where a tree 24 deep took 9 KB.
- A name an error gives, cut at 23 bytes, ends on a whole character.
- DGX 0.11.8 at least: two soft letters meeting in a cell of a 16-bit display behind a bus show as composed in memory.

## 0.0.42 - 2026-11-21

- A description may hold `"editor"`, an object at the top and in any widget for the tools that edit it: any JSON in
  it, which the library and `dgx_ui_c` pass over.
- The top of a description is judged in one order: not JSON, then the version, then a key unknown or twice, then the
  values. A later version is refused as one whatever it holds, and a number where none is read is told by the fault
  of its place, not as out of range.
- A value passed over takes the same stack at any depth.
- `-f` of `dgx_ui_c` and the files named by a description's file refuse a first `-`.

## 0.0.41 - 2026-11-21

- `dgx_ui_tree()` and `dgx_ui_names()` in a component's CMakeLists: a description made C, or the loader's tables of a
  names file, at build time, compiled into that component; `dgx_ui_c` comes in the package and is built once for the
  project by the computer's C compiler.
- `dgx_ui_c -t`: the loader's tables of a names file, so that one file names a program's objects for the loader and
  for the trees made C.

## 0.0.40 - 2026-11-21

- A description may name its tree, `"name"`, and `dgx_ui_load_need()` gives the name out; a description of a later
  version is refused as one, before a key of the top this version does not know.
- `tools/dgx_ui_c`, a program of the computer, not in the package: a description made C, the constants of the very
  tree `dgx_ui_load()` builds of it and a function that adds them, named by the tree's name.
- The examples `controls` and `thin_paint` draw letters with soft edges, in fonts DGX makes at build time from a face
  of the computer.

## 0.0.39 - 2026-11-21

- A tree from a description in JSON, `dgx_ui_load()`: every pointer is a name of the program's tables, the widgets are
  laid in the program's memory, and the whole is checked before the first widget is added; `dgx_ui_load_need()` tells
  the bytes, the nodes and the depth it takes. A description reaches only what the tables give: a number for `ctx` only
  to a handler marked to take one, pictures no fewer than the widget shows, an id of the table on one widget.

## 0.0.38 - 2026-11-20

- The user's idle, `dgx_ui_idle()`: after so long with no finger, key or button, home is told by a message of the
  program's number, 1 when it comes and 0 when the user wakes it; the input that wakes it is spent unless the program
  says it acts; `dgx_ui_wake()` gives its moment.

## 0.0.37 - 2026-11-20

- A program with no finger no longer carries the finger's repeat: its step is named by the press that begins it, as the
  key's is by `dgx_ui_buttons()`.

## 0.0.36 - 2026-11-20

- A button of `DGX_UI_REPEAT` is told ACTIVATED when the finger goes down on it, then every 100 ms from 500 ms on
  while it is held, by `dgx_ui_time()`, and not when it goes up; the key ACTIVATE held on it with the focus repeats too.

## 0.0.35 - 2026-11-20

- A picture button, `dgx_ui_look_picture_button`: a button, a switch or a radio with a picture of 1 bit on the
  button's face, pressed and framed as a button; a switch shows its second picture while on, a radio while chosen.
- A button, a switch or a radio with a picture and no size of its own now asks for the picture's size and 5 points more
  across and down, whatever look draws it; before, it asked for none and took what its row or column gave it.

## 0.0.34 - 2026-11-20

- Home's pages can lie over the box of one of its widgets, `dgx_ui_page_place()`: the rest of home, a bar shared by the
  pages, stays on the screen, takes the finger and keeps its ticker; the keys go to the page; a transition moves the
  place alone.
- A dropdown's list opens over the top of the chain its tree is in and closes alone: a popup over the dropdown's tree
  that a finger outside does not close now stays under the list instead of being closed by it.

## 0.0.33 - 2026-11-20

- While a modal popup is open, the trees under it show no mark of the focus, and the mark comes back where the focus
  is when it closes; the focus itself stays. A look reads the bits it shows by `dgx_ui_bits_shown()`.

## 0.0.32 - 2026-11-20

- Needs DGX 0.11.6, whose hard pen gives the same pixels in a screen moved by whole pixels: handwriting drawn through
  the strips is now the same as handwriting drawn whole.

## 0.0.31 - 2026-11-20

- The ring scale draws whole about five times faster and a step three to five times faster, with the same pixels: the
  ring's part of a row is cut into runs of one class instead of being classed pixel by pixel. About 3.6 KB.
- `host/dgx_ui_host.mk` lists the looks of the radio and the checkbox, the level bar and the ring scale, so a program
  built on a computer with make can name them.

## 0.0.30 - 2026-11-20

- A ring scale, `dgx_ui_look_ring`: the value of a widget's place as an arc of a ring, coloured by bands of value,
  widgets inside it; every pixel once, the same pixels in any part and any strip, and when the value moves only the
  arc between the two values is written. About 3.3 KB for a program that names it.
- Bands colour by the value shown or by place (`bands_by`), in the level bar too.

## 0.0.29 - 2026-11-20

- A level bar, `dgx_ui_look_level`: the value of a widget's place as the filled part of its box from one edge, its
  colour by bands of value (`dgx_ui_band_t`); when the value moves, only the part that changed is written. About
  570 bytes for a program that names it.

## 0.0.28 - 2026-11-20

- A tree's root is told `DGX_UI_SHOWN` when the tree comes to the screen and `DGX_UI_COVERED` when a page covers it or
  it closes, in pairs, so that a page keeps its ticker only while it is seen.
- A root's `on()` is told two more events: one that took every call for `DGX_UI_BACK` must look at `what`.
- `dgx_ui_free()` closes the popups over a tree, or the tree itself when it is open as one, first. A tree is 104 bytes,
  was 96; about 650 bytes more for a program with popups, nothing for one without.

## 0.0.27 - 2026-11-20

- The focus is never shown in the accent: a button, a dropdown, a radio and a checkbox show it by a frame of a point
  round the widget (a button's round its face), a switch and a slider by their knob drawn hollow, in the colour
  `.focused` of their parameters, the ink by default. `.focused = DGX_UI_PAPER` shows no focus, for a program of the
  finger alone.
- A finger on a slider's or a switch's knob widens it by a point. A field's caret is in the ink.
- A button, a dropdown, a radio and a checkbox are by default a point higher above and below their text, the room of
  the frame; a radio's and a checkbox's mark stands two points in from the box's edges.
- About 50 bytes more for every program, 550 for one with a button, a dropdown, a radio or a checkbox, and 100 to 300
  for each look of a control it names.

## 0.0.26 - 2026-11-20

- The painter's look at the variables at the start of a pass takes about half the time: 17 us for a hundred widgets on
  an ESP32 at 240 MHz, 5 us on a P4.

## 0.0.25 - 2026-11-20

- A text box over a string constant, `DGX_UI_TEXT_CONST()`, and `dgx_ui_text_written()` for a buffer the program wrote
  itself.

## 0.0.24 - 2026-11-20

- Radio buttons, `DGX_UI_RADIO`: the buttons of a group name one variable, each its own number in `.step`, and the one
  whose number the variable holds is chosen; a click or the key writes its number. Their look `dgx_ui_look_radio`.
- A checkbox: a switch with a text, drawn by `dgx_ui_look_checkbox`.
- Both looks show the focus and a finger on them. A program that names neither carries neither; the checkbox's look is
  about 1.5 KB, the radio's beside it 220 bytes more, a program without them about 70 bytes more.
- A widget hidden, itself or by a box above it, whose variable is written no more sends the painter down to it at
  every pass.

## 0.0.23 - 2026-11-20

- A widget changed while something lay over it (the keyboard's band, a popup, a page, a dropdown's list) is drawn once
  when that goes, and so is the place of a popup closed and the band gone in one pass; they were drawn twice. About
  150 bytes more.

## 0.0.22 - 2026-11-20

- A widget's value lives in the program's memory: the widget names its place, `.value = &variable` (an `int32_t`), and
  the painter looks at every place at the start of a pass. The program writes its variable and calls nothing; saving
  settings is writing its own array. `dgx_ui_value()` and `dgx_ui_value_of()` read a value within the bounds, the
  memory left as it is.
- A program of 0.0.21 changes three things:
  - a first value, `.state = {.value = 5}`, becomes a variable of 5 and `.value = &variable`;
  - a handler's `node->state_value.value` becomes its own variable, or `dgx_ui_value(ui, i)`;
  - `state_value.bits` becomes `state.bits`.
- A slider, switch, list or dropdown with no place shows 0, nothing changes it, and its look says so in the log.
- A widget is 56 bytes of flash, was 52; the smallest program about 180 bytes of code more, a program of controls about
  650.

## 0.0.21 - 2026-11-19

- The statistics count a pass of `dgx_ui_changed()` too (`dgx_ui_changed_measured()`), the frames of a transition with
  the rate the eye sees (`dgx_ui_transition_frame_measured()`), and each widget of a tree the program names in an
  array of its own (`dgx_ui_widget_stats_t`); `dgx_ui_paint_stats_restart()` begins anew. The line says "its drawing".

## 0.0.20 - 2026-11-19

- The statistics of painting, `dgx_ui_stats.h`: `dgx_ui_paint_measured()` in the place of `dgx_ui_paint()` counts the
  passes and those that drew, their time, the looks' share and the slowest draw; `dgx_ui_paint_stats_log()` writes them
  in a line. A program that names none of it carries none.
- The pages and `dgx_ui_dropdown.h` say of the dropdown's list, the setters and on() what the code does since 0.0.15
  and 0.0.19.

## 0.0.19 - 2026-11-19

- Handwriting into a canvas: a second paint of the same tree no longer takes strokes from the display's canvas, nor
  keeps an old text's strokes in its own.
- A dropdown's options set while its list is open: the list shows them at once and keeps its window.
- Two trees drawn in turn by one paint with the same `now_ms`: `dgx_ui_wake()` after the last of them gives the least
  moment of all; it gave only the last tree's.
- Two trees of two tasks: the key back and `dgx_ui_page_back_by()` on one no longer disturb the other.
- The examples sleep by `dgx_ui_wake()`. Every program about 100 bytes more; handwriting into a canvas about 190 more.

## 0.0.18 - 2026-11-19

- `dgx_ui_look_lines`: while letters come, a pass draws only the row they came to; a text of several lines set in the
  middle of its box was drawn whole at every pass. About 150 bytes more.

## 0.0.17 - 2026-11-19

- Handwriting in lines, `dgx_ui_look_hand_lines`: a text laid word by word at a variant's height, a bitmap variant of
  its ladder drawn as `dgx_ui_look_lines` draws it; letters coming written line after line; an important text scrolled,
  one that is not cut with "..." in the same hand; straight or into the widget's canvas.
- The look of lines lays its lines by a source shared with it: about 30 bytes more.

## 0.0.16 - 2026-11-19

- Transitions between pages, `dgx_ui_transition.h`: `dgx_ui_page_open_by()` and `dgx_ui_page_back_by()` slide or
  crossfade from two pictures of the screen the program gives; the loop calls `dgx_ui_transition_frame()` in place of
  the pass while it runs. Without the pictures a page changes at once. A program that names none of it carries none.

## 0.0.15 - 2026-11-19

- Pages: `dgx_ui_page_open()` and `dgx_ui_page_back()`, a popup on the whole screen closed by the key back, its root
  told `DGX_UI_BACK` first. The popup flags `DGX_UI_POPUP_BACK` and `DGX_UI_POPUP_SCREEN`, and `dgx_ui_popup_back()`.
- With a dropdown's list open, the key back closes the list and no longer comes to the program.
- A modal popup that back does not close keeps back the program's: it no longer reaches the trees under it.
- A program with keys and no popup carries about 80 bytes more, one with popups and keys about 280.

## 0.0.14 - 2026-11-19

- `dgx_ui_changed()`: the rectangles that changed told to a function of the program and nothing drawn, so that the
  tree is a layer in another compositor's strips, which composes them by `dgx_ui_paint_area_to()`. A program that does
  not call it carries none of it.

## 0.0.13 - 2026-11-19

- Handwriting in the one-line look of a text: a variant of a handwritten font names `&dgx_ui_handwriting` (straight,
  a hard pen) or `&dgx_ui_handwriting_canvas` (into a widget's canvas, a soft pen too); the variant's new members
  `joined`, `pen` and `hand`, so every variant is 16 bytes, was 8. Letters coming are written stroke by stroke at the
  pace of a pen, a frame every `DGX_UI_HAND_FRAME_MS`.
- A program that names no handwriting carries none of it: about 100 bytes more in the text look.

## 0.0.12 - 2026-11-18

- A program that reads no buttons no longer carries the keys: about 1.4 KB less.

## 0.0.11 - 2026-11-18

- Widgets of the program's own: a look names a behaviour, `dgx_ui_look_t::behavior` (`down`, `move`, `up`, `key`),
  and the core works a `DGX_UI_OWN` widget drawn by it as one of its kinds: the hit, the press, the focus (with
  `DGX_UI_BEHAVIOR_FOCUS`), the click, the keys. Another component's widget is one constant, as a look is.
- `dgx_ui_user_value()` and `dgx_ui_tell()`: a value set and an event told as the user would cause them, for any widget.
- `struct dgx_ui_look_t` moved to `dgx_ui.h`; every look is 4 bytes larger.
- Fixed: a widget that `on()` puts in the slot of a list just clicked is no longer told `DGX_UI_ACTIVATED`.
- The mirror recipe draws the keyboard and the pad of DGX-DI 0.1.7 into its strips.

## 0.0.10 - 2026-11-18

- Time as "when": a look that asks for time names its moment, `dgx_ui_wake_in(paint, ms)`, and the paint's `wake_ms`
  after a pass is the least of them (0 the next pass, for a look that names none; `DGX_UI_WAKE_NONE` when nobody
  asks). `dgx_ui_wake(paint, ui, now_ms)` gives the loop how long it may wait, a held key's repeat counted, so a loop
  on a battery sleeps till then; the wait is a tick at least. The look of lines names its next letter and its next
  line up. `dgx_ui_paint()` and `dgx_ui_time()` return what they did: a loop written before works as before.
- `dgx_ui_dump(ui)`: the tree in the log, a line a widget indented by its depth (number, kind, place, value, state,
  marks, tag, the start of its text), each popup over it, and how many nodes it uses, with the size its array should
  have when blocks had to be taken. In a file of its own. The example controls prints its places by it.
- `dgx_ui_paint_area_to(ui, paint, scr, colors, x, y, w, h)`: a rectangle composed onto another screen, its corner at
  that screen's (0, 0), for a mirror of the display in strips; the paint's screen, colours and origin given back
  after, its canvases its own.

## 0.0.9 - 2026-11-18

- A list of more rows than its box takes scrolls, as DGX-GE's list does: it shows a window of them, as many as go in
  at a line of its text or at its `step` (now the least height of a row, in points, for a list), the first one shown
  its text box's `top`; a list whose rows all go in is drawn as before, row for row. The window follows the pick: the
  keys, the finger and `dgx_ui_set_value()` bring it to the pick (a mark, `DGX_UI_MARK_WINDOW`, for the look to do it
  when it draws), and `dgx_ui_text_scroll()` moves it, the pick staying. Promised for 0.0.4 and left out of it.
- The finger on a list that scrolls, as on DGX-GE's list: put down it picks nothing; moved up or down half a row's
  height, it moves the pick a row for each row's height it goes, up going on down the list, the window following; let
  go without having moved, a click picks the row it went down on. A list whose rows all show picks the row under the
  finger as in 0.0.4.
- The look of a list that scrolls draws a bar on its right edge, `dgx_ui_list_look_t::bar` (colour 3 by default, seen
  on the fill of a frame too), its length the window's share of the rows and its place the window's.
- A dropdown's list longer than the screen scrolls in place of its rows squeezed, its rows as high as the dropdown, its
  window at the option chosen, as many rows as the larger room under it or above it takes: it never lies over the
  dropdown. The warning of the squeeze is gone.
- A list's text set anew keeps its window: its rows are its range, not its text.

## 0.0.8 - 2026-11-18

- A canvas of a widget of `DGX_UI_CANVAS`, `dgx_ui_canvas(paint, ui, i, &made)`: an 8-bit virtual screen as large as
  its box, kept by the paint from pass to pass for a look that draws its picture on and on (digits that morph, a text
  written stroke by stroke); `made` says it is new and empty. Its box of another size, a new one; none to be had, the
  old one kept and marked `DGX_UI_MARK_HARD_SIZE`; none at all, `DGX_UI_NO_MEMORY` told once for that size after the
  pass. Freed when its widget leaves the tree, when its tree is not drawn by the paint's pass, and by
  `dgx_ui_paint_free()`. A program whose looks ask for no canvas does not carry it.
- `dgx_ui_canvas_put(paint, ui, i, ink)`: the canvas on the screen at the top left of its box, the rest of the box its
  paper: indices of the painter's table (`ink` -1, 0 the paper), or amounts of an ink over the paper, as a soft pen
  writes them; over a drawn background mixed with it where the screen can be read.
- A composing (`dgx_ui_paint_area()`, where a popup or the keyboard's band was, a drawn background changed) draws its
  looks at the time of the last pass, the paint's new `now_ms`, not at 0: a text that scrolls or whose letters come
  was composed at the wrong line, or all its letters there. A program that composes with a paint of its own alone
  sets `now_ms`.
- A message kept by a widget of one tree and then offered to a second tree (two displays) stays kept: before, the
  second `dgx_ui_take()` forgot it, and the loop's `dgx_ui_msg_done()` released the data the widget still held. The
  second tree's widgets are offered it as any message.

## 0.0.7 - 2026-11-18

- A drawn background, set by `dgx_ui_background_set(paint, draw, ctx)`: a function of the program's that puts a
  rectangle of its picture under the tree (a map, the frame of a game under a dialog), in the paint's
  `background_draw` and `background_ctx`. The call names the library's laying of it, so a program that never calls it
  does not carry it: about 0.5 KB, and some 0.3 KB in every program for the looks to know of it. Every look lays it
  where its paper is what lies under it and draws over it: letters without a field, set where the field sets them, a
  picture of 1 bit by its ones, one of 4 or 8 bits with its index 0 leaving the background. A frame that fills shows
  its fill; a popup's root that does not fill shows the picture. `background` stays the colour a look is told as its
  paper.
- `dgx_ui_lay_paper()`: the paper of a look laid, a colour or the drawn background; for a look of the program's own.
  The painter part of the paint has `on_background`.
- `dgx_ui_background_changed(ui, paint, x, y, w, h)`: the picture changed in a rectangle, laid there at once where it
  shows, the widgets on it drawn again over it; nothing within a widget that fills, under a popup or under the
  keyboard's band.
- The strips take a widget on a drawn background on a display of 16 bits too: the piece of the picture and the
  letters leave once, the soft edges of the letters mixed with the picture. A strip takes no more rows than its part,
  the rest of the buffer left to a look of its own (a picture of 4 or 8 bits in a strip).
- `dgx_ui_paint_area()` lays the drawn background where the root does not lie, as the composing where a popup or the
  keyboard's band was.

## 0.0.6 - 2026-11-18

- The strips, `dgx_ui_strips`, named by the program in the paint's new member `strips`: on a display behind a bus of
  18 or 24 bits, where a field of text is filled before its letters are written and blinks, every widget without
  children is drawn whole in strips of a virtual screen of the display's depth over the paint's buffer, each strip
  sent once: every pixel once. A widget changed is sent whole; a widget too wide for a row of the buffer, or with
  children, goes straight, as without the strips. They need the virtual screens of DGX; a program that does not name
  them does not carry them (the strips about 630 bytes, and some 5 KB of DGX's transfers).
- The build file for a PC, `host/dgx_ui_host.mk`, lists the looks of the list, the dropdown and indexed pictures,
  the dropdown's popup and the strips: before, a program on a PC that named one did not link.

## 0.0.5 - 2026-11-18

- A buffer of the program's in the paint, `buffer` and `buffer_size`, for the looks that draw through one.
- The look of indexed pictures, `dgx_ui_look_indexed`: a PICTURE or an ICON of a `dgx_image_t` of 4 or 8 bits, its
  values through the picture's map indices of the painter's table, its 0 the paper. Drawn into an 8-bit virtual screen
  over the buffer a strip of rows at a time, only the rows the clip shows, and sent through a table of the painter's
  colours; every pixel of the box once. A picture of 1 bit as `dgx_ui_look_picture` draws it, so an icon of pictures of
  several depths has one look. It needs the virtual screens of DGX, a buffer of a row and a 16-bit screen.

## 0.0.4 - 2026-11-18

- The look of a list, `dgx_ui_look_list`: its rows the lines of its text box, row r the line r and its value min + r,
  the rows sharing the height of the box, the row picked on a bar (colour 3), of colour 1 while the list has the focus,
  its rows of colour 2 while it is disabled. Another pick redraws the row picked before and the row picked now, and
  nothing else.
- A finger moved along a list picks the row under it, as a slider's knob follows the finger: the rows stand and the
  bar goes with the finger. Gone from the row it went down on, it is dragged: let go, no click. Before, a list moved
  as a page under the finger, the pick going the other way.
- The look of a dropdown, `dgx_ui_look_dropdown`: the option chosen (the line value - min of its text box) on a flat
  face of the colour of its state, and an arrow pointing down.
- A dropdown's list, `dgx_ui_dropdown_open()` (`dgx_ui_dropdown.h`), called on its DGX_UI_ACTIVATED: a popup under
  the dropdown, above it, or moved up to fit the screen, its rows as high as the dropdown; modal and closed by a finger
  outside. The row chosen sets the dropdown's value and tells it DGX_UI_CHANGED; the option it had, chosen again, tells
  nothing. One `dgx_ui_dropdown_t` serves every dropdown of a program.
- The example controls has a dropdown of modes beside its switch, and its script chooses one.

## 0.0.3 - 2026-11-17

- The look of a field (`dgx_ui_look_input`) sets its text in the middle of the field when the style says
  `DGX_UI_TEXT_MIDDLE`, as a label does.
- `DGX_UI_EDIT`: a field (INPUT) is told it on a click, by the rule of a button's click, and on `DGX_UI_KEY_ACTIVATE`
  while it has the focus; the program opens its editor on it. The focus no longer opens one: the walk of the keys
  passes the fields, a swipe that begins on a field opens nothing, a second click opens it again.
- A secret field: `dgx_ui_input_look_t::secret` draws a star for each letter, the text box keeping the letters (a
  password, a PIN).
- A widget whose `on(DGX_UI_FOCUS)` opens a popup over it (an editor of a field) is not left pressed under it: the
  finger that touched it is spent.
- An example of the controls worked by a finger, the keys and DGX-DI's keyboard on the display, `examples/controls`.
  A field is edited in a strip at the top of the display with a keypad of its own under it: a copy of the field's
  text, given to the field on done and dropped on cancel (the keypad's, or BACK).
  The board comes from jef-sure/boards: the CYD with its touch, calibrated by the board's data, and the computer
  showing the CYD's display in a window, the mouse its finger and the arrows and Enter its buttons; a script plays a
  run of every control there.

## 0.0.2 - 2026-11-17

- A box and a frame of a column or a row fill only what their children do not cover: drawn whole, every pixel of
  the screen is written once. A widget hidden, shown, added or removed no longer redraws the box and all its
  children: the parent is marked `DGX_UI_MARK_AROUND`, fills around its children, and only those that moved or came
  are drawn. On a display behind a bus nothing blinks. A box of neither a column nor a row is drawn whole, as before.
  `dgx_ui_fill_around()` is public, for a look of the program's own that holds children (a ring scale around the
  screen with the values inside it).
- The painter goes down only where something is to be drawn: a widget marked, or its state changed, marks the widgets
  above it `DGX_UI_MARK_BELOW`, and a pass skips every branch without it. A pass with nothing changed looks at the
  root alone. The widget under a finger is looked for only in the widgets the point lies in.
- A widget is drawn and touched only within its parent's box: what of it lies outside, laid larger than the box or
  put out of it, is cut off. A frame's border is drawn around its children too: a child laid over it lies over it.
- `on()` gets the widget's node: `void (*on)(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)`.
  The value the finger or a key set is `node->state_value.value`, with no call to look it up.
- `dgx_ui_button_keys()`: the key each button of a game pad gives, by the program's table (left and right moving the
  focus in a row of buttons).
- `DGX_UI_REST`: a child of a column or a row takes what the box has left after the others, the gaps and the pads;
  several share it, the last taking the odd pixels. A row of a name and a value at the right edge, or a column with
  buttons at the bottom, on any screen without sizes counted by hand.
- The draw functions of the looks are public: `dgx_ui_draw_box`, `_frame`, `_text`, `_lines`, `_button`, `_input`,
  `_switch`, `_slider`, `_picture`, `_rgb565`. A look in the program's own colours is a constant that lies in flash:
  `static const dgx_ui_look_t mine = {.draw = dgx_ui_draw_button, .params = &my_colours, .fill = -1};`.
- A widget shown with no look, which is never drawn, is told of once a tree in the log, with what to give it.
- Popups one over another: a popup is a tree, and may open its own, up to `DGX_UI_POPUP_DEPTH` (8) over a tree. A
  dialog, a list from it hanging out below it, a question over the list. Each tree is drawn around every popup over
  it; a finger down on a popup or on one over it is theirs, the top one first; keys and letters go to the top, messages
  to every tree. Closing a popup closes all over it. `dgx_ui_popup_open()` returns false when it refuses: the tree
  itself, a tree with a popup of its own, or too deep. In the paint, `popup_cover` became `popup_over`.

## 0.0.1 - 2026-11-17

The first version: a tree of widgets on DGX fed by messages, a painter that writes only what changed, the looks of
the controls, a popup, the touch of DGX-DI.
