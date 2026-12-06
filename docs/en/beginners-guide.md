# A clock on a board: the beginner's guide

*[По-русски](../ru/beginners-guide.md)*

In this guide we make a clock on a board with a display, from nothing:

1. make the project `my_ui_project` and choose the board;
2. draw a page with the time in the builder of pages;
3. write the program and run it in a window on the computer, then on the board;
4. connect Wi-Fi, so that the clock takes the time from the network;
5. add a Wi-Fi sign; a tap on it opens the settings;
6. make a page of settings with a choice of the time zone;
7. add a sensor of temperature and humidity in the lower third of the display.

At the end the display shows this:

![A clock: the time in large digits at a third of the display's height, a Wi-Fi sign in the upper left corner, the temperature and the humidity at the bottom; the computer has no sensor, so dashes stand there](../images/beginners-window.png)

The interface can be built in two ways:

- **With an agent**: the simple way, and the guide begins with it ([part 1](#part-1-with-an-agent)). You say in words
  what you want, and a model, Claude Code for example, prepares the page and the code. The buttons of the builder, the
  saving, the build and the flash stay yours.
- **By hand**: the same with the mouse and by editing files ([part 2](#part-2-by-hand)). This part is for those who
  work without an agent, or who want to understand what the agent made.

Both ways give the same result, so you can mix them: make the page with an agent, for example, and take the program from
the second part. Either way can also start from a page of the builder's gallery that works as it is:
[The page from an example](#the-page-from-an-example).

## What you need

- ESP-IDF 6.1, and Linux with SDL2 and libbsd for the window on the computer. On Debian and Ubuntu:

  ```sh
  sudo apt install build-essential libsdl2-dev libbsd-dev libfreetype-dev pkg-config fontconfig fonts-dejavu python3-pil
  ```

- VS Code with the extensions ESP-IDF and CMake Tools.
- A board. Here it is the Guition JC3248W535: an ESP32-S3, a display of 320 x 480, a touch panel. For another board, put
  its name from [the table of boards](https://github.com/jef-sure/esp32-component-boards/blob/main/README.md) in place of
  `jc3248w535`. Wi-Fi needs a chip with both Wi-Fi and Bluetooth LE: an ESP32-S2 or an ESP32-P4 will not do. The steps
  before the ninth need no board: they run in the window on the computer.
- For the steps with Wi-Fi, a phone with the application ESP BLE Provisioning (Google Play, App Store).
- For step 13, an AHT10 sensor module and a cable to the connector of the board: see [step 13](#13-add-a-sensor).
- For part 1, Claude Code or another agent that works with MCP.

Three components do the work, all from the ESP Component Registry:

| Component | What it does |
| --- | --- |
| `jef-sure/boards` | knows the hardware: starts the display, the touch panel and the sensors of the board chosen |
| `jef-sure/dgx-ui` | draws pages of widgets; the graphics library `jef-sure/dgx` comes with it |
| `jef-sure/board-setup` | Wi-Fi from a phone, the time from the network and a page of settings |

Steps 1 to 4 are the same in both ways.

## 1. Make the project

It is best to begin with boards: it looks after the hardware of the project, and when the board changes, the program
stays.

Activate ESP-IDF in a terminal and make the project from an example:

```sh
source ~/.espressif/tools/activate_idf_v6.1.sh      # with ESP-IDF set up by install.sh: . ~/esp/esp-idf/export.sh
compote project create-from-example -p my_ui_project jef-sure/boards:hello
cd my_ui_project
```

The example is called `hello`. Give the project your own name at once, before a board is chosen: in `CMakeLists.txt`
replace the last line, `project(hello)`, with `project(my_ui_project)`.

Make `sdkconfig.defaults` in the root of the project. The loop of the page runs in `app_main`, and the 3.5 KB of stack
ESP-IDF gives it are too few:

```
# the loop of the page runs in app_main: more stack than the 3.5 KB of the default
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

## 2. Add dgx-ui

```sh
idf.py add-dependency "jef-sure/dgx-ui^0.1.17"
idf.py reconfigure
```

The first command writes the component into `main/idf_component.yml`, the second downloads all it needs into
`managed_components/`. DGX comes by itself. `reconfigure` also writes the environment of ESP-IDF for VS Code into
`.vscode/`.

## 3. Choose the board

```sh
python3 managed_components/jef-sure__boards/tools/board_select.py host --as jc3248w535 .
```

The project now has two targets: the board `jc3248w535`, and the computer `host_jc3248w535`, which shows the board's
display in a window. The second is the current one, and we begin with it.

If you have not chosen a board yet, the editor of boards helps to find one:
[Getting started with boards](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/en/getting-started.md).

## 4. Open the project in VS Code

1. Open the folder: `code .`
2. Ctrl+Shift+P → "Developer: Reload Window".
3. When CMake Tools asks for a preset, choose "the computer as Guition JC3248W535".
4. If "compile_commands.json is missing" appears at the lower right, press "Generate compile_commands.json".
5. Open a new ESP-IDF terminal: Ctrl+Shift+P → "ESP-IDF: Open ESP-IDF Terminal". Close the old ones: they keep the
   previous target.

Points 2, 3 and 5 are repeated each time the board changes.

Check that everything builds:

```sh
idf.py build
build/host_jc3248w535/my_ui_project.elf
```

A window of 320 x 480 opens: a white display with a blue band at the top. It is the program of the example.

# Part 1. With an agent

You write to the agent in its chat, the chat of Claude Code in VS Code for example. Keep the builder of pages open
beside it: the agent's edits show on its panel at once.

| The agent | You |
| --- | --- |
| fills the forms of the page, the font and the appearance; puts widgets on the page and changes them, looks at its picture and checks where things came | press the buttons of the forms it filled: the page, the font, the appearance |
| writes the code of the program, the pictures and the page of settings | save the page: Ctrl+S |
| names the lines `CMakeLists.txt` needs | say "copy it" when the code suits you, and put the lines into `CMakeLists.txt` |
| tells the commands | build and flash |

The agent writes code in the chat or in a folder apart. It puts it into the project at your word.

## 5. Connect the agent

Once a machine, give the agent the server of the editor:

```sh
python3 managed_components/jef-sure__boards/tools/boards_mcp.py --install
```

Run it after the `idf.py reconfigure` of step 2. Along with the server it gives the agent its instructions, and the one
for pages, `boards-dgx-ui`, is written only when dgx-ui is already in the project. If you connected the editor before,
run the command again.

Then:

1. Restart the agent in the folder of the project: a new chat of Claude Code, or "Developer: Reload Window". The command
   `/mcp` must show the server `boards`.
2. Ask the agent: "Give me the link to the pages".
3. Open the link: a click on it opens the page in the integrated browser of VS Code.
4. Go to the tab "pages". This is the builder: it reads and writes the files of the project, and draws a page as the
   board will draw it.

The link lives as long as the agent's server. When the agent restarts or MCP connects again, it changes: if the page does
not answer, ask for a new link. Save your edits in the builder before that (Ctrl+S).

## 6. Make the page

The page needs three files to begin with: the page itself, a font, and an appearance with colours and a style of text.
The buttons of the builder write them, as they add lines to `CMakeLists.txt`. The agent fills the forms of those buttons,
and you press them. Say:

> Make the page home, a font timer for large digits, DejaVu Sans Condensed Bold at 31.25 % of the display's width, and
> the appearance main_time.

The agent fills the forms one after another: the page, then the font, then the appearance. A form it filled is outlined
and says "The agent filled this in: look it over and press…". The form of a font takes the place of the pane at the right,
and the panel draws the page in the face it names; the form of an appearance stands in the tab "Appearance". Press the
button under the form and tell the agent "done":

1. "Make the page". The builder writes `main/home.json`, and the line `dgx_ui_tree(home.json)` in
   `main/CMakeLists.txt`. An empty dark page shows on the panel.
2. "Add the font". On a display of 320 x 480 it is 100 pixels: the builder says so under the size.
3. "Make an appearance". The builder writes `main/main_time.json` with colours and with a style `text`, which writes in
   the font `timer`.

![The builder with the empty page home: at the right the form of a font the agent filled, on the panel the buttons of the first widget](../images/beginners-en-new-page.png)

**Now the widgets.** Say:

> On the page home show the time in digits like 12:34: in the middle across, the middle of the digits at 1/3 of the
> display's height. The lower third stays empty for now. Name the label time; the program changes its text in the function
> timer, which a message calls.

The agent puts the widgets, looks at the picture of the page and checks where the digits came. The foot of the builder
says what it did last. If something is not right, go on in plain words: "larger", "another colour". When the page suits
you, save it: Ctrl+S. A page not saved has a dot in the list of pages, and the builder asks before the tab is closed.

While the font is made anew for new letters, "the font timer is being made…" stands over the panel, and the label may be
missing.

If the agent asks for a change in `CMakeLists.txt`, of the font's face for example, you make it: the agent does not edit
that file itself.

### What came out

![The page in the builder: the tree of widgets at the left, the digits 12:34 on the display, the label's properties at the right](../images/beginners-en-page.png)

The panel shows the digits 12:34 in the upper third of the display, and nothing below. A click on the digits selects the
label, and its properties show at the right: its group "For the program's code" says `name time` and `messages timer`. How this page is made is told
[in the second part](#the-page-by-hand-step-6).

`main/CMakeLists.txt` now reads:

```cmake
idf_component_register(SRCS "main.c")
dgx_ui_appearance(main_time.json)
dgx_ui_tree(home.json APPEARANCE main_time.json)
dgx_ui_texts(timer_texts timer)
dgx_font_need(timer SIZE 100px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${timer_texts} LETTERS "0123456789")  # size: 31.25% of the width
dgx_fonts_files()
```

Nothing is to be edited in it. The characters of the font come from two places:

- `TEXTS ${timer_texts}` is what the page shows in this font. The label `12:34` gives the colon.
- `LETTERS "0123456789"` is what the program writes while it runs. All the digits come from here, the 5 and the 9 too,
  which the page does not have.

A character the program writes that is in neither, as in `--:--`, leaves a gap in its place: add it to `LETTERS`.

The size in the line is always in pixels; the percent it was counted of, the builder keeps in the comment at the end of
the line. When you change the board later, the pixels its display needs appear under the font, with a button "Recount".
"Size…" changes the size at any time.

## 7. Write the program

Once a second the program sends the message `MSG_CLOCK`. The label catches it in the function `timer()` and writes the
time into itself.

> Write main.c: start the display and the touch panel of the board, show the page home and once a second write the time
> into it. The function timer catches the message MSG_CLOCK; the numbers of messages are in messages.h. The time zone is
> Berlin.

Look at the code and say "copy it". It should do the same as [the code of the second part](#the-program-by-hand-step-7).

## 8. Run it on the computer

```sh
idf.py build
build/host_jc3248w535/my_ui_project.elf
```

A window opens with the time of the computer. The mouse is the touch panel.

In VS Code it is the same: F7 builds, Ctrl+Shift+F5 runs.

## 9. Run it on the board

Connect the board by USB:

```sh
idf.py --preset jc3248w535 -p /dev/ttyACM0 build flash monitor
```

Your port may be another. The monitor is closed by Ctrl+]. While it is open the port is busy, and the next flash will
fail. An agent may hold the port too, while it reads the board's log: ask it to stop.

The display shows the clock, but the time is wrong: it counts from midnight of 1 January 1970 UTC, so in Berlin from
01:00. The board will take the time from the network.

## 10. Connect Wi-Fi

Add the component:

```sh
idf.py add-dependency "jef-sure/board-setup^0.0.2"
idf.py reconfigure
```

Add to `sdkconfig.defaults`, after the line of step 1:

```
# the program with Wi-Fi and Bluetooth is larger than the 1 MB of the default table
CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y
# the smaller Bluetooth stack: board-setup takes the network over BLE
CONFIG_BT_NIMBLE_ENABLED=y
```

Say to the agent:

> Connect board-setup: Wi-Fi from a phone and the time from the network. The component's README is in
> managed_components/jef-sure__board-setup. Name the device CLOCK.

Look at the code and say "copy it".

### What came out

Build and flash the board, as in step 9. Instead of the clock the board shows a QR code. Read it with the application ESP
BLE Provisioning, choose a network and type its password. The board restarts, shows the clock and in a few seconds sets
the right time. It keeps the network: the next time it is powered there is no QR code.

On the computer there is nothing to set up: it has its own network.

## 11. Add the Wi-Fi sign

A QR code in place of the clock is in the way when there is no network. Let us do otherwise: the clock always runs, and a
sign stands in the upper left corner:

| The sign | What it means |
| --- | --- |
| a gear | Wi-Fi is not set up |
| moving arcs | it is connecting |
| the Wi-Fi sign | it is connected |

A tap on the sign sends the program the message `MSG_WIFI_SETUP`, and the program restarts into the setup.

dgx-ui has no such widget, so this is a widget of the kind "The program's own" (`own`): the page gives it a place, and the
program draws it. In place of the sign the builder draws a frame with its name.

> Add a Wi-Fi sign to the upper left corner. When Wi-Fi is not set up it is a gear, while it connects an animation, when
> it is connected the Wi-Fi sign. With no network the clock must run, and the setup of board-setup opens by a tap on the
> sign.

The agent adds the widget to the page and prepares the code and the pictures. Go in this order:

1. save the page (Ctrl+S);
2. say "copy it";
3. put the lines the agent names into `CMakeLists.txt`;
4. build.

If you build between the first and the second, the build stops: the page already names functions the program has not
yet.

### What came out

![The page with the sign: a frame with the name wifi_sign in the upper left corner, the time below it](../images/beginners-en-sign.png)

Build it and run it on the computer (step 8). The Wi-Fi sign is in the corner at once: the computer has its network.

On a board that keeps no network there are a gear and the clock. Tap the gear: the board restarts and shows the QR code.
After the setup the animation runs, and once the board is connected, the Wi-Fi sign appears. If the board already knows a
network from step 10, there is no gear.

## 12. Make the page of settings

The time zone is written in the program so far. Let us move it into the settings: the device shows a web page, and the
program reads what was saved. The page of settings is a plain HTML file of the project with a form. The build turns the
fields of the form into a structure, `settings_t`.

> Make a page of settings of board-setup: settings.html with a choice of the time zone and the name in the network; the
> time zone is taken from the settings. A tap on the Wi-Fi sign opens the settings.

Then as before: look at the code, "copy it", the line in `CMakeLists.txt`, the build.

### What came out

A tap on the sign of a board that knows a network restarts it into the settings: the display shows the address of the page
and a QR code of it. Open the address from a phone or a computer of the same network, change the time zone and press
"Save". The page waits for 5 minutes, then the board goes back to the clock by itself. The page has no password: while it
is open, anyone in this network sees it.

If the board knows no network, the same tap opens the setup of Wi-Fi from a phone.

## 13. Add a sensor

We left the lower third of the display empty. Let us show there the temperature and the humidity of an AHT10 sensor.

You need an AHT10 module (a small board with four holes, VIN, GND, SCL, SDA) and a cable with an HC 1.25 connector of
4 contacts at one end and 2.54 mm sockets at the other. The holes of the module are for soldering: solder in the header
that comes with it, or the wires themselves.

This takes boards 0.2.7 or later. Look at the line `jef-sure/boards` in `main/idf_component.yml`: if its version is
lower, write `^0.2.7`, run `idf.py reconfigure` and restart the agent.

**The board.** The sensor changes the hardware of the project, and the editor of boards looks after it. It is open at the
same link as the builder, in the tab "select".

1. In the tab "select", on the card of Guition JC3248W535, press "pin this board": it is the board you have.
2. Say to the agent:

   > Add to the board the AHT10 module, a sensor of temperature and humidity. It plugs into the connector P3, JST1.25 4P.
   > The display and the touch panel of the board stay.

   The agent puts blocks on the canvas, and at the right comes the kit "Guition JC3248W535 + AHT10 module".
3. Open "the wires" in the card of the kit and connect the module as it says:

   ![The card of the kit: a cable from P3 of the board to the module, the holes of the module to solder, the wires SDA, SCL, VIN and GND on the contacts of P3](../images/beginners-en-wires.png)

   | The AHT10 module | P3 of the board |
   | --- | --- |
   | GND | contact 1, GND |
   | VIN | contact 2, 3V3 |
   | SDA | contact 3, GPIO 17 |
   | SCL | contact 4, GPIO 18 |

4. Check "add the build on the computer" and press "make a project…" in the card. The editor shows the files it will
   write; press "write".

The editor writes the board of the program `my_ui_project_jc3248w535` into `components/local-boards/`, and a computer for
it, `host_my_ui_project_jc3248w535`. The computer becomes the current one. Repeat points 2, 3 and 5 of step 4; the preset
is now "the computer as Guition JC3248W535 with AHT10 module for my_ui_project". Build once:

```sh
idf.py build
```

After the build the builder knows the display of the new board. Before it, it shows 320 x 240.

**The page and the program.** Say:

> In the lower third show the temperature and the humidity of the AHT10 in one line, like 21.4 °C   46 %, in a font
> reading, DejaVu Sans Condensed Bold at 12.5 % of the display's width. Name the label climate; the function climate
> writes into it on the message MSG_CLIMATE. boards starts the sensor, and the program reads it through its library in a
> task of its own every 2 seconds, with no #if.

The agent fills the form of the font: press "Add the font". Then it makes the style `reading` and the label. Then as
before: save the page (Ctrl+S), say "copy it", put into `CMakeLists.txt` what the agent names (`climate.c` in `SRCS`), and
build.

### What came out

![The page in the builder: in the lower third a label with dashes in place of the temperature and the humidity, its properties at the right](../images/beginners-en-climate.png)

The computer has no sensor: dashes stand in place of the numbers, and the log has the line
`climate: the board has no AHT10`. Flash the board:

```sh
idf.py --preset my_ui_project_jc3248w535 -p /dev/ttyACM0 build flash monitor
```

In a couple of seconds the temperature and the humidity appear at the bottom, and they change every 2 seconds.

# Part 2. By hand

Here is what the agent did in the first part: the builder without an agent, the page, the code and the files. The rest
is shared, and the first part tells it:

- the preparation: steps 1 to 4;
- the runs: steps 8 and 9;
- the component board-setup and `sdkconfig.defaults`: the beginning of step 10;
- the module, the cable and the version of boards: the beginning of step 13.

## The builder without an agent (step 5)

Run the server of the editor in the folder of the project, and leave the terminal open:

```sh
python3 managed_components/jef-sure__boards/tools/boards_mcp.py --serve --port 8765
```

It prints a link. Open it in VS Code (Ctrl+Shift+P → "Browser: Open Integrated Browser") or in any browser, and go to the
tab "pages".

## The page from an example

The builder's gallery holds pages that work as they are, each with its appearance, its fonts and its program's part.
Started from one, the project builds and runs at once, and the page is yours to change from there.

1. In the tab "pages", press "+ New page" under the pages. A project of no page shows the gallery at once.

   ![The gallery: six pages drawn at the screen of the project, and a card for an empty page](../images/beginners-en-gallery.png)

2. Click Clock. Its sheet shows the page live, what its program's part does, and the files Start writes.

   ![The sheet of the example Clock: the page in the panel, and at the right what it is and what Start writes](../images/beginners-en-example.png)

3. Press "Start from this example". The builder writes the page, its appearance, `main/clock.c` and their lines at
   the end of `main/CMakeLists.txt`, and `main/main.c` too while it is as the project was made. "Undo" at the foot
   takes it all back.
4. Build and run it as steps 8 and 9 say.

A main source of your own is not written over: the tab "Page" shows the lines to paste into it.

## The page by hand (step 6)

The builder names the properties in words; the key of the file and what a property does show when the mouse is over its
name. While a field is edited, a line about it stands under it.

**The page.** At the left, under "Pages", leave the name `home` and press "Make the page". An empty page shows on the
panel, with the buttons of its first widget. The foot of the builder says what was written, with "Undo", which takes it
back.

**The font.** Under "Fonts" press "Add a font". Its form takes the place of the pane at the right, and the panel draws the
page in the face as it is chosen:

- the name `timer`;
- in "Face" type `Condensed` and choose "DejaVu Sans · Condensed Bold" in the list;
- for the size choose the unit "% of the width" and type 31.25: under the number the builder says it is 100 pixels;
- "Letters besides" holds the digits already: they are what the program will write. Leave them.

The form shows the lines it will write into `main/CMakeLists.txt`. Press "Add the font" under the form.

![The form of a font: the name timer, the face, the size in percent of the width, the edges, the letters besides](../images/beginners-en-font.png)

**The appearance.** At the right, in the tab "Appearance", type the name `main_time` and press "Make an appearance".
With no font yet, the builder asks for one first: the style `text` then takes it at once.

**The style.** In the tab "Appearance", under "Styles", click `text`, set `align` to `center` and check `middle` in
`flags`: the text then stands in the middle of its rectangle. Then go back to the tab "Widget".

**The widgets.** "+ Add a widget" above the tree "Widgets" opens all the kinds at once, and its first line says where
the new widget goes: into the box selected, or after it; for a box that has a place after it, both are offered, "Into"
chosen. So before each one, click in the tree the box that is named. A box comes "in a column" already.

1. Select the root, "+ Add a widget", "Box". This is the upper part of the display: at "↕ tall" of "Size" press "%" and
   type 66.67.
2. Select this upper box and add one more box into it, with "take the rest" checked in "Layout".
3. The upper box again, "Label" into it. In "Content": "Text" `12:34`, "Text style" `text`. Open the group "For the
   program's code": "Name for the program" `time`, "Text buffer, bytes" 10, "Messages" "a new name…" and `timer`.
4. The upper box again, add into it a box with "take the rest".
5. The root, add into it a box with "take the rest". This is the lower third, empty for now.

Save: Ctrl+S.

### What came out

`main/home.json` (the order of the keys may differ):

```json
{
  "dgx-ui": 1,
  "name": "home",
  "tree": {
    "kind": "box",
    "flags": ["column"],
    "children": [
      {
        "kind": "box",
        "flags": ["column"],
        "want": [0, "66.67%"],
        "children": [
          {"kind": "box", "flags": ["column", "rest"]},
          {"kind": "label", "id": "time", "style": "text", "text": "12:34", "text_size": 10, "take": "timer"},
          {"kind": "box", "flags": ["column", "rest"]}
        ]
      },
      {"kind": "box", "flags": ["column", "rest"]}
    ]
  }
}
```

How it works:

- The upper part takes two thirds of the height, and the label stands in its middle. The middle of two thirds is just one
  third of the display.
- `rest` ("take the rest") means "all that is left". Two such boxes, above the label and below it, share what is left
  equally and keep it in the middle.
- `text_size` ("Text buffer") is the size of the buffer in bytes. Without it the text is constant, and the program cannot
  change it.
- `take` ("Messages") is the function of the program the widget gives messages to. We write it in the next step.

A page the agent made may differ from this one: it may stand on other boxes, for example. What matters is that the digits
stand in their place, and the label has `id`, `text_size` and `take`.

## The program by hand (step 7)

Make `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK = 1, /* the ticker of the loop, once a second */
};
```

Replace `main/main.c`:

```c
#include <stdlib.h>
#include <time.h>

#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "dgx_ui_run.h"
#include "home.h"      /* made from home.json: home_add(), and timer() declared */
#include "main_time.h" /* made from main_time.json: main_time_appearance */
#include "messages.h"

/* the label's take: a message came; the clock's is claimed, and the time written into the label */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    if (msg->what != MSG_CLOCK) return false;
    const time_t now = time(NULL);
    struct tm    tm;
    localtime_r(&now, &tm);
    dgx_ui_text_printf(ui, i, "%02d:%02d", tm.tm_hour, tm.tm_min);
    return true;
}

void app_main(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); /* Berlin */
    tzset();
    /* the display, then its touch, before the first picture */
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    board_touch_t touch;
    const bool    touched = board_touch_start(&display, &touch);
    dgx_ui_run(&(dgx_ui_run_t){.scr          = board_dgx_screen(&display),
                               .appearance   = &main_time_appearance,
                               .page         = home_add,
                               .pointer      = touched ? board_dgx_di_pointer(&touch) : NULL,
                               .mm_w         = display.mm_w,
                               .mm_h         = display.mm_h,
                               .tickers      = (const dgx_ui_run_ticker_t[]){{MSG_CLOCK, 1000}},
                               .ticker_count = 1});
}
```

Do not look for `home.h` and `main_time.h` in the project: the build makes them from `home.json` and `main_time.json`. The
function `dgx_ui_run()` is a ready loop: it draws, listens to touches and hands messages round.

Then run it, as in steps 8 and 9.

## Wi-Fi by hand (step 10)

First add the component and the lines of `sdkconfig.defaults`, as at [the beginning of step 10](#10-connect-wi-fi).

Add the header to `main/main.c`:

```c
#include "board_setup.h"
```

and the call before `dgx_ui_run()`:

```c
    board_setup_start(&(board_setup_t){.name = "CLOCK", .pop = "morphing", .screen = board_dgx_screen(&display)});
```

`pop` is the word by which the phone proves that the device is yours. The QR code carries it.

What should come out is told in step 10.

## The Wi-Fi sign by hand (step 11)

**The widget on the page.** In the builder select the first box of "take the rest", the one above the label, and in
its "Layout" uncheck "in a column": the sign is then placed by both numbers of "Place". Add into it "The program's own".
Give it:

| Property | Key | Value |
| --- | --- | --- |
| Name for the program | `id` | `wifi` |
| Look | `look` | "a new name…" and `wifi_sign` |
| Value | `value` | "a new name…" and `wifi_shown` |
| Place | `at` | 4 and 4 |
| Size | `want` | 48 and 48 |
| Events | `on_event` | "a new name…" and `wifi_event` |
| Tick, ms | `tick_ms` | 100 |

Save: Ctrl+S. In place of the sign the builder draws a frame with its name: only the program has the drawing.

**The pictures.** A small program in Python draws them. Make `main/art/make_art.py`:

```python
#!/usr/bin/env python3
"""Draws the pictures of the Wi-Fi sign, masks for dgx_image_need(): gear.png, wifi.png and connecting.gif.

The sign of Wi-Fi is a dot and three quarter arcs over it. The animation has no arc, one, two and three, 300 ms each,
the last one twice as long. Needs Pillow. Run it after a change: python3 make_art.py
"""
import math
import os

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE, K = 32, 16  # the side of a picture, and how many times larger it is drawn to have soft edges
ARCS = 3


def canvas():
    image = Image.new("L", (SIZE * K, SIZE * K), 0)
    return image, ImageDraw.Draw(image)


def disc(draw, x, y, r, ink=255):
    draw.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], fill=ink)


def small(image):
    return image.resize((SIZE, SIZE), Image.LANCZOS)


def wifi(arcs):
    image, draw = canvas()
    cx, cy, pen = SIZE / 2, SIZE - 6.5, 3.2
    disc(draw, cx, cy, 2.5)
    for k in range(1, arcs + 1):
        r = (cy - 4) * k / ARCS
        box = [(cx - r - pen / 2) * K, (cy - r - pen / 2) * K, (cx + r + pen / 2) * K, (cy + r + pen / 2) * K]
        draw.arc(box, 225, 315, fill=255, width=round(pen * K))
        for angle in (225, 315):
            a = math.radians(angle)
            disc(draw, cx + r * math.cos(a), cy + r * math.sin(a), pen / 2)
    return small(image)


def gear():
    image, draw = canvas()
    c, teeth, body, tip = SIZE / 2, 8, 10.0, 14.0
    for k in range(teeth):
        a = 2 * math.pi * k / teeth
        at = lambda r, w: ((c + r * math.cos(a) - w * math.sin(a)) * K, (c + r * math.sin(a) + w * math.cos(a)) * K)
        draw.polygon([at(body - 2, -3.2), at(tip, -2.2), at(tip, 2.2), at(body - 2, 3.2)], fill=255)
    disc(draw, c, c, body)
    disc(draw, c, c, 4.4, 0)
    return small(image)


def masked(mask):
    image = Image.new("RGBA", mask.size, (255, 255, 255, 0))
    image.putalpha(mask)
    return image


masked(gear()).save(os.path.join(HERE, "gear.png"), optimize=True)
masked(wifi(ARCS)).save(os.path.join(HERE, "wifi.png"), optimize=True)
# a GIF has no soft opacity: light on black, the brightness is the mask
palette = [v for k in range(256) for v in (k, k, k)]
frames = []
for n in range(ARCS + 1):
    frame = Image.frombytes("P", (SIZE, SIZE), wifi(n).tobytes())
    frame.putpalette(palette)
    frames.append(frame)
frames[0].save(os.path.join(HERE, "connecting.gif"), save_all=True, append_images=frames[1:],
               duration=[300] * ARCS + [600], loop=0, optimize=False, disposal=1)
```

Run it: `gear.png`, `wifi.png` and `connecting.gif` appear beside it.

```sh
python3 main/art/make_art.py
```

**The code of the widget.** Make `main/wifi_sign.h`:

```c
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dgx_ui.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

extern const dgx_ui_look_t wifi_sign;  /* "look": draws the picture of the value */
extern int32_t             wifi_shown; /* "value": which picture */

/* "on_event": at a tick the picture of the moment, at a tap the message */
void wifi_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);

/* before the page is added: the pictures read; started: Wi-Fi is started, so it is connecting or connected */
void wifi_sign_begin(bool started);

/* the queue of the loop MSG_WIFI_SETUP goes to; NULL: the loop has ended */
void wifi_sign_queue(QueueHandle_t queue);
```

and `main/wifi_sign.c`:

```c
#include "wifi_sign.h"

#include "board_setup.h"
#include "dgx_assets.h"
#include "dgx_image.h"
#include "dgx_image_file.h"
#include "dgx_ui_msg.h"
#include "dgx_ui_paint.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "main_time.h"
#include "messages.h"

static const char *TAG = "wifi_sign";

/* the values: the gear, the sign, and from CONNECTING on the frames of the animation */
enum { GEAR, CONNECTED, CONNECTING };

int32_t wifi_shown;

static dgx_image_file_t gear, connected, connecting; /* count 0: the file did not read, and its place is paper */
static bool             wifi_started;
static int64_t          connecting_since; /* us; 0: not connecting */
static QueueHandle_t    loop_queue;

static void read(dgx_image_file_t *file, const uint8_t *bytes, uint32_t size, const char *name)
{
    if (dgx_image_file_open(bytes, size, file) == ESP_OK && file->kind == DGX_IMAGE_FILE_MASK) return;
    ESP_LOGE(TAG, "%s: not a file of masks", name);
    *file = (dgx_image_file_t){0};
}

/* the picture of now: the animation begins anew each time the connection is lost */
static int32_t picture_now(void)
{
    if (!wifi_started) return GEAR;
    if (board_setup_connected()) {
        connecting_since = 0;
        return CONNECTED;
    }
    const int64_t now = esp_timer_get_time();
    if (!connecting_since) connecting_since = now;
    return CONNECTING + (int32_t)dgx_image_file_frame(&connecting, (uint64_t)(now - connecting_since) / 1000);
}

void wifi_sign_begin(bool started)
{
    read(&gear, dgx_asset_wifi_gear, dgx_asset_wifi_gear_size, "wifi_gear");
    read(&connected, dgx_asset_wifi_on, dgx_asset_wifi_on_size, "wifi_on");
    read(&connecting, dgx_asset_wifi_connecting, dgx_asset_wifi_connecting_size, "wifi_connecting");
    wifi_started     = started;
    connecting_since = 0;
    wifi_shown       = picture_now();
}

void wifi_sign_queue(QueueHandle_t queue)
{
    loop_queue = queue;
}

void wifi_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    (void)node, (void)ctx;
    if (what == DGX_UI_EVENT_TICK) {
        dgx_ui_set_value(ui, i, picture_now());
    } else if (what == DGX_UI_EVENT_ACTIVATED && loop_queue) {
        const dgx_ui_msg_t msg = {.what = MSG_WIFI_SETUP};
        xQueueSend(loop_queue, &msg, 0);
    }
}

static bool draw(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    (void)look, (void)now_ms;
    const dgx_ui_node_t    *n     = dgx_ui_node(ui, i);
    const int               value = dgx_ui_value_of(n);
    const dgx_image_file_t *file  = value == GEAR ? &gear : value == CONNECTED ? &connected : &connecting;
    const unsigned          index = value > CONNECTING ? (unsigned)(value - CONNECTING) : 0;
    dgx_image_t             image;
    if (index >= file->count || dgx_image_file_image(file, index, &image) != ESP_OK) {
        dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, n->h);
        return false;
    }
    const int x = n->x + (n->w - image.width) / 2, y = n->y + (n->h - image.height) / 2;
    if (paint->on_background) {
        dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, n->h);
    } else {
        /* the paper in four pieces round the picture, so that every pixel is written once */
        const int right = x + image.width, below = y + image.height;
        if (y > n->y) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, y - n->y);
        if (below < n->y + n->h) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, below, n->w, n->y + n->h - below);
        if (x > n->x) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, y, x - n->x, image.height);
        if (right < n->x + n->w) dgx_ui_lay_paper(paint, DGX_UI_PAPER, right, y, n->x + n->w - right, image.height);
    }
    const int              ink = value == GEAR ? main_time_color_accent : main_time_color_ink;
    const dgx_image_blit_t how = {.flags = DGX_IMAGE_SOFT | DGX_IMAGE_SILHOUETTE | (paint->on_background ? 0u : DGX_IMAGE_OPAQUE),
                                  .color = dgx_ui_color(paint, ink),
                                  .bg    = dgx_ui_color(paint, paint->paper),
                                  .scale = 1};
    dgx_image_blit(paint->scr, x - paint->ox, y - paint->oy, &image, &how);
    return false;
}

