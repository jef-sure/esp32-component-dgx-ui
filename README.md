# dgx-ui

*[По-русски: README-ru.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/README-ru.md)*

dgx-ui is a lightweight GUI library for displays on ESP32 chips: an ESP-IDF component built on
[DGX](https://github.com/jef-sure/esp32-component-dgx). It has no frame buffer and draws widgets straight to the
display. A widget takes 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM and 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash, and the library adds about 10 KB of code
to a program.

- Widgets: labels, buttons, switches, checkboxes, radio buttons, sliders, +/- steppers, lists, dropdowns, text fields
  with an on-screen keyboard, gauges and a dial, charts with axes and a legend, images, icons, handwritten text.
- Layout in rows and columns, in logical pixels or percent; a page scales to the size of the display. Scrolling
  containers, popups, a stack of pages with "back" and slide transitions.
- Input from touch, the board's buttons, a rotary encoder or a gamepad, with keyboard focus.
- Partial redraw: only what changed is drawn, every pixel once, so values do not flicker on an SPI display.
- Thread-safe updates: other tasks and interrupts post values as messages to the queue of the UI task.
- Pages and themes in JSON, made in a visual page editor in the browser. A night mode is a second colour table.
- Pages in Tcl, written with Tk-style commands.

![A value in a frame, a clock and a note under it](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/first.png)
![A settings screen: a slider, two switches, an icon, two buttons](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/settings.png)

The screenshots on these pages are rendered by dgx-ui itself, on a DGX virtual screen on a PC.

## Hardware

dgx-ui draws through DGX and runs wherever DGX does. DGX is written for every ESP32 chip that ESP-IDF supports and has
run on boards with the ESP32, ESP32-C3, ESP32-S3 and ESP32-P4; it drives most common display controllers on SPI, QSPI,
I2C, the 8-bit parallel bus (I80), parallel RGB and MIPI-DSI:
[Chips](https://github.com/jef-sure/esp32-component-dgx#chips). dgx-ui draws on colour displays of 16, 18 and 24 bits
per pixel and on monochrome displays of 1 bit. Touch comes from
[DGX-DI](https://github.com/jef-sure/esp32-component-dgx-di).

The examples run on the CYD, the "Cheap Yellow Display" ESP32-2432S028R (an ESP32 and a 320×240 ILI9341 on SPI), and
in a window on a PC. [boards](https://github.com/jef-sure/esp32-component-boards) sets up the display and the touch of
a known board in one line.

## Quick start

The shortest way in is [the beginner's guide](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/beginners-guide.md): a clock on a board, from an empty folder,
with its page made in the page editor.

To add dgx-ui to a project, put this in `main/idf_component.yml`:

```yaml
dependencies:
  jef-sure/dgx-ui: "^0.2.1"
```

or run `idf.py add-dependency "jef-sure/dgx-ui^0.2.1"`, which writes that line. It needs ESP-IDF 5.2 or later and
DGX 0.13.5 or a later 0.13; the component manager fetches DGX from the registry.

The UI loop runs in the task of `app_main`. Drawing a page takes up to 3.4 KB of its stack, and ESP-IDF gives it
3.5 KB by default, so raise it in `sdkconfig.defaults`, together with the display driver of DGX
([Getting started of DGX](https://github.com/jef-sure/esp32-component-dgx#getting-started)):

```
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

A board set up by boards gets both from boards.

The smallest program: a label that shows a CO2 reading, which another task posts once a second. `read_co2()` and
`display_init()` are left to you: the sensor read, and the DGX screen of your display.
[examples/hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/hello/main/main.c) sets up a display by hand, and boards does it in one line.

```c
#include "dgx_ui_post.h"
#include "dgx_ui_run.h"
#include "dgx_ui_text.h"
#include "fonts/DejaVuSansBook32.h" /* a font DGX ships */

enum { MSG_CO2 = 1 };
typedef struct { int16_t ppm; } co2_t;
DGX_UI_MESSAGE(co2, MSG_CO2, co2_t) /* defines msg_post_co2() and msg_decode_co2() */

/* the label's message handler: it takes its value from the message */
static bool co2_take(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    co2_t c;
    if (msg_decode_co2(msg, &c) == ESP_OK) dgx_ui_text_printf(ui, i, "CO2 %d ppm", c.ppm);
    return false;
}

/* the label's text: a font, a buffer and a text box over them */
static const dgx_ui_font_variant_t font     = {.font = &DejaVuSansBook32};
static const dgx_ui_text_style_t   co2_style = {.fonts = &font, .count = 1};
static char                        co2_buf[16];
static dgx_ui_textbox_t            co2_box;

/* the widgets are constants in flash; the page function adds them to the tree */
static const dgx_ui_widget_t root_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 4};
static const dgx_ui_widget_t co2_w  = {.kind = DGX_UI_LABEL, .text = &co2_box, .take = co2_take};

static int page_add(dgx_ui_t *ui, int parent)
{
    const int root = dgx_ui_add(ui, parent, &root_w);
    dgx_ui_add(ui, root, &co2_w);
    return root;
}

/* any task: post the value and go on, without waiting for the UI */
static void sensor_task(void *queue)
{
    for (;;) {
        const co2_t c = {.ppm = read_co2()};
        msg_post_co2(queue, &c);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* called once the page is on the screen: the sensor task gets the UI queue */
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    xTaskCreate(sensor_task, "co2", 4096, queue, 4, NULL);
}

void app_main(void)
{
    dgx_screen_t  *scr      = display_init(); /* your DGX screen */
    const uint32_t colors[] = {dgx_screen_rgb(scr, 0, 0, 0), dgx_screen_rgb(scr, 220, 220, 220)}; /* background, foreground */
    dgx_ui_textbox_init(&co2_box, co2_buf, sizeof co2_buf, 1, &co2_style);
    /* the UI main loop: it sleeps while nothing changes and redraws only what changed */
    dgx_ui_run(&(dgx_ui_run_t){.scr = scr, .colors = colors, .color_count = 2, .page = page_add, .started = started});
}
```

`dgx_ui_run()` is the main loop of the task that owns the display: it takes messages from the queue, redraws what
changed and sleeps until the next message or timer. [How it works](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md#one-task-owns-the-tree) shows what it
does inside and how to write the loop by hand.

The fonts DGX ships, as this one, are ready to use. An anti-aliased font made at build time from a font installed on
the build machine needs FreeType and fontconfig there:
[Letters with soft edges](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/cookbook.md#letters-with-soft-edges).

[Getting started](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/getting-started.md) goes on from here: a round CO2 gauge fed by an SCD41 sensor, on a board or
in a window on a PC.

## Examples

The page editor offers these pages as templates for a new page. Each is a complete project of boards and dgx-ui that
builds as it is: the page, its theme, its fonts and its program code.

| The page | The example |
| --- | --- |
| ![The example Clock](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-clock.png) | [Clock](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/clock/README.md): the time in large digits, the date, a bar that fills with the seconds |
| ![The example Clock from the network](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-clock_net.png) | [Clock from the network](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/clock_net/README.md): the same clock, set from a time server over Wi-Fi; a phone gives the board its network once, through [board-setup](https://components.espressif.com/components/jef-sure/board-setup) |
| ![The example Controls](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-controls_page.png) | [Controls](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/controls_page/README.md): a switch, a slider, a +/- stepper and a choice of three; each notifies the program of a change |
| ![The example Settings](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-settings.png) | [Settings](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/settings/README.md): a list of settings that scrolls by touch, its values kept in flash over a restart |
| ![The example Thermostat](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-thermostat.png) | [Thermostat](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/thermostat/README.md): a dial of the target temperature, the room temperature inside it, - and + in the ring |
| ![The example Dashboard](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-dashboard.png) | [Dashboard](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/dashboard/README.md): four readings, the first with a graph drawn a column at a time |
| ![The example Menu with pages](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-menu.png) | [Menu with pages](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/menu/README.md): six image buttons; one opens a second page, and its < button goes back |
| ![The example Bands](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-bands.png) | [Bands](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/bands/README.md): a page in constant motion, drawn in memory and sent in bands: no flicker, and no tearing with one frame buffer |

Four programs written in Tcl, with no C code of their own ([Pages in Tcl](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/tk.md)):

![The example tcl_aircon: a dial at 22° in blue, the room temperature over it; on the right the tiles Mode, Preset, Fan and Swing with their icons](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-tcl_aircon.png)

- [tcl_aircon](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_aircon/README.md): the panel in the picture; it controls a split air conditioner of the brand
  TCL over a UART, in place of its Wi-Fi module;
- [tcl_hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_hello/README.md): a thermostat in one script, on the theme dgx-ui ships; the one to start with;
- [tcl_look](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_look/README.md): the same script with its own colours, styles and font;
- [tcl_page](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_page/README.md): the thermostat's page drawn in the page editor, its logic in a script.

Three more programs, each for the CYD and for a window on a PC:

- [hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/hello/main/main.c): a label and a counter that another task sends once a second, in the fonts DGX
  ships; the one to copy when starting a project;
- [thin_paint](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/thin_paint/main/thin_paint.c): a value sent by a task, and a clock;
- [controls](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/controls/main/controls.c): a button with a popup, a switch, a dropdown, a slider and two text
  fields, a code and a PIN shown as asterisks, edited on the on-screen keypad of DGX-DI; used by touch and by the
  board's buttons.

## Documentation

| Page | What it holds |
| ---- | ------------- |
| [The beginner's guide](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/beginners-guide.md) | a clock on a board from an empty folder: the page made with an AI agent first, then by hand; the program, Wi-Fi, a settings page and a sensor |
| [Getting started](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/getting-started.md) | adding the component, the first program piece by piece, building for a chip and for a PC |
| [How it works](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md) | the widget tree, layout, state and events, messages, timers, rendering and renderers, memory; [everything dgx-ui has](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md#everything-it-has) |
| [Cookbook](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/cookbook.md) | recipes, most with a screenshot drawn by the recipe's code: values from a task, buttons, sliders, lists, dropdowns, gauges, icons, images from PNG files, multi-line and handwritten text, scrolling, popups and pages, keys and touch, text fields and a keyboard, pages and themes in JSON, custom renderers and widgets, displays of 18 and 24 bits and of 1 bit, the UI as an overlay over your own rendering |
| [Pages in Tcl](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/tk.md) | a page written in Tcl with Tk-style commands, and a C program of one call: a thermostat, the commands, values and callbacks, a second page, a page from the editor driven by a script |
| [API reference](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/api.md) | every type, function and constant, by header |
| [The page editor](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/editor/README.md) | a visual editor of a project's pages in the browser, which draws them as the board does: the properties, the theme and the symbol table in forms, an AI agent beside it over MCP, embedding in another page |
| [The preview](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/editor/preview/README.md) | dgx-ui built to WebAssembly: a page in JSON drawn in the browser as the board draws it, and its API for a page that edits pages |

The detailed pages name a few things in words of their own: a renderer is "a look", a theme "an appearance", a page
in JSON "a description". The table of these words is in
[How it works](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md#the-words-of-these-pages). The list of changes is
[CHANGES.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/CHANGES.md).

## Features

- **Widgets are constants.** A widget is a `const` struct that may lie in flash; the tree keeps 28 bytes<!-- sizeof dgx_ui_node_t --> of
  RAM per widget, in an array the program gives and in blocks of 64 beyond it.
- **Layout** in rows and columns with padding and gaps, in logical pixels or percent; a widget may take the space
  left. A logical pixel may be a fractional number of pixels, so a page made for 320×240 grows with its fonts to any
  display, portrait or landscape. The layout is redone only when the screen, the widgets or their sizes change.
- **Partial redraw** in one DGX batch, each widget clipped to its rectangle. A value drawn again writes each pixel of
  its field once, so it does not flicker on a display behind a bus.
- **Messages**: a number and up to 12 bytes by value, or data by reference, posted through a FreeRTOS queue by any
  task or an interrupt; each widget takes its own values. A ticker posts one every so many milliseconds.
- **Controls**: buttons, image buttons, switches, checkboxes, radio buttons, sliders, +/- steppers, lists, dropdowns,
  text fields with a blinking cursor and the on-screen keyboard of DGX-DI. `DGX_UI_BUTTON("Save", &style, CMD_SAVE)`
  is a button in one line that sends a command.
- **Gauges**: a level bar, a ring gauge with colour bands, a ring dial set by a finger on the ring, a spinner.
- **Charts** with axes and a legend: up to four series of the program's values as lines, smooth curves or bars, on a
  scale of their own or a second one on the right; a new value draws only the columns it takes.
- **Text**: one line or several with word wrap; the first font of a list that fits; ellipsis or scrolling for a text
  too long; letters that appear one by one; handwritten text written stroke by stroke.
- **Images and icons**: 1, 4, 8 and 16 bits, from PNG files converted at build time, anti-aliased icons, a nine-patch
  frame; the icons of Material Symbols Rounded by name, `DGX_UI_ICON_WIFI`.
- **Popups and pages**: modal popups or ones closed by a touch outside; full-screen pages on a stack, closed by "back",
  with a slide or a crossfade on a board with the memory for it.
- **Input**: touch; keys with focus navigation, where next, previous and press are enough, so a rotary encoder will
  do; gamepad buttons with auto-repeat; typed characters; an idle event when nobody has touched the device for a
  while.
- **Pages and themes in JSON**, loaded at run time or converted to C constants at build time. A page refers to the
  program's handlers and values by name, through a symbol table the program gives; it reaches nothing else.
- **A visual page editor** in the browser: it draws pages with dgx-ui built to WebAssembly, as the board draws them,
  and can run with an AI agent beside it over MCP.
- **Pages in Tcl** with DGX's Tcl: `column`, `label`, `scale`, `checkbutton` as in Tk, compiled to bytecode at build
  time and run by the UI loop.
- **Custom widgets**: a renderer of the program's own, and a behaviour that makes it a control; the core handles hit
  testing, press, focus and click.
- **Idle means asleep**: a widget that animates asks for time; an idle UI task sleeps.
- **An overlay** over a program's own rendering, such as a game or a map: the tree reports the rectangles that changed, and
  the program composites them into its own picture.
- **Tests on a PC**: the core draws nothing and calls no DGX function, so it is tested without a display.

The full list, with what each part costs:
[Everything it has](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md#everything-it-has).

## dgx-ui or LVGL

dgx-ui keeps no picture of the screen in RAM: widgets draw straight to the display. The library costs about 10 KB of
code and 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM per widget, so it fits a chip without PSRAM, such as the ESP32 of the CYD. LVGL renders
into a buffer, usually a tenth of the screen, and keeps its widgets in a memory pool of 64 KB by default; in return it
has tables and editing of long texts.
[DGX-LVGL](https://github.com/jef-sure/esp32-component-dgx-lvgl) puts LVGL on the same displays of DGX.

## Size

Measured on an ESP32 with ESP-IDF 5.5.4, in the smallest program, hello: a label and a counter fed by a message.

| | |
| --- | --- |
| code of dgx-ui in the program | about 10 KB |
| RAM of dgx-ui itself | 24 bytes |
| a widget | 28 bytes<!-- sizeof dgx_ui_node_t --> of RAM and 60 bytes<!-- sizeof dgx_ui_widget_t --> of flash |
| a message | 20 bytes<!-- sizeof dgx_ui_msg_t --> |

Each other part adds its code only to a program that uses it: a ring gauge about 3.8 KB, the JSON loader of pages
about 8 KB. Every part with its size:
[Memory and weight](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/en/how-it-works.md#memory-and-weight).

## Status

Version 0.2.1, in the [ESP Component Registry](https://components.espressif.com/components/jef-sure/dgx-ui) as
`jef-sure/dgx-ui`. The API is stable since 0.1.0: a change that would break a program goes into 0.2, and 0.1 releases
only fix and add.

## License

MIT, see [LICENSE](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/LICENSE). The icon font in `icons/` is Material Symbols by Google, under the
Apache License 2.0: [icons/README.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/icons/README.md).
