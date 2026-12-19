# dgx-ui

*[По-русски: README-ru.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/README-ru.md)*

dgx-ui is a widget toolkit for ESP32 displays, built on [DGX](https://github.com/jef-sure/esp32-component-dgx). Pages
of widgets in rows and columns: buttons, switches, sliders, steppers, lists, dropdowns, fields with a keyboard,
pictures and handwritten text; popups, pages that slide and "back"; a finger, the keys of the board or a knob move the
focus; appearances in JSON, a night mode by another table of colours. Values come as messages from other tasks, and
the display is written only where something changed. It needs no memory for pixels: a widget is 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM
and 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash, and it draws straight on the display.

![A value in a frame, a clock and a note under it](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/first.png)
![A settings screen: a slider, two switches, an icon, two buttons](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/settings.png)

The pictures of these pages are drawn by dgx-ui itself, on a virtual screen of DGX on a computer.

The shortest way in is [the beginner's guide](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/beginners-guide.md): a clock on a board from an empty folder,
its page made in a builder in the browser, with an agent or by hand, and the display and the touch set up by
[boards](https://github.com/jef-sure/esp32-component-boards) in one line.

These pages say some things in words of their own, "a look", "the painter", "told"; their usual names are in
[The words of these pages](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/how-it-works.md#the-words-of-these-pages).

## Pages to start from

The builder of pages offers these pages to start a page of your own from, each a whole project of boards and dgx-ui
that builds as it is: the page, its appearance, its fonts and its program's part. Its pictures are drawn by dgx-ui, as
the program draws them on the computer.

| The page | The example |
| --- | --- |
| ![The example Clock](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-clock.png) | [Clock](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/clock/README.md): the time in large digits, the date, a bar that fills with the seconds |
| ![The example Clock from the network](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-clock_net.png) | [Clock from the network](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/clock_net/README.md): the same clock set from the network, which a phone gives the board once by [board-setup](https://components.espressif.com/components/jef-sure/board-setup) |
| ![The example Controls](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-controls_page.png) | [Controls](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/controls_page/README.md): a switch, a slider, a stepper and one of three; each tells the program what the finger did |
| ![The example Settings](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-settings.png) | [Settings](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/settings/README.md): rows that scroll under a finger, their values kept in flash over a restart |
| ![The example Thermostat](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-thermostat.png) | [Thermostat](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/thermostat/README.md): a dial of the temperature wanted, the room's inside it, its - and + in the ring |
| ![The example Dashboard](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-dashboard.png) | [Dashboard](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/dashboard/README.md): four numbers at a glance, the first with a graph drawn a column at a time |
| ![The example Menu with pages](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.1.19/docs/images/example-menu.png) | [Menu with pages](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/menu/README.md): six buttons of pictures; one opens a second page, and its < returns |

## Documentation

| Page | What it holds |
| ---- | ------------- |
| [The beginner's guide](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/beginners-guide.md) | a clock on a board from an empty folder: the pages made with an agent first, then by hand; the program, Wi-Fi, a page of settings and a sensor |
| [Getting started](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/getting-started.md) | adding the component, the first program piece by piece, building for a chip and for the computer |
| [How it works](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/how-it-works.md) | the tree, the layout, state and events, messages, time, the painter and the looks, memory |
| [Cookbook](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/cookbook.md) | recipes: a value from a task, a clock, buttons, a slider, a list, a dropdown, an icon, pictures, from PNG files too, and a frame of nine of them, texts of several lines, a page that scrolls, a handwritten text, colours of your own, popups and pages, keys and touch, a field and a keyboard, pages and appearances from descriptions, a look and a control of your own, a display of 18 or 24 bits, a monochrome screen, the tree as a layer in another compositor's strips; most with a picture drawn by the recipe's own code |
| [API reference](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/api.md) | every type, function and constant, by header |
| [The builder of pages](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/editor/README.md) | a project's pages edited in a browser, drawn as the board draws them: opening a project, the panel, the properties, the appearance and the names file by forms, saving, an agent beside it, in another page |
| [The preview](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/editor/preview/README.md) | a description drawn in a browser as the board draws it: the page to try it by hand, the calls for a page that edits descriptions |

Examples, each for a CYD board and for a window on the computer: [hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/hello/main/main.c), a text and a
count another task sends once a second, in fonts DGX ships, the one to start a project of your own from;
[thin_paint](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/thin_paint/main/thin_paint.c), a value sent by a task and a clock;
[controls](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/examples/controls/main/controls.c), a button with a popup, a switch, a dropdown, a slider and two fields,
a code and a PIN shown as stars, each edited in a strip over a keypad of DGX-DI; worked by a finger and by the keys,
on a board taken from [boards](https://github.com/jef-sure/esp32-component-boards). The list of changes is in
[CHANGES.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/CHANGES.md).

## Quick start

In `main/idf_component.yml` of the project:

```yaml
dependencies:
  jef-sure/dgx-ui: "^0.1.19"
```

or `idf.py add-dependency "jef-sure/dgx-ui^0.1.19"`, which writes that line.

It needs ESP-IDF 5.2 or later and DGX 0.12.21 or a later 0.12; DGX comes by itself, from the registry. Start with
[Getting started](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/getting-started.md): a round CO2 scale fed by an SCD41 sensor from a task of its own,
on a board or in a window on the computer.

The fonts DGX ships, as hello's, are ready and need nothing more. A font with soft edges, made at build time from a face
of the computer, as thin_paint and controls have, needs FreeType and fontconfig on the build machine: see
[Letters with soft edges](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/cookbook.md#letters-with-soft-edges).

A program of dgx-ui in short: a value a task sends, a label that takes it, and `dgx_ui_run()`, the loop of the task
that owns the display, in one call. What that loop does inside, and how a program writes it by hand, is told in
[How it works](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/docs/en/how-it-works.md#one-task-owns-the-tree).

```c
#include "dgx_ui_post.h"
#include "dgx_ui_run.h"
#include "dgx_ui_text.h"
#include "fonts/DejaVuSansBook32.h" /* a font DGX ships */

enum { MSG_CO2 = 1 };
typedef struct { int16_t ppm; } co2_t;
DGX_UI_MESSAGE(co2, MSG_CO2, co2_t) /* gives msg_post_co2() and msg_decode_co2() */

/* the label catches its own value from the messages */
static bool co2_take(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    co2_t c;
    if (msg_decode_co2(msg, &c) == ESP_OK) dgx_ui_text_printf(ui, i, "CO2 %d ppm", c.ppm);
    return false;
}

/* the text: its font, its buffer, and the box over them */
static const dgx_ui_font_variant_t font     = {.font = &DejaVuSansBook32};
static const dgx_ui_text_style_t   co2_style = {.fonts = &font, .count = 1};
static char                        co2_buf[16];
static dgx_ui_textbox_t            co2_box;

/* the widgets, constants in flash, and the page that adds them */
static const dgx_ui_widget_t root_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 4};
static const dgx_ui_widget_t co2_w  = {.kind = DGX_UI_LABEL, .text = &co2_box, .take = co2_take};

static int page_add(dgx_ui_t *ui, int parent)
{
    const int root = dgx_ui_add(ui, parent, &root_w);
    dgx_ui_add(ui, root, &co2_w);
    return root;
}

/* any task: the value posted as a message; the task does not wait for it */
static void sensor_task(void *queue)
{
    for (;;) {
        const co2_t c = {.ppm = read_co2()};
        msg_post_co2(queue, &c);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* the page is added: the sensor's task is given the loop's queue */
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    xTaskCreate(sensor_task, "co2", 4096, queue, 4, NULL);
}

void app_main(void)
{
    dgx_screen_t  *scr      = display_init(); /* the display of DGX: examples/hello sets one up, boards in one line */
    const uint32_t colors[] = {dgx_screen_rgb(scr, 0, 0, 0), dgx_screen_rgb(scr, 220, 220, 220)}; /* the paper, the ink */
    dgx_ui_textbox_init(&co2_box, co2_buf, sizeof co2_buf, 1, &co2_style);
    /* the task that owns the display: asleep while nothing changes, it draws only what changed */
    dgx_ui_run(&(dgx_ui_run_t){.scr = scr, .colors = colors, .color_count = 2, .page = page_add, .started = started});
}
```

## What is in it

- **A tree of widgets** in an array the program gives, and in blocks of 64 past it. What the program says of a
  widget is constant and may lie in flash; the tree keeps 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM a widget.
- **A tree from a description**: the same widgets made while the program runs from a text in JSON, the format a
  builder writes; every pointer is a name of tables the program gives, and a description reaches nothing else.
  Or the description is made C when the program is built, by a call in the CMakeLists: constants, with no loader
  in the program.
- **The appearance from a description**: the colours by name, the text styles and the looks of all the pages in one
  document of JSON, loaded while the program runs or made C when it is built. A look it names by a kind's word
  restyles every widget of that kind.
- **A description drawn in a browser**: [the preview](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/editor/preview/README.md) is dgx-ui itself built to
  WebAssembly, one file a page loads. It draws a page, an appearance and a names file on a panel of the board's
  size as the board draws them, and gives the loader's verdict on each: the drawing part of a builder.
- **A builder of pages**: [editor/index.html](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/editor/README.md), opened from the disk, opens a project's directory,
  draws its pages by the preview at the board's size and edits their widgets: selected on the panel, set by their
  properties, added, moved, wrapped, with undo; their appearance and names file by forms. Only the files edited are
  saved. Served from a terminal by `tools/dgx_ui_serve.py`, it has the project open at once in any browser, VS Code's
  too; served by `tools/dgx_ui_mcp.py`, it has an agent beside it over MCP. In a project with jef-sure/boards, the
  page of boards holds it.
- **Rows and columns**: a box stacks its children as a column or a row, with a padding and a gap, in points that are
  so many pixels or in percent; a child may take all that is left. The layout is made again only when the screen, the widgets or
  their sizes change, and then only what moved is drawn.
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
  buttons, a slider, a list, a dropdown with its list, a field typed into with a blinking caret, pictures and icons
  of 1, 4 and 8 bits on a display of any depth, of RGB565 on one of 16 bits and through the buffer on one of 18 or
  24, and a frame of nine pictures. A control names its look, so a program carries only the looks it uses.
- **A button in one line**: `DGX_UI_BUTTON("Save", &style, CMD_SAVE)` sends a command, a message the program's loop
  gives to the tree, so one switch serves all the buttons; `DGX_UI_LABEL()` is a label of a constant text in one
  line, and `dgx_ui_enable_tag()` turns every button of a command off and on.
- **Scales** that show a value: a level bar and a ring scale, each with bands of colour, drawn by the library in
  whole pixels, with no memory for pixels. A spinner, an arc that turns by itself for a wait, is the ring's too.
- **Controls of the program's own**: a widget drawn by the program's look becomes a control when the look names a
  behaviour, what the finger and the keys do with it; the core does the hit, the press, the focus and the click.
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
  [DGX-DI](https://github.com/jef-sure/esp32-component-dgx-di) and its keyboard on the display for a field, through a
  header, if the program has it.
- **Time only when asked**: a widget that animates asks for time and says when; an idle interface is a sleeping
  task, and one that scrolls a text sleeps between its steps.
- **A layer in another compositor**: for a program that sends the display its own picture, a game, a map, a
  video, the tree tells the rectangles that changed and draws nothing, and is composed into the program's own strips.
- **Tests on the computer**: the logic draws nothing and calls no function of DGX, so it is tested without a display.

## With LVGL

Where a page needs tables, charts with axes and legends, or long texts to edit,
[DGX-LVGL](https://github.com/jef-sure/esp32-component-dgx-lvgl) puts LVGL on the same displays.

## How light

Measured on an ESP32 with ESP-IDF 5.5.4, the smallest program, hello: a label and a count fed by a message:

| | |
| --- | --- |
| code of dgx-ui in the program | about 10 KB |
| RAM of dgx-ui itself | a few pointers of 4 bytes: 24 bytes in hello |
| a widget | 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM and 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash |
| a message | 20 bytes<!-- sizeof dgx_ui_msg_t --> |
| the keys and the focus, when the program gives the tree keys or buttons | about 1.5 KB more |
| the look of several lines, when a widget names it | about 2.5 KB more |
| handwriting, when a variant of a font names it | about 1.8 KB more, and 35 KB of DGX and C's mathematics with its font |
| handwriting in several lines, when a widget names its look | about 3.9 KB more |
| drawing through the buffer for a display of 18 or 24 bits, when the program names it | about 0.6 KB more, and 5 KB of DGX |
| a picture for the background, when the program sets one | about 0.5 KB more |
| a canvas, when a widget has one | about 1.7 KB more, a byte of RAM a pixel of its box, and a table of 512 bytes once |
| `dgx_ui_paint_changes()`, when the program calls it | about 0.6 KB more |
| transitions between pages, when the program names them | about 2.6 KB more and 4.9 KB of DGX, two pictures of the screen in RAM, and DGX's virtual screens, 21 KB, if the program has them not yet |
| the statistics of painting, when the program names them | about 1.8 KB more |
| a tree from a description in JSON, when the program loads one | about 8 KB more |
| colours, text styles and looks from a description, when the program loads one | about 5 KB more over the loader of trees |
| the same tree made C when the program is built | no code of dgx-ui: its widgets, 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash each |
| a button of a picture, when a widget names the look | about 0.8 KB more beside buttons with a text and pictures; 2.8 KB in a program with no picture yet, the drawing of pictures coming with it |
| pictures from PNG files, when a names file names one | about 2.2 KB more, and 40 bytes of RAM a picture of 1, 4 or 8 bits, 20 of 16 |
| pictures with soft edges, when a widget names their look | about 0.75 KB more, and about 5 KB of DGX's drawing of pictures in a program that draws none yet |
| a level bar, when a widget names the look | about 0.9 KB more |
| a ring scale, when a widget names the look | about 3.8 KB more |
| soft edges of a ring scale, when its look names them | about 1.7 KB more |
| a spinner, when a widget names the look | about 3.4 KB more; 0.9 KB beside a ring scale |
| a checkbox or radio buttons, when a widget names the look | about 1.9 KB more for a checkbox, 1.7 KB for radio buttons; both, 2.1 KB |
| the frame of the focus, once in a program that names the look of a button, a dropdown, a radio button or a checkbox | about 0.5 KB more |
| a field's blinking caret, in a program with a field | about 0.4 KB more |
| a frame of nine pictures, when a look names it | about 2.4 KB more |
| a scrolling box, when a widget names the look | about 5.8 KB more |
| pictures of RGB565 and the frame of nine pictures on a display of 18 or 24 bits, when the program names their strips | about 1.4 KB more |
| the hatch of a display of one bit, with a driver of DGX for one | about 0.3 KB more |

## Status

Version 0.1.19. The [ESP Component Registry](https://components.espressif.com/components/jef-sure/dgx-ui) has it as
`jef-sure/dgx-ui`, at 0.1.19: the registry gets a version when a stretch of work is finished. Its API is fixed since 0.1.0: one that would break a program is 0.2, and 0.1 only mends and adds. What it has is listed under [What is in it](#what-is-in-it), where LVGL comes in under
[With LVGL](#with-lvgl).

## License

MIT, see [LICENSE](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/LICENSE). The font of the icons, `icons/`, is Material
Symbols of Google under the Apache License 2.0: [icons/README.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.19/icons/README.md).