/* the finger alone: pressed and clicked, the focus left where it is */
static const dgx_ui_behavior_t tapped    = {0};
const dgx_ui_look_t            wifi_sign = {.draw = draw, .fill = DGX_UI_PAPER, .behavior = &tapped};
```

Make `main/home_names.h`. It holds what the page names of the program. The build cannot declare the look `wifi_sign` by
itself, so we give it a header, and then `timer()` is declared there too:

```c
#pragma once

#include "dgx_ui_msg.h"
#include "wifi_sign.h"

/* the take of the label of the time */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);
```

Add the second message to `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK      = 1, /* the ticker of the loop, once a second */
    MSG_WIFI_SETUP = 2, /* a tap on the Wi-Fi sign */
};
```

In `main/CMakeLists.txt` add `wifi_sign.c`, the pictures and `HEADERS home_names.h`:

```cmake
idf_component_register(SRCS "main.c" "wifi_sign.c")
dgx_image_need(wifi_gear PNG art/gear.png MASK BITS 4)
dgx_image_need(wifi_on PNG art/wifi.png MASK BITS 4)
dgx_image_need(wifi_connecting GIF art/connecting.gif MASK BITS 4)
dgx_ui_appearance(main_time.json)
dgx_ui_tree(home.json APPEARANCE main_time.json HEADERS home_names.h)
dgx_ui_texts(timer_texts timer)
dgx_font_need(timer SIZE 100px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${timer_texts} LETTERS "0123456789")  # size: 31.25% of the width
dgx_fonts_files()
```

Replace `main/main.c`:

```c
#include <stdlib.h>
#include <time.h>

