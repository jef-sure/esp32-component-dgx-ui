# How it works

*[По-русски](../ru/how-it-works.md)*

This page explains how dgx-ui works: what parts it is made of, and what rules each part keeps. Read it when the
first program runs and you want to know why it is written the way it is. The [Cookbook](cookbook.md) shows the same
things as code, and the [API reference](api.md) lists every call.

## The words of these pages

These pages say some things in words of their own. The usual names:

| Here | Usually | What it is |
| ---- | ------- | ---------- |
| a widget | a widget, a control | a box, a label, a button and so on: a constant `dgx_ui_widget_t` the program writes, and its node in the tree |
| the tree | the widget tree | the widgets of one screen, in an array the program gives |
| the place of a value | a value pointer | `value` of a widget: the program's `int32_t` a slider or a switch shows and sets |
| told | an event, a callback | `on_event()` of the widget called with a `DGX_UI_EVENT_*` |
| take, a message | a message handler | `take()` of a widget offered each message of the queue; `true` claims it |
| sent and forgotten | posted, fire-and-forget | a message put on the queue of the task that owns the display; the sender waits for nothing |
| a look | a renderer and its style | a draw function and its parameters: how a kind of widget is drawn |
| the painter | the renderer | `dgx_ui_paint()`, which draws only what changed |
| a pass | a frame | one `dgx_ui_paint()` |
| laid, the layout | the layout | the boxes worked out of rows, columns and sizes |
| a point | a logical pixel | `unit` pixels of the screen |
| the paper, the ink | the background, the foreground | the colours under a widget and of its text or mark |
| a widget of the program's own | a custom widget | kind `DGX_UI_OWN`, drawn by a look of the program's |
| a description | a layout file | a page in JSON, loaded while the program runs or made C when it is built |
| an appearance | a theme | colours, text styles and looks in JSON, for all the pages |
| a names file | a symbol table | the names a description may use and the C each leads to |
| the builder | the page editor, a GUI builder | `editor/index.html`: the pages of a project edited in a browser |
| the loop | the main loop | the task that owns the display: it takes messages, counts time, paints and waits |

## Everything it has