#include "board_setup.h"
#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "dgx_ui_run.h"
#include "home.h"      /* made from home.json: home_add(); timer() declared too */
#include "main_time.h" /* made from main_time.json: main_time_appearance */
#include "messages.h"  /* MSG_CLOCK, MSG_WIFI_SETUP */
#include "wifi_sign.h"

/* the label's take: the clock's tick, the time written into the label */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    if (msg->what != MSG_CLOCK) return false;
    const time_t now = time(NULL);
    struct tm    tm;
    localtime_r(&now, &tm);
    dgx_ui_text_printf(ui, i, "%02d:%02d", tm.tm_hour, tm.tm_min);
    return true;
}

static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    (void)ui, (void)ctx;
    wifi_sign_queue(queue);
}

static bool message(dgx_ui_t *ui, const dgx_ui_msg_t *msg, void *ctx)
{
    (void)ui, (void)ctx;
    if (msg->what == MSG_WIFI_SETUP) board_setup_settings();
    return true;
}

void app_main(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); /* Berlin */
    tzset();
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    board_touch_t touch;
    const bool    touched = board_touch_start(&display, &touch);
    /* a board with no touch has no sign to tap, and waits for the phone here */
    const bool wifi = board_setup_start(&(board_setup_t){.name            = "CLOCK",
                                                         .pop             = "morphing",
                                                         .screen          = board_dgx_screen(&display),
                                                         .without_network = touched});
    wifi_sign_begin(wifi);
    dgx_ui_run(&(dgx_ui_run_t){.scr          = board_dgx_screen(&display),
                               .appearance   = &main_time_appearance,
                               .page         = home_add,
                               .pointer      = touched ? board_dgx_di_pointer(&touch) : NULL,
                               .mm_w         = display.mm_w,
                               .mm_h         = display.mm_h,
                               .tickers      = (const dgx_ui_run_ticker_t[]){{MSG_CLOCK, 1000}},
                               .ticker_count = 1,
                               .started      = started,
                               .message      = message});
}
```

`without_network` tells board-setup not to wait for the phone when there is no network, but to let the program run.
`board_setup_settings()` then opens the setup.

What should come out is told in step 11.

## The page of settings by hand (step 12)

Make `main/settings.html`. Here are a few time zones, add your own: `value` is a string as the variable `TZ` has it.

```html
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Clock settings</title>
    <style>
        body { font: 1rem/1.4 system-ui, sans-serif; max-width: 32rem; margin: 0 auto; padding: 1rem; color-scheme: light dark; }
        label { display: block; margin-top: 1rem; }
        input[type=text], select { width: 100%; box-sizing: border-box; font: inherit; padding: .5rem; }
        button { font: inherit; padding: .5rem 1.5rem; margin: 1.5rem .5rem 0 0; }
    </style>
</head>
<body>
    <h1>Clock settings</h1>
    <form method="post">
        <label for="timezone">Time zone</label>
        <select name="timezone" id="timezone">
            <option value="UTC0">UTC</option>
            <option value="GMT0BST,M3.5.0/1,M10.5.0">London</option>
            <option value="CET-1CEST,M3.5.0,M10.5.0/3" selected>Berlin, Paris, Rome, Madrid</option>
            <option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Kyiv, Athens, Helsinki</option>
            <option value="MSK-3">Moscow</option>
            <option value="&lt;+04&gt;-4">Tbilisi, Samara</option>
            <option value="&lt;+05&gt;-5">Almaty, Tashkent, Yekaterinburg</option>
            <option value="EST5EDT,M3.2.0,M11.1.0">New York, Toronto</option>
        </select>

        <label for="host_name">Name in the network</label>
        <input type="text" name="host_name" id="host_name" maxlength="31" value="" pattern="[A-Za-z0-9]([A-Za-z0-9\-]*[A-Za-z0-9])?">

        <label><input type="checkbox" name="clear_wifi"> Forget the Wi-Fi network</label>
        <label><input type="checkbox" name="clear_all"> Clear everything</label>

        <button type="submit">Save</button>
        <button type="submit" name="cancel" value="1" formnovalidate>Cancel</button>
    </form>