What the [README](../../README.md#features) says in short, in full. What each part costs is under
[Memory and weight](#memory-and-weight).

- **A tree of widgets** in an array the program gives, and in blocks of 64 past it. What the program says of a
  widget is constant and may lie in flash; the tree keeps 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM a widget.
- **A tree from a description**: the same widgets made while the program runs from a text in JSON, the format the
  builder writes; every pointer is a name of the names file the program gives, and a description reaches nothing
  else. Or the description is made C when the program is built, by a call in the CMakeLists: constants, with no
  loader in the program.
- **The appearance from a description**: the colours by name, the text styles and the looks of all the pages in one
  document of JSON, loaded while the program runs or made C when it is built. A look it names by a kind's word
  restyles every widget of that kind; a night mode is a second table of colours.
- **A description drawn in a browser**: [the preview](../../editor/preview/README.md) is dgx-ui itself built to
  WebAssembly, one file a page loads. It draws a page, an appearance and a names file on a panel of the board's
  size as the board draws them, and gives the loader's verdict on each: the drawing part of the builder.
- **The builder of pages**: [editor/index.html](../../editor/README.md), opened from the disk, opens a project's
  directory, draws its pages by the preview at the board's size and edits their widgets: selected on the panel, set
  by their properties, added, moved, wrapped, with undo; their appearance and names file by forms. Only the files
  edited are saved. Served from a terminal by `tools/dgx_ui_serve.py`, it has the project open at once in any
  browser, VS Code's too; served by `tools/dgx_ui_mcp.py`, it has an agent beside it over MCP. In a project with
  jef-sure/boards, the page of boards holds it. It starts a page from one of eight examples, and
  `dgx_ui_program()` joins the program's part it writes to the component by a line.
- **Pages in Tcl**: with the Tcl of DGX, a page is a script in the words of Tk, `column`, `label`, `scale`,
  `checkbutton`, compiled when the firmware is built and run by the loop of dgx-ui; a page of the builder can be
  loaded by a script and worked by it in place of C: [Pages in Tcl](tk.md).
- **Rows and columns**: a box stacks its children as a column or a row, with a padding and a gap, in points or in
  percent; a child may take all that is left. A point may be a fraction of pixels (`dgx_ui_init16()`, `.unit16`), so
  a page in points grows with its fonts in pt to any display, standing or lying; at a point of a pixel and a half
  pictures and pixel fonts grow with it too (`dgx_ui_pixels_half()`). A look may have a shape
  (`dgx_ui_shape_t`), and a column of it lays its rows within it, as within a ring's inner circle. The layout is
  made again only when the screen, the widgets or their sizes change, and then only what moved is drawn.
- **Messages**: a number of the program's and up to 12 bytes by value, or data by reference. Other tasks send them
  through a queue of FreeRTOS, an interrupt too; every widget is offered a message and catches its own values.
  A ticker sends one every so many milliseconds and keeps at most one of them in the queue.
- **A painter that writes only what changed**, in one batch of DGX, each widget under a clip of its box. A value
  drawn again writes every pixel of its field once, so it does not blink on a display behind a bus; on one of 18 or
  24 bits it is drawn through a buffer of the program's for that.
- **A scrolling box**: a column of children taller than its box, dragged by the finger, kept at the focus by the
  keys, with a bar; when only its offset changed, the rows still seen are moved by the screen where it can.
- **Texts**: one line, or several laid word by word; the font picked from a list so that the text goes in; a text
  too long cut with an ellipsis or scrolled; letters that appear one by one. A text in a handwritten font of DGX,
  of one line or several, written by a pen stroke by stroke.
- **Controls**: a button with a shadow and a pressed face, a button of a picture, a switch, a checkbox, radio
  buttons, a choice drawn as buttons with their texts (`dgx_ui_look_choice`), a slider, a list, a dropdown with its
  list, a field typed into with a blinking caret, pictures and icons of 1, 4 and 8 bits on a display of any depth,
  of RGB565 on one of 16 bits and through the buffer on one of 18 or 24, and a frame of nine pictures. A control
  names its look, so a program carries only the looks it uses.
- **A button in one line**: `DGX_UI_BUTTON("Save", &style, CMD_SAVE)` sends a command, a message the program's loop
  gives to the tree, so one switch serves all the buttons; `DGX_UI_LABEL()` is a label of a constant text in one
  line, and `dgx_ui_enable_tag()` turns every button of a command off and on.
- **Scales** that show a value: a level bar and a ring scale, each with bands of colour, drawn by the library in
  whole pixels, with no memory for pixels. A spinner, an arc that turns by itself for a wait, is the ring's too, and
  so is `dgx_ui_look_ring_dial`: a ring scale with - and + in its gap, its value set by a finger on the ring. A second
  value may stand on either as a dot: the temperature in the room on the dial of the one asked for.
- **Charts**: series of the program's values, lines, smooth curves or bars, over a grid, with the axes' marks and a
  legend of the series' names ([`dgx_ui_chart.h`](api.md#dgx_ui_charth)); the series are the page's, the values the
  program's, pushed in the task that owns the tree, and only the columns a new value takes are drawn again.
- **Icons**: Material Symbols Rounded, filled, by their names, `DGX_UI_ICON_WIFI`; DGX makes a font of only the icons
  the pages and the program name ([`dgx_ui_icons.h`](api.md#dgx_ui_iconsh)).
- **Controls of the program's own**: a widget drawn by the program's look becomes a control when the look names a
  behaviour, what the finger and the keys do with it; the core does the hit, the press, the focus and the click, and
  repeats while it is held. `dgx_ui_mm()` tells how many points a finger needs.
- **A picture for the background**: a function of the program's lays it, and labels, buttons and pictures show it
  around their letters and faces; where it changes, the program says so and only that is drawn again.
- **Pictures from PNG files**: DGX makes them files of pictures when the program is built and lays them in flash, and
  a line of the names file names one for the pages; 1, 4 or 8 bits in the appearance's colours, 16 for a photograph,
  and icons with soft edges, a mask in the ink of a look or 16 bits with their opacity. The builder of pages takes a
  PNG itself.
- **A canvas of a widget's own**: a picture that stays from pass to pass, for a look that only adds to it, a graph
  or digits that morph.
- **Popups** over the tree, one over another: modal, or closed by a finger outside. Pages, each the whole screen,
  one over another, closed by the key back; on a board with the memory, coming by a slide or a crossfade.
- **Input**: a pointer, the keys of a dialog, the buttons of a game pad with a repeat of a held one, code points
  typed; the user's idle, told when nobody has touched the device for a time; the touch of
  [DGX-DI](https://github.com/jef-sure/esp32-component-dgx-di) and its keyboard on the display for a field, through
  `dgx_ui_di.h`, if the program has it.
- **Time only when asked**: a widget that animates asks for time and says when, or is told a tick every so many
  milliseconds (`dgx_ui_tick()`, `"tick_ms"` of a description); an idle interface is a sleeping task, and one that
  scrolls a text sleeps between its steps.
- **A layer in another compositor**: for a program that sends the display its own picture, a game, a map, a
  video, the tree tells the rectangles that changed and draws nothing, and is composed into the program's own strips.
- **Tests on the computer**: the logic draws nothing and calls no function of DGX, so it is tested without a display.

## The parts

| Header | What it is | Calls DGX |
| ------ | ---------- | --------- |
| `dgx_ui.h` | the core: the tree, the layout, the state of widgets, the pointer, the keys, the focus, a popup | no |
| `dgx_ui_text.h` | the text box: a string in the program's buffer, a style, the fonts | no, it reads the sizes of a font |
| `dgx_ui_msg.h` | messages: offering one to the tree, decoders, code points typed | no |
| `dgx_ui_post.h` | sending a message through a queue of FreeRTOS, from an interrupt too | no |
| `dgx_ui_ticker.h` | a message every so many milliseconds | no |
| `dgx_ui_run.h` | the loop of a program of one tree, ready | no |
| `dgx_ui_tcl.h` | pages in the Tcl of DGX, as Tk writes its widgets; only with DGX's `DGX_ENABLE_TCL` | no |
| `dgx_ui_tcl_main.h` | the whole main.c of a program in Tcl of `dgx_ui_tcl_program()` | no |
| `dgx_ui_paint.h` | the painter and the looks: all that draws the widgets | yes |
| `dgx_ui_bands.h` | the tree drawn in memory and sent by the bands of DGX | yes |
| `dgx_ui_chart.h` | a chart with axes and a legend: series of the program's values, drawn by the charts of DGX | yes, through its look |
| `dgx_ui_dropdown.h` | the list of a dropdown, opened as a popup | no |
| `dgx_ui_transition.h` | pages that change by a slide or a crossfade: two pictures of the screen, composed by the painter and sent | yes |
| `dgx_ui_stats.h` | the statistics of painting: a pass measured | no |
| `dgx_ui_load.h` | a tree made from a description in JSON | no |
| `dgx_ui_di.h` | the touch of DGX-DI as the pointer of a tree; only when the program has DGX-DI | no |
| `dgx_ui_appearance.h` | colours, text styles and looks from a description in JSON, one for all the pages | no, but `dgx_ui_pack_screen()`, which packs a colour for a screen |
| `dgx_ui_icons.h` | the icons of the font of icons dgx-ui brings, by their names, strings for a text | no, macros alone |
| `dgx_ui_picture_file.h` | pictures of a file DGX made of PNG files, read where they lie into the widgets' pictures, for the C `dgx_ui_c` makes | yes, DGX's reader of files of pictures |

The core, the text box and the messages draw nothing, so they are tested on a computer without a display.

dgx-ui has no task, no queue and no lock of its own. The task, its queue, the first array of nodes and the buffers of
the texts are the program's. The library allocates blocks of nodes when the program's array is full, and what the
program names: a small screen object for pictures of RGB565, one for pictures of 4 and 8 bits and one for the
strips, each over memory the program gave; a table of 512 bytes for the colours of pictures of 4 and 8 bits and of
canvases; a canvas for a widget with `DGX_UI_CANVAS`; and the line breaks of a text handwritten in several lines.

## One task owns the tree

One task calls everything: it owns the tree as it owns the screen of DGX. No call of dgx-ui may come from another
task, except the sending of a message: `dgx_ui_post()` and its kin.

So a sensor, the network, a key and a timer do not touch widgets. Each sends a message, and the owner's loop offers
it to the widgets:

```c
void owner_loop(dgx_ui_t *ui, dgx_ui_paint_t *paint, QueueHandle_t queue)
{
    for (bool busy = false;;) {
        dgx_ui_msg_t msg;
        TickType_t   wait = busy ? 1 : portMAX_DELAY;
        while (xQueueReceive(queue, &msg, wait) == pdTRUE) {
            wait = 0;
            dgx_ui_take(ui, &msg);
            dgx_ui_msg_done(&msg);
        }
        const uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
        busy               = dgx_ui_time(ui, now);
        busy |= dgx_ui_paint(ui, paint, now);
    }
}
```

`dgx_ui_run()` of `dgx_ui_run.h` is this loop ready, in one call: it adds the page, packs the colours, starts the
program's tickers, and sleeps till the moment a widget asks for, `dgx_ui_wake()`, rather than a tick at a time.
examples/hello runs by it; examples/thin_paint and examples/controls write the loop by hand.

## A widget is two parts

What the program says of a widget is a `dgx_ui_widget_t`: its kind, its sizes, its range, its text box and picture,
its look, its two functions. The library never writes it. It is 60 bytes<!-- sizeof dgx_ui_widget_t --> on a 32-bit chip and lies in flash when it is
`static const`.

What changes while the program runs is a `dgx_ui_node_t`, 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM: a pointer to the widget, the links to its
parent, first child and next sibling, the rectangle it was laid in, and its state.

`dgx_ui_add()` keeps the pointer to the widget and copies nothing. So the widget must live as long as it is in the
tree: a `static const` object, or memory the program owns. A compound literal made inside a function dies with the
function, and the tree would point into its dead stack.

A widget is known by its number: `dgx_ui_add()` returns it, and every call takes `(ui, i)`. The slot of a widget
removed is given to the next one added, so a number kept by the program may come to name another widget. In a tree
where widgets are removed, a number is good for the turn of the loop it was taken in: the program takes it anew at
the start of each turn, by its tag, `dgx_ui_find()`, and keeps none from an earlier turn.

The first nodes are in an array the program gives to `dgx_ui_init()`. When it is full, the library allocates a block of
64 nodes, 1792 bytes<!-- sizeof dgx_ui_node_t * DGX_UI_BLOCK -->, and another when that is full. Nodes do not move.

## The layout

Sizes and places are in points, or in percent. A point is `unit` pixels, given to `dgx_ui_init()`: the same tree fits
a display of another density with another unit. A percent is a share of the parent's box as it is laid, and takes
no unit: it follows the screen's size and its turn.

A box (`DGX_UI_BOX`, and a frame, which is a box with a fill and a border) lays its children:

- with `DGX_UI_COLUMN` one under another, with `DGX_UI_ROW` side by side, `gap` points apart and `pad` points from
  its edges;
- with neither, each child where it asks: `at_x`, `at_y` points from the box's inner edge, or from the far edge when
  negative.

The size of a child is `want_w`, `want_h`. Where one is 0:

| Widget | Width | Height |
| ------ | ----- | ------ |
| a picture, an icon | the picture's | the picture's |
| a widget with a text box | none of its own | its lines times the line of its first font |
| a box, a frame, a control without a text | none of its own | none of its own |

A size the widget has none of is taken across the stacking: the width of the column, or the height of the row.
Along the stacking it stays 0, so a box in a column needs `want_h`, and a label in a row needs `want_w`, or the
flag `DGX_UI_REST`. The flag
`DGX_UI_STRETCH` makes a child as wide as its column or as high as its row whatever its own size.

In a box of neither flag a child with no size of its own takes the box from where it asks to the opposite edge. In a
column `at_x` moves a child across it as well, and in a row `at_y`.

A child with the flag `DGX_UI_REST` takes, along the stacking, all the box has left after the other children, the
gaps and the pads; several such children share it equally, the last taking the odd pixels. A row of a name and a value, or a column of a title, a
content and buttons at the bottom, then needs no exact sizes and fits a screen of any width.

Each of these numbers may be a percent instead, by its flag (`DGX_UI_PERCENT_W`, `_H`, `_X`, `_Y`, and a box's
`_PAD`, `_GAP`):

- a size along a row or a column: a percent of what the children share, the inside less the gaps, taken by running
  totals so that two of 50 % fill a row exactly; a child of `DGX_UI_REST` takes what the points and the percents
  leave;
- a size across, a place, and both ways in a box of neither: a percent of the inside;
- a pad: of the box's width, on all four sides; a gap: of the inside along the stacking.

Points are for what should look the same size on every board, percents for a share of the screen. A program for
several boards gets its unit from the board when it is built, as the fonts do:
[One tree on every board](cookbook.md#one-tree-on-every-board).

A hidden widget takes no place. A widget is drawn and hit only within its parent's box: what of it lies outside,
because it is laid larger than the box or put out of it by `at_x` and `at_y`, is cut off.

The tree is laid again:

1. before it is first drawn;
2. when the screen changed its size or its orientation: the painter compares them at every pass;
3. when a widget was added, removed, shown or hidden;
4. when the program asks: `dgx_ui_relayout()`, after it changed a widget it keeps in its own RAM.

A change only marks the tree. The layout runs once, before the next drawing or the next hit of the pointer. A widget
that moved, came or changed its size is drawn whole. Its parent fills only what its children do not cover, and the
children that stayed where they were are not drawn again. After a turn of the screen everything is drawn.

## State and events

The state of a widget is four bits: hidden, disabled, focused, pressed. The value of a control is not in the tree:
it lives in a variable of the program's that the widget names, `.value = &volume`. A node keeps the bits as they are,
`state`, and the bits and the value as they were last drawn, `state_drawn`. At the start of every pass the painter
looks at the variables, and it draws a widget when what it drew differs from what is there. So the program writes a
value into its own memory and the next pass shows it; filling the variables at the start is loading the settings, and
writing them out is saving them. Only the task that owns the tree writes them; another task sends a message.

Anybody may change the state through the calls: the pointer, a key, the program, a message.
A value or a state set to what it was is not drawn again: the painter compares the state as it is with the state
as last drawn (only the picked row of a list is written again by `dgx_ui_set_value()`, which brings its window to
the pick). `dgx_ui_show()` compares by itself and changes nothing when the widget is shown or hidden already, and
`dgx_ui_text_printf()` does for a text box of up to 256 bytes; a longer one is taken as changed every time.

A widget's `on_event()` is told what the user did: `DGX_UI_EVENT_ACTIVATED`, `DGX_UI_EVENT_CHANGED`, `DGX_UI_EVENT_FOCUS`, `DGX_UI_EVENT_BACK`,
`DGX_UI_EVENT_EDIT`. A value, a state or a text the program sets tells it nothing. Take a thermostat: its set point comes
by a message from the network, and `on(DGX_UI_EVENT_CHANGED)` sends the user's new set point to the network. If the
message's value told `on_event()` too, the program would send it back to where it came from.

What else comes to `on_event()`: `DGX_UI_EVENT_FOCUS` when the program gives the widget the focus by `dgx_ui_focus()`;
`DGX_UI_EVENT_BACK` to the root of a page or a popup the program closes by `dgx_ui_page_back()` or `dgx_ui_popup_back()`;
`DGX_UI_EVENT_NO_MEMORY` from the painter, when a canvas of the widget got no memory; and what a widget of the program's
own tells by `dgx_ui_set_value_as_user()` and `dgx_ui_tell()`, which are made for it.

For the same reason a button the program set to pressed is drawn pressed and activates nothing: a hardware "OK"
held down may show on the screen's "OK" without pressing it.

## Messages

A message is a number of the program's and data: up to 12 bytes by value, or a pointer and a size by reference. It is
20 bytes<!-- sizeof dgx_ui_msg_t -->, the item of the program's queue. dgx-ui reserves no number and gives none a meaning.

`dgx_ui_take()` offers a message to every widget in the order of the tree, parents before children, the hidden ones
too, so that they are fresh when shown; then to the widgets of an open popup. A widget's `take()` returns `true` to
claim the message, and the walk stops there. `dgx_ui_take()` returns whether a widget claimed it; an unclaimed
message is the program's.

Return `true` only for a message meant for one widget. Take a CO2 value shown twice, as a large number and as a small
graph: if the number's `take()` returned `true`, the graph would never get the value. A value several widgets may
show is read and left unclaimed: `false`.

Data by reference belongs to the message from the sending until `dgx_ui_msg_done()`, which calls the sender's `done()`
once, in the owner's task. The loop calls `dgx_ui_msg_done()` once for every message. A widget that needs the data
after the walk calls `dgx_ui_msg_keep()` in its `take()`: it gets a copy of the message, the loop's
`dgx_ui_msg_done()` then does nothing, and the widget calls it on its copy when it is done. Keeping claims the
message: the walk stops there, and one widget keeps a message at most.

Sending never waits. When the queue is full the message is lost and the call returns `false`; for data by reference
`done()` is not called then, and the data is still the sender's.

A ticker is a timer that sends a message every so many milliseconds. It sends the next only after the one before was
done with, so however long the owner is busy, at most one tick lies in the queue.

## Time

Nothing runs by itself. A look that animates returns `true` from its drawing, `dgx_ui_paint()` returns `true`
then, and the loop comes back after one tick of FreeRTOS. A look works out where its animation stands from the
time it is given, not from the number of calls, so a pass missed does not stretch it.

`dgx_ui_time()` is the time step of the logic: a held key repeats there. Four keys repeat: next, previous, more and
less. It returns `true` while one of them is held.

A look that knows when it wants its time names the moment, and `dgx_ui_wake()` gives the loop the soonest of them:
a loop that waits so long, and not a tick, sleeps between the steps of a scrolling text. See
[A loop that sleeps till the next moment](cookbook.md#a-loop-that-sleeps-till-the-next-moment).

What a pass costs, the program learns by calling `dgx_ui_paint_measured()` in the place of `dgx_ui_paint()`: the
passes, their time, the looks' share and the slowest draw are counted into a struct of its own. See
[How long a pass takes](cookbook.md#how-long-a-pass-takes).

Slow things that change with time, a clock or the frames of an icon, are better driven by a ticker's message than by
asking for time: then the task sleeps between them.

## The painter

`dgx_ui_paint()` walks the tree, parents before children, in one batch of DGX. It goes down only into the parts of
the tree where something changed, so a pass over a large tree with one new value costs little. A widget is drawn when:

- its state differs from the state as drawn;
- its content changed: a text, a picture's value;
- it is to be drawn whole: the first time, after it moved, when its parent is drawn whole, when the program asked by
  `dgx_ui_redraw()`;
- its look asked for time.

For each such widget the clip of the screen is set to its box, and its look draws. When the pass ends, the screen has
the clip it had before.

**The paper.** A widget is told the colour that lies under it: the fill of the nearest widget above it that has one
(a frame), or the background. A label drawn on a frame fills its field with the frame's fill by itself. The
background is a colour, or a picture the program draws by a function of its own: then a label over it shows the
picture between its letters, and a frame still shows its fill. See
[A picture under the widgets](cookbook.md#a-picture-under-the-widgets).

**Every pixel once.** A look writes each pixel of what it draws once. A text is set in a field of DGX: the letters
and the paper around them go out in one pass, so a shorter text leaves nothing of a longer one and nothing blinks. A
picture of 1 bit is drawn opaque. A box or a frame that stacks its children fills only what they do not cover: its
pads, its gaps and what is left after the last child. So a widget hidden, shown or added does not blink either. This
holds for a 16-bit display behind a bus. A box whose children sit where they ask may have them overlap: it is filled
whole, and its children draw over it.

**Displays of 18 and 24 bits.** Behind a bus such a display fills the field of a text before it writes the letters, so
a text drawn straight blinks. There the program gives the painter a buffer and names `dgx_ui_strips`: every widget
without children is drawn in the buffer and sent strip by strip, every pixel once. On a display of 16 bits the
strips take a widget only where it lies on a drawn background. See
[A display of 18 or 24 bits](cookbook.md#a-display-of-18-or-24-bits).

**Covers.** Rectangles may lie over a tree: the popups open over it, and the band of DGX-DI's keyboard, which the
program gives as `cover`. A widget partly under them is drawn in the parts that show, the clip set to each part in turn. One
wholly under them is not drawn and keeps its marks, so a text changed under a popup is drawn right when the popup
closes. Where a cover was and is no more, the painter composes the tree again, and leaves to its walk every widget
the walk will draw anyway, one that changed while it was covered: that widget is drawn whole, once.

**Moved, not drawn.** A scrolling box whose offset alone changed is not drawn again: the rows still seen are moved
on the screen by DGX's `dgx_scroll_no_fill()`, and only the rows that came in, the bar and the children that changed
of their own are drawn. A screen that is read moves any rectangle in its memory; a panel behind a bus moves only by its
own scroll, along its long side, under a box as wide as the screen, one such area at a time, which the painter lets go
when the box that holds it goes. Where nothing can move the box is drawn again whole: the same picture, at the cost of
drawing it. See [A scrolling box](api.md#a-scrolling-box).

**Composing.** `dgx_ui_paint_area()` draws a rectangle of the screen from the root down: the background, then every
widget that meets it, whole, under a clip. With `ox`, `oy` the screen may be a small buffer that holds a strip of the
rectangle.

## Looks

A look is how a kind of widget is drawn: a function, its parameters, and the colour it leaves under its children.
Colours are indices of a table the program gives the painter, packed for the screen by `dgx_screen_rgb()`. Another
table is the whole interface in other colours: a night mode is one assignment and a redraw of the root.

A box, a frame and a label have a look when theirs is `NULL`. A control names its look: `.look = &dgx_ui_look_button`.
A control with no look is not drawn, and the painter says so once in the log.
A look that no widget names is not in the program, so a clock of labels does not carry the button, the slider and the
text of several lines.

A look in the program's own colours is a constant of the library's drawing function and parameters of its own:
`{.draw = dgx_ui_draw_button, .params = &my_colours, .fill = DGX_UI_PAPER}`.

A look may also name a behaviour: four functions for the finger going down, moving and going up, and for a key. A
widget of the program's own kind, `DGX_UI_OWN`, drawn by such a look is a control: the core hits it, presses it,
focuses it and tells a click as it does for its own kinds, and calls the behaviour for the rest. Without a
behaviour such a widget is only drawn. See
[A widget of your own that the finger and the keys work](cookbook.md#a-widget-of-your-own-that-the-finger-and-the-keys-work).

The looks of the library draw the whole box of the widget in its state as it is, and keep no memory of their own.
A look that does remember what it drew stores it only in the last part of a pass: see
[A look of your own](cookbook.md#a-look-of-your-own).

A program that sends the display its own picture need not let the painter write at all. `dgx_ui_paint_changes()` makes
the same pass and only tells the rectangles that changed, and `dgx_ui_paint_area_to()` composes any rectangle of the
tree into the program's own strip or frame: see
[The tree as a layer in another compositor's strips](cookbook.md#the-tree-as-a-layer-in-another-compositors-strips).

## Texts

A text box holds the program's buffer for the string, the number of lines it shows and a style. A style lists its
fonts, `fonts`: the variants the text may be drawn in, the best first. The painter takes the first variant the text goes into
whole; when none does, the one that shows the most letters.

A label draws one line: the text in a field as wide as the widget, a text too long cut with an ellipsis. The look
`dgx_ui_look_lines` lays the text into the lines of the box word by word; a text too long is cut in its last line, or,
when its style says it is important, scrolls a line up every `scroll_ms`. Letters may appear one by one, each where it
will stand.

A variant of a handwritten font of DGX that names the library's handwriting is written by a pen in a label: at the
height the variant gives, narrowed to go in, its letters coming stroke by stroke. In several lines it is written by
the look `dgx_ui_look_hand_lines`, line after line. A text in a later variant stands on
the base line of the first. See [A handwritten text](cookbook.md#a-handwritten-text).

The look of lines keeps no table of lines: the text is laid again when it is drawn. Handwritten lines keep their
breaks with the paint, 12 bytes and 8 a line, and are laid again when the text, its width or its variant changes.

## Input

**The pointer.** The program gives `dgx_ui_pointer()` where the finger is and whether it went down or up. The deepest
widget under the finger that answers a pointer is pressed at once and takes the focus. A slider follows the finger,
and so does the pick of a list, and a list of more rows than it takes scrolls; a button, a switch, a radio button, a row of a list
and a dropdown are clicked when the finger is let go within `DGX_UI_CLICK_MS` and was neither swiped nor dragged; a
finger that went down between two rows of a list clicks none. A disabled or hidden widget is not hit.

**Keys.** `dgx_ui_key()` takes the keys of a dialog: next and previous move the focus (in a list, the rows first),
activate presses the focused one, more and less move a slider or a switch. Back no widget of the library takes: it
closes the page or the dropdown's list on top, a popup opened with `DGX_UI_POPUP_BACK`, and is the program's
otherwise. `dgx_ui_buttons()` takes the buttons held now, as bits of a game pad, and makes keys of them; a held
next, previous, more or less repeats after 500 ms, every 100 ms. A button of `DGX_UI_REPEAT` repeats the same way
while the finger holds it, or the key that activates: a stepper's "+".

**Typing.** `dgx_ui_typed()` gives code points to the focused field: characters, erase, done and cancel, as the
keyboard of DGX-DI types them.

**What shows it.** The looks of the library show a value, the focus and a finger each in its own way: a value in
colour 3 of the table; the focus by a frame of a point round the widget, or by a hollow knob, in colour 1; a finger
by another colour of the face or of the inside of a mark, or by a wider knob. While a modal popup lies over a tree,
that tree shows no focus: the keys go to the popup, and the mark is back when it closes. See
[A value, the focus and a finger](api.md#a-value-the-focus-and-a-finger).

**Touch.** `dgx_ui_di.h` gives the first finger of DGX-DI's pointer to the tree and sorts the gestures. While a widget
holds the finger, a plain swipe and a long press are its own. A swipe from an edge is the program's, unless the widget
is dragged: a slider at the left edge is dragged to the right without opening a side panel.

## A popup

A popup is the only thing that lies over other widgets. It is a tree of its own, laid in its rectangle and drawn over
the tree, which is drawn around it. The pointer and the keys go to it first; a finger that goes down inside it is the
popup's or nobody's. A modal popup takes everything; one with `DGX_UI_POPUP_CLOSE_OUTSIDE` is closed by a finger
outside it. Messages go to every tree.

A popup is a tree, so it may have a popup of its own: a list of choices opened from a dialog, a question asked over
it. Up to `DGX_UI_POPUP_DEPTH`, 8, popups stand one over another. An upper one may hang out of the one under it; each
tree is drawn around every popup over it. The finger and the keys go to the top one first. Closing a popup closes
every popup over it. The list of a dropdown is such a popup, opened by `dgx_ui_dropdown_open()`.

A page is a popup on the whole screen that the key back closes: `dgx_ui_page_open()` and `dgx_ui_page_back()` keep
a stack of them, and a page's root is told `DGX_UI_EVENT_BACK` before it goes. See
[Pages and "back"](cookbook.md#pages-and-back). On a board with memory for two pictures of the screen a page may
come by a slide or a crossfade: [Pages that slide](cookbook.md#pages-that-slide).

The pages need not take the whole screen: the first tree names one of its widgets, and the pages lie over its box,
while the rest, a bar with a clock or tabs, stays on the screen and takes the finger. See
[A bar over the pages](cookbook.md#a-bar-over-the-pages).

The root of a tree is told when the tree comes to the screen and when it leaves it, `DGX_UI_EVENT_SHOWN` and
`DGX_UI_EVENT_COVERED`, in turn: a page keeps its ticker or the poll of a sensor only while it is seen. Only a page
covers; a dialog or a list leaves the tree under it seen. See
[A page that works only while it is seen](cookbook.md#a-page-that-works-only-while-it-is-seen).

## Memory and weight

| What | Size on a 32-bit chip |
| ---- | --------------------- |
| a widget, constant | 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash |
| its node | 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM |
| the value of a control | an `int32_t` of the program's, 4 bytes of RAM |
| a block of 64 nodes, when the program's array is full | 1792 bytes<!-- sizeof dgx_ui_node_t * DGX_UI_BLOCK --> |
| a message | 20 bytes<!-- sizeof dgx_ui_msg_t --> |
| a text box | 28 bytes<!-- sizeof dgx_ui_textbox_t --> and the program's buffer |
| a tree, `dgx_ui_t` | 108 bytes<!-- sizeof dgx_ui_t --> |
| the code of the smallest program, one label fed by a message | about 8 KB |
| the library's own RAM | pointers of 4 bytes, through which a program reaches only what it names: five in the program of Getting started, 20 bytes (a text set, the place of pages, and three for the loop's `dgx_ui_time()`: the key's repeat, the finger's, the user's idle); a few more with keys, popups and input; and a byte in a look that warns once in the log |
| the keys and the focus, when the program gives the tree keys or buttons | about 1.5 KB |
| the roots told when their trees come to the screen and leave it, when the program opens a popup | about 0.65 KB |
| the look of several lines, when named | about 2.5 KB |
| a variant of a font | 20 bytes<!-- sizeof dgx_ui_font_variant_t --> |
| handwriting, when a variant names it | about 1.8 KB, and 35 KB of DGX and C's mathematics with its font |
| handwriting in several lines, when a widget names its look | about 3.9 KB more, and 12 bytes and 8 a line of RAM a widget |
| a tree from a description in JSON, when the program loads one | about 8 KB, and in RAM the widgets it describes, 60 bytes<!-- sizeof dgx_ui_widget_t --> each beside their nodes, with their texts |
| the statistics of painting, when the program names them | about 1.8 KB for the measured pass and its line, and 104 bytes<!-- sizeof dgx_ui_paint_stats_t --> of the program's RAM |
| a picture button, when a widget names the look | about 0.8 KB beside buttons with a text and pictures; 2.8 KB in a program with no picture yet, the drawing of pictures coming with it |
| a level bar, when a widget names the look | about 1.1 KB |
| a ring scale, when a widget names the look | about 4.7 KB |
| a mark on a ring scale, when a widget has one | about 1.4 KB |
| soft edges of a ring scale, when its look names them | about 2.7 KB |
| a checkbox or radio buttons, when a widget names the look | about 2.2 KB for a checkbox, 2 KB for radio buttons; both, 2.4 KB |
| the frame of the focus, once in a program that names the look of a button, a dropdown, a radio button or a checkbox | about 0.5 KB |
| drawing through the buffer for a display of 18 or 24 bits, when the program names it | about 0.6 KB, and 5 KB of DGX |
| a picture for the background, when the program sets one | about 0.5 KB |
| a canvas, when a widget has one | about 1.7 KB, a byte of RAM a pixel of its box, and a table of 512 bytes once |
| `dgx_ui_paint_changes()`, when the program calls it | about 0.7 KB |
| drawing by the bands of DGX, when the program names it | about 14 KB with DGX's bands and virtual screens, in a program that has neither yet |
| transitions between pages, when the program names them | about 2.6 KB and 4.9 KB of DGX, two pictures of the screen in RAM, and DGX's virtual screens, 21 KB, if the program has them not yet |
| colours, text styles and looks from a description, when the program loads one | about 5 KB over the loader of trees |
| a tree made C when the program is built | no code of dgx-ui: its widgets, 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash each |
| pictures from PNG files, when a names file names one | about 2.2 KB, and 40 bytes of RAM a picture of 1, 4 or 8 bits, 20 of 16 |
| pictures with soft edges, when a widget names their look | about 0.75 KB, and about 5 KB of DGX's drawing of pictures in a program that draws none yet |
| a spinner, when a widget names the look | about 4.5 KB; 1.5 KB beside a ring scale |
| a chart, when a widget names the look | about 3.1 KB, and in a program that draws no shape of DGX yet about 20 KB of DGX's charts and shapes and 5.8 KB of C's mathematics: 29 KB in all in the Dashboard example on an ESP32 |
| a field's blinking caret, in a program with a field | about 0.4 KB |
| a frame of nine pictures, when a look names it | about 2.4 KB |
| a scrolling box, when a widget names the look | about 5.8 KB |
| pictures of RGB565 and the frame of nine pictures on a display of 18 or 24 bits, when the program names their strips | about 1.4 KB |
| the hatch of a display of one bit, with a driver of DGX for one | about 0.3 KB |
| a pass that draws nothing, of a tree of a hundred widgets, half of them controls with values | about 20 microseconds on an ESP32 at 240 MHz, 6 on an ESP32-P4 at 400 MHz; nearly all of it the look at the values |

No memory is taken for pixels: everything is drawn straight on the display. Two things go through a buffer the
program gives the painter: a picture of 4 or 8 bits, a row of the picture at least; and, when the program names the
strips, the widgets of a display of 18 or 24 bits, and on 16 bits those on a drawn background: a row of the widest
widget at least. And a widget with the flag
`DGX_UI_CANVAS` keeps a picture of its own between passes: a byte for each pixel of its box.

## Tests on the computer

The tests of the repository run on a computer with the sanitizers of the compiler: `make -C test/host`. The painter is
tested on a model of a 16-bit display behind a bus that counts how many times each pixel is written, so "every pixel
once" is a test and not a promise.

A program can test its own interface the same way: build its tree, send it messages and pointer events, and look at
the states, with no display at all.