</body>
</html>
```

In `main/CMakeLists.txt` after `idf_component_register(...)` add:

```cmake
board_setup_form(settings.html)
```

In `main/main.c` add the header:

```c
#include "settings.h" /* made from settings.html: settings_t, settings_get() */
```

Take the time zone from the settings: replace the first two lines of `app_main()` with these:

```c
    settings_t settings;
    settings_get(&settings);
    setenv("TZ", settings.timezone, 1);
    tzset();
```

and give the form to board-setup, by a line added to the call of `board_setup_start()`:

```c
                                                         .form            = &settings_form,
```

What should come out is told in step 12.

## The sensor by hand (step 13)

First what both ways share: the module, the cable and the version of boards, at [the beginning of step 13](#13-add-a-sensor).

**The board.** Without an agent the board with the sensor can be made in the editor with the mouse, by the same blocks in
the tab "select", or written as a file. The file is shorter. Make `components/local-boards/boards/my_ui_project_jc3248w535/board.json`:

```json
{
    "format": "jef-sure/boards",
    "format_version": 2,
    "kind": "project",
    "name": "my_ui_project_jc3248w535",
    "extends": "jc3248w535",
    "title": "Guition JC3248W535 with AHT10 module",
    "buses": {"i2c": {"i2c1": {"sda": 17, "scl": 18}}},
    "modules": {"climate": {"module": "aht10_module", "on": {"i2c.i2c1": {}}, "supply": {"VIN": "3V3"}}}
}
```

- `extends` is the board of the catalog the module is added to;
- `buses` is the I2C bus on the pins of the connector P3: SDA on GPIO 17, SCL on GPIO 18;
- `modules` is the AHT10 module on that bus, fed 3.3 V.

Choose this board together with its computer:

```sh
python3 managed_components/jef-sure__boards/tools/board_select.py host --as my_ui_project_jc3248w535 .
```

Repeat points 2, 3 and 5 of step 4 and build once (`idf.py build`): after that the builder knows the display of the new
board. Connect the module by the table of step 13.

**The font.** Under "Fonts" press "Add a font":

- the name `reading`;
- in "Face" type `Condensed` and choose "DejaVu Sans · Condensed Bold";
- the unit "% of the width", the number 12.5: the builder says it is 40 pixels;
- leave "Letters besides" as it is.

Press "Add the font" under the form.

**The style.** In the tab "Appearance", under "Styles", type `reading` into the field "a new style's name" and press
"Add". A new style takes the first font of the project, `timer`. Choose `reading` in its `fonts`, set `align` to `center`
and check `middle` in `flags`. Go back to the tab "Widget".

**The label.** Click the last box in the tree, the lower third, and press "+ Add a widget", "Label": it goes into the
box. Give it:

- in "Content": "Text" `--.- °C   -- %` (three spaces between °C and the dashes), "Text style" `reading`;
- in "Layout": check "to the full width" and "take the rest";
- in the group "For the program's code": "Name for the program" `climate`, "Text buffer, bytes" 24, "Messages" "a new
  name…" and `climate`.

Save: Ctrl+S.

### What came out

The lower box of `main/home.json` is now (the order of the keys may differ):

```json
      {
        "kind": "box",
        "flags": ["column", "rest"],
        "children": [
          {
            "kind": "label",
            "id": "climate",
            "flags": ["stretch", "rest"],
            "style": "reading",
            "text": "--.- °C   -- %",
            "text_size": 24,
            "take": "climate"
          }
        ]
      }
```

In `main/main_time.json` a second style stands beside `text`:

```json
    "reading": {"fonts": ["reading"], "align": "center", "flags": ["middle"]}
```

and at the end of `main/CMakeLists.txt`, the lines of the font:

```cmake
dgx_ui_texts(reading_texts reading)
dgx_font_need(reading SIZE 40px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${reading_texts} LETTERS "0123456789")  # size: 12.5% of the width
```

The font takes the characters `-`, `.`, `°`, `C` and `%` from the text of the label, and the digits from `LETTERS`. A
buffer of 24 bytes holds `-12.5 °C   100 %` too: the `°` takes two bytes in UTF-8.

**The program.** boards starts the sensor: `board_sensor_start()` finds the sensor of humidity on the board and starts it
as its library does, and `board_aht10()` gives the handle of that library. The program reads it itself, through the
library k0i05/esp_ahtxx, which boards added to the project with the board. A reading waits for the sensor about 80 ms, so
it runs in a task of its own, and the loop of the page does not wait. Every 2 seconds the task sends the message
`MSG_CLIMATE`, and the label takes it in the function `climate()`.

Add the third message to `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK      = 1, /* the ticker of the loop, once a second */
    MSG_WIFI_SETUP = 2, /* a tap on the Wi-Fi sign */
    MSG_CLIMATE    = 3, /* a measurement of the sensor, every 2 s */
};
```

Make `main/climate.h`:

```c
#pragma once

#include <stdbool.h>

#include "dgx_ui.h"
#include "dgx_ui_msg.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* the take of the label of the sensor: MSG_CLIMATE written into it */
bool climate(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);

/* the task of the sensor started: every 2 s a measurement, sent to the loop's queue */
void climate_start(QueueHandle_t queue);
```

and `main/climate.c`:

```c
#include "climate.h"

#include "boards.h"
#include "boards_esp_ahtxx.h"
#include "dgx_ui_post.h"
#include "dgx_ui_text.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "messages.h"

static const char *TAG = "climate";

/* one measurement: what the message MSG_CLIMATE carries */
typedef struct {
    float temperature; /* °C */
    float humidity;    /* %RH */
} measurement_t;

/* The sensor started by boards, then read here, through its library: the reading waits for the sensor about 80 ms,
   so it runs in a task of its own, and the loop of the page never waits. The AHT10 asks for 2 s between measurements. */
static void climate_task(void *queue)
{
    board_sensor_t sensor;
    ahtxx_handle_t aht10 = board_sensor_start(BOARD_ROLE_HUMIDITY, &sensor) ? board_aht10(&sensor) : NULL;
    if (!aht10) {
        ESP_LOGW(TAG, "the board has no AHT10");
        vTaskDelete(NULL);
    }
    for (;;) {
        measurement_t now;
        if (ahtxx_get_measurement(aht10, &now.temperature, &now.humidity) == ESP_OK) dgx_ui_post(queue, MSG_CLIMATE, &now, sizeof now);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void climate_start(QueueHandle_t queue)
{
    xTaskCreate(climate_task, "climate", 4096, queue, 4, NULL);
}

bool climate(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    measurement_t now;
    if (dgx_ui_msg_copy(msg, MSG_CLIMATE, &now, sizeof now) != ESP_OK) return false;
    dgx_ui_text_printf(ui, i, "%.1f °C   %.0f %%", now.temperature, now.humidity);
    return true;
}
```

In `main/home_names.h` include `climate.h`: it declares the function `climate()` the page names.

```c
#pragma once

#include "climate.h"
#include "dgx_ui_msg.h"
#include "wifi_sign.h"

/* the take of the label of the time */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);
```

In `main/CMakeLists.txt` add `climate.c` to `SRCS`:

```cmake
idf_component_register(SRCS "main.c" "wifi_sign.c" "climate.c")
```

In `main/main.c` include the header:

```c
#include "climate.h"
```

and start the task of the sensor in `started()`, beside the queue of the sign:

```c
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    (void)ui, (void)ctx;
    wifi_sign_queue(queue);
    climate_start(queue);
}
```

On the computer boards has a stand-in for the library: there is no sensor, `board_aht10()` returns `NULL`, the task writes
one line to the log and ends, and the dashes stay on the display. So the program needs no `#if`: the same code builds for
the board and for the window.

What should come out is told in step 13.

# Reference

## The files of the project

| File | Who writes it | What is in it |
| --- | --- | --- |
| `main/home.json` | the builder | the page: the widgets and their places |
| `main/main_time.json` | the builder | colours, styles and looks |
| `main/CMakeLists.txt` | the builder and you | what is built: the page, the font, the pictures, the settings |
| `main/main.c`, `main/messages.h` | you or the agent | the program |
| `main/wifi_sign.*`, `main/home_names.h`, `main/art/` | you or the agent | the Wi-Fi sign |
| `main/settings.html` | you or the agent | the page of settings |
| `main/climate.*` | you or the agent | the sensor: the task that reads it, and the function of the label |
| `components/local-boards/`, `selection.json` | the editor of boards, or you | the board of the program: the JC3248W535 with an AHT10 module |
| `sdkconfig.defaults` | you | settings of the build, for all boards |
| `sdkconfig.defaults.<board>`, `CMakePresets.json` | `board_select.py` | the boards chosen |

## When something is wrong

| What you see | Why, and what to do |
| --- | --- |
| `idf.py: command not found` | ESP-IDF is not activated: the command of step 1, or the terminal "ESP-IDF: Open ESP-IDF Terminal" |
| `IDF_TARGET` is not the target | the terminal is of the previous board: open a new one or run `unset IDF_TARGET` |
| the agent sees no pages and no tools `ui_` | `boards_mcp.py --install` was run before dgx-ui: run it again and restart the agent |
| the builder's page does not answer | the server restarted: ask the agent for a new link, or run `--serve` again |
| the panel with the display is cut off | a zoom was chosen by hand: choose 1× in the button of the screen at the upper right |
| a label is not seen right after an edit | the font is made anew for the new letters; "the font … is being made…" stands over the panel meanwhile |
| the style `text` has no font | the appearance was made before the font: "Appearance", "Styles", `text`, "Add a font" |
| `'wifi_sign' undeclared` or `'timer' undeclared` | no `home_names.h`, or no `HEADERS home_names.h` in `dgx_ui_tree()` |
| `undefined reference to 'wifi_event'` | `wifi_sign.c` is not in `SRCS` |
| "look wifi_sign: the program draws it; here a frame with its name" | no error: the builder cannot draw a look of the program |
| on another board the time is small or does not fit | the font was counted for the previous display: press "Recount" under the font in the builder |
| the digits are not in the middle, the program is large | the line of the font has `TEXTS home.json`, as older builders wrote it: replace it with `TEXTS ${timer_texts}` and add `dgx_ui_texts()` (step 6) |
| `app partition is too small` | no lines of step 10 in `sdkconfig.defaults`. On ESP-IDF 5, also delete `sdkconfig.<board>` after adding them |
| the board restarts again and again, the log says `stack overflow in task main` | no line of the stack in `sdkconfig.defaults` (step 1). On ESP-IDF 5, also delete `sdkconfig.<board>` after adding it |
| the builder shows a display of 320 x 240 | the new board has not been built yet: `idf.py build`, then reload the page of the builder |
| dashes on the board, and `the board has no AHT10` in the log | the module does not answer: check the wires by the card of the kit, SDA and SCL not swapped, and the module on P3 |
| dashes on the computer, and `the board has no AHT10` in the log | no error: the computer has no sensor |
| `boards_esp_ahtxx.h: No such file or directory` in the build for the computer | boards is older than 0.2.7: raise its version as the beginning of step 13 says |
| the editor puts the module elsewhere than P3, and its supply wires nowhere | boards is older than 0.2.7: raise its version as the beginning of step 13 says |
| the flash does not connect to the port | a monitor or an agent holds the port: close the monitor, stop the reading of the log |
| the clock shows a wrong time | with no network it is as it should be; with the Wi-Fi sign, check the time zone |

## What next

- [Getting started](getting-started.md): a program with a sensor, written without the builder.
- [How it works](how-it-works.md): the layout, the messages, the drawing.
- [Cookbook](cookbook.md): buttons, lists, sliders, pages and transitions.
- [API reference](api.md): every call, and the keys of the descriptions.
