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

![A clock: the time in large digits at a third of the display's height, a Wi-Fi sign in the upper left corner, at the bottom two lines: a thermometer with the temperature and a drop with the humidity](../images/beginners-window.png)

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
  sudo apt install build-essential libsdl2-dev libbsd-dev libfreetype-dev pkg-config fontconfig fonts-dejavu
  ```

- On Windows, the same in WSL 2, the Linux inside Windows: `wsl --install -d Ubuntu` in PowerShell, then ESP-IDF 6.1
  and the line above in the terminal of Ubuntu, and every command of this guide there too. Keep the project in the home
  folder of Ubuntu (`~`), not on the disk of Windows under `/mnt/c`, where a build is much slower. The window on the
  computer opens on the desktop of Windows by itself: WSL shows the windows of Linux there. VS Code opens a folder of
  WSL by its extension WSL: `code .` in the terminal of Ubuntu. The USB port of a board is given to WSL from Windows by
  usbipd-win, as [step 9](#9-run-it-on-the-board) tells.
- VS Code with the extensions ESP-IDF and CMake Tools.
- A board. Here it is the Guition JC3248W535: an ESP32-S3, a display of 320 x 480, a touch panel. For another board, put
  its name from [the table of boards](https://github.com/jef-sure/esp32-component-boards/blob/main/README.md) in place
  of `jc3248w535`; if it is not there, see [If your board is not in the catalog](#if-your-board-is-not-in-the-catalog).
  Wi-Fi needs a chip with both Wi-Fi and Bluetooth LE: an ESP32-S2 or an ESP32-P4 will not do. The steps before the
  ninth need no board: they run in the window on the computer.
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

## 2. Add dgx-ui

```sh
idf.py add-dependency "jef-sure/dgx-ui^0.1.21"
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

### If your board is not in the catalog

The catalog of boards is the table of boards in its README. If your board is not there:

1. **Choose in the editor of boards.** In [the editor of
   boards](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/en/getting-started.md#no-board-chosen-yet-the-editor)
   put a display and a touch panel on the canvas: on the right come the boards of the catalog that have them, and the
   card of each tells what is on which pins.

   ![The editor of boards: the blocks Display and Touch panel on the canvas, the boards that fit on the right, the first the Guition JC4827W543C with the display and the touch on the board](../images/beginners-en-boards.png)

   A development board, such as the ESP32-S3 DevKit, with a display module does as well. The module is chosen in the
   "Part" of the block Display, for instance "2.8-inch TFT on an ILI9341, SPI, with touch and an SD slot", a module with
   touch: on the right stay the boards the editor wires it to, and the card gives the wires by the labels of the
   module's contacts. A module with touch is wired from boards 0.2.8 on (its version is in the line `jef-sure/boards` of
   `main/idf_component.yml`).

   ![The editor of boards: the 2.8-inch module on an ILI9341 with touch pinned in the block Display, on the right the card of the ESP32-S3 DevKit with its notes and the wires to the module](../images/beginners-en-devkit.png)

   Read the notes of the card. The module's jumper J1 is closed when VCC takes 3.3 V, and open at 5 V. The module's
   touch calibration is approximate: it is measured on the board, see
   [The touch calibration](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/en/calibration.md#the-touch-calibration).

   With a module without touch, take the block Touch panel off the canvas. With no touch the Wi-Fi sign of step 11
   cannot be tapped, and only the phone opens the setup.

   The editor writes a board of the program, `my_ui_project_<board>`, and the computer `host_my_ui_project_<board>`:
   put them in place of `jc3248w535` and `host_jc3248w535`. Step 13 adds the sensor to the board the same way.

2. **A board of your own.** A board the catalog has not can be described in the program itself, in
   `components/local-boards/`: [A board of your own, outside the
   component](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/en/adding-a-board.md#a-board-of-your-own-outside-the-component).
   And for it to come into the catalog, send a report of it: [Or send a
   report](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/en/adding-a-board.md#or-send-a-report).

3. **No board yet.** Steps 1–8 run in the window on the computer: choose in the table a board with a display of the size
   of yours, and build the pages for it.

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
   board will draw it. A project with no page opens on the gallery: pages from examples and the card "An empty page".
   For the clock of this guide the agent fills the card "An empty page".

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

On Windows the USB port belongs to Windows, and WSL gets it by
[usbipd-win](https://learn.microsoft.com/windows/wsl/connect-usb). Install it once, in PowerShell:

```powershell
winget install --interactive --exact dorssel.usbipd-win
```

Plug the board in and list the USB devices. The board's line is the one that is gone when the board is unplugged. A
board on the chip's own USB, as this one, is `303a:1001`, "USB JTAG/serial debug unit"; a board with a converter chip
is `1a86:7523` (CH340) or `10c4:ea60` (CP210x). Its BUSID, such as `2-3`, is in the first column:

```powershell
usbipd list
```

Share it once, in PowerShell run as administrator:

```powershell
usbipd bind --busid 2-3
```

and give it to Ubuntu after every plugging in, in an ordinary PowerShell:

```powershell
usbipd attach --wsl --busid 2-3
```

In Ubuntu, `ls /dev/ttyACM* /dev/ttyUSB*` then shows the port's name: `/dev/ttyACM0` for the chip's own USB,
`/dev/ttyUSB0` for a converter.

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

Make `sdkconfig.defaults` in the root of the project with these lines (if the file is there already, add them at its
end):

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
| the Wi-Fi sign filling up, one bar at a time | it is connecting |
| the Wi-Fi sign | it is connected |

A tap on the sign opens the setup of Wi-Fi, and once the board knows a network, the settings.

dgx-ui brings a font of icons, Material Symbols of Google: a text of it shows icons, as a text of letters shows letters.
The sign is a button whose text is one icon, and the program changes the icon.

This takes dgx-ui 0.1.18 or later. Look at the line `jef-sure/dgx-ui` in `main/idf_component.yml`: if its version is
lower, write `^0.1.18`, run `idf.py reconfigure` and restart the agent.

> Add a Wi-Fi sign to the upper left corner: a button of an icon of the icons of dgx-ui, 40 pixels. When Wi-Fi is not set
> up it shows the icon settings, while it connects wifi_1_bar, wifi_2_bar and wifi in turn, and when it is connected wifi.
> With no network the clock must run, and a tap on the sign opens the setup of board-setup.

The agent fills the form of the font of the icons, with the four icons the program writes. Go in this order:

1. press "Add the font" under the form;
2. when the agent has put the button, save the page (Ctrl+S);
3. say "copy it";
4. build.

If you build between the second and the third, the build stops: the page already names a function the program has not
yet.

### What came out

![The page with the sign: a gear in the upper left corner, the time below it](../images/beginners-en-sign.png)

The builder draws the button with the icon the page gives it, the gear: the icons of the moment are the program's. Build
it and run it on the computer (step 8). The Wi-Fi sign is in the corner at once: the computer has its network.

On a board that keeps no network there are a gear and the clock. Tap the gear: the board restarts and shows the QR code.
After the setup the sign fills up bar by bar, and once the board is connected, the whole Wi-Fi sign stays. If the board
already knows a network from step 10, there is no gear.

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

You need an AHT10 module (a small board with four holes, VIN, GND, SCL, SDA) and a cable with an HC 1.25 connector of 4
contacts (the same connector is sold as JST 1.25 4P too, the name the request to the agent below uses) at one end and
2.54 mm sockets at the other. The holes of the module are for soldering: solder in the header that comes with it, or the
wires themselves.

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

> In the lower third show the temperature and the humidity of the AHT10 in two lines: in the first the icon
> device_thermostat and the temperature like 21.4 °C, in the second the icon humidity_percentage and the humidity like
> 46 %. The icons in the font of the icons, in the colour accent; the numbers in a font reading, DejaVu Sans Condensed
> Bold at 12.5 % of the display's width, from the left edge. Name the labels temperature and humidity; their functions
> temperature and humidity take the message MSG_CLIMATE. boards starts the sensor, and the program reads it through its
> library in a task of its own every 2 seconds, with no #if.

The agent fills the form of the font `reading`: press "Add the font". Then it makes the style, the look of the icons and
the two lines of the labels. Then as before: save the page (Ctrl+S), say "copy it", put into `CMakeLists.txt` what the
agent names (the line `dgx_ui_program(climate.c)` at the end), and build.

### What came out

![The page in the builder: in the lower third a thermometer and a drop with dashes in place of the temperature and the humidity, the label of the temperature selected](../images/beginners-en-climate.png)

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
Started from one, the project builds and runs at once, and the page is yours to change from there. The pages of the
examples are drawn in points of a frame of 320 x 240 and grow with the display, standing or lying.

1. In the tab "pages", press "+ New page" under the pages. A project of no page shows the gallery at once.

   ![The gallery: seven pages drawn at the screen of the project, 320 x 480 standing, and the card of an empty page with its name and its button](../images/beginners-en-gallery.png)

2. Click Clock. Its sheet shows the page live, what its program's part does, and the files Start writes.

   ![The sheet of the example Clock: the page in the panel, and at the right what it is and what Start writes](../images/beginners-en-example.png)

3. Press "Start from this example". The builder writes the page, its appearance, `main/clock.c` and their lines at
   the end of `main/CMakeLists.txt`, and `main/main.c` too while it is as the project was made. "Undo" at the foot
   takes it all back.
4. Build and run it as steps 8 and 9 say.

A main source of your own is not written over: the tab "Page" shows the lines to paste into it.

From here the guide follows the page made by hand. Its steps 7 and 10–13 change the `main/main.c` of step 7, which
starts the display itself; the `main/main.c` of an example is one call of `board_dgx_ui_run()`. Clock from the network
already does what steps 10 and 11 add: the time from the network, set up from a phone, and the state of the connection.
To go on with the guide, make the empty page of step 6.

## The page by hand (step 6)

The builder names the properties in words; the key of the file and what a property does show when the mouse is over its
name. While a field is edited, a line about it stands under it.

**The page.** At the right, in the gallery's card "An empty page", leave the name `home` and press "Make the page". An
empty page shows on the panel, with the buttons of its first widget. The foot of the builder says what was written, with
"Undo", which takes it back.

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

**The font of the icons.** Under "Fonts" press "Add a font":

- the name `icons`;
- in "Face" type `icons` and choose "Material Symbols Rounded · Fill · icons of dgx-ui";
- the unit "% of the width", the number 12.5: the builder says it is 40 pixels;
- under "Letters besides" press "Icon…", and in the choice type a part of a name and click the icon: `settings`,
  `wifi_1_bar`, `wifi_2_bar`, `wifi`. These are the icons the program writes; their names stand under the button.

Press "Add the font" under the form. The builder writes at the end of `main/CMakeLists.txt`:

```cmake
dgx_ui_texts(icons_texts icons ICONS)
dgx_ui_icons(icons_more settings wifi_1_bar wifi_2_bar wifi)
dgx_font_need(icons SIZE 40px BITS 4 SOURCE ${DGX_UI_ICONS_FONT} TEXTS ${icons_texts} ${icons_more})  # size: 12.5% of the width
```

- `SOURCE ${DGX_UI_ICONS_FONT}` is the font of the icons dgx-ui brings.
- `dgx_ui_texts(... ICONS)` gives it the icons the pages show.
- `dgx_ui_icons()` gives it the icons the program writes, by their names.

**The style.** In the tab "Appearance", under "Styles", type `icon` into the field "a new style's name" and press "Add".
Choose `icons` in its `fonts`, set `align` to `center` and check `middle` in `flags`. Go back to the tab "Widget".

**The button.** In the tree select the first box of "take the rest", the one above the label, and in its "Layout"
uncheck "in a column": the sign is then placed by both numbers of "Place". "+ Add a widget", "Button": it goes into that
box. Give it:

| Property | Key | Value |
| --- | --- | --- |
| Look | `look` | "One line of text": a text with no face of a button |
| Text | `text` | "Icon…" under the text, and `settings` |
| Text style | `style` | `icon` |
| Place | `at` | 4 and 4 |
| Size | `want` | 48 and 48 |
| Name for the program | `id` | `wifi` |
| Text buffer, bytes | `text_size` | 8 |
| Events | `on_event` | "a new name…" and `wifi_event` |
| Tick, ms | `tick_ms` | 300 |

The last four are in the group "For the program's code". Save: Ctrl+S.

The box in `main/home.json` (the order of the keys may differ):

```json
          {
            "kind": "box",
            "flags": ["rest"],
            "children": [
              {
                "kind": "button",
                "id": "wifi",
                "look": "text",
                "style": "icon",
                "text": "",
                "text_size": 8,
                "at": [4, 4],
                "want": [48, 48],
                "on_event": "wifi_event",
                "tick_ms": 300
              }
            ]
          },
```

`""` is the icon `settings`: the builder shows it by its name, `[settings]`.

**The program.** Every 300 ms the button is told a tick, and `wifi_event()` writes the icon of the moment into it, by its
name from `dgx_ui_icons.h`. A tap tells it `DGX_UI_EVENT_ACTIVATED`, and `board_setup_settings()` restarts the board into
the setup. Replace `main/main.c`:

```c
#include <stdlib.h>
#include <time.h>

#include "board_setup.h"
#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "dgx_ui_icons.h"
#include "dgx_ui_run.h"
#include "home.h"      /* made from home.json: home_add(); timer() and wifi_event() declared too */
#include "main_time.h" /* made from main_time.json: main_time_appearance */
#include "messages.h"

static bool wifi_started; /* board-setup started Wi-Fi: the board knows a network */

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

/* the Wi-Fi sign, a button of an icon: at each tick the icon of the moment, a tap opens the setup */
void wifi_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    static const char *const connecting[] = {DGX_UI_ICON_WIFI_1_BAR, DGX_UI_ICON_WIFI_2_BAR, DGX_UI_ICON_WIFI};
    static unsigned          frame;
    if (what == DGX_UI_EVENT_ACTIVATED) board_setup_settings();
    if (what != DGX_UI_EVENT_TICK) return;
    if (!wifi_started) dgx_ui_text_set(ui, i, DGX_UI_ICON_SETTINGS);
    else if (board_setup_connected()) dgx_ui_text_set(ui, i, DGX_UI_ICON_WIFI);
    else dgx_ui_text_set(ui, i, connecting[frame++ % 3]);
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
    wifi_started = board_setup_start(&(board_setup_t){.name            = "CLOCK",
                                                      .pop             = "morphing",
                                                      .screen          = board_dgx_screen(&display),
                                                      .without_network = touched});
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
"Add". A new style takes the first font of the project, `timer`. Choose `reading` in its `fonts`, set `align` to `left`
and check `middle` in `flags`: the numbers start from one edge, right after the icons.

**The look of the icons.** Under "Looks" type `icon` into the field "a new look's name", choose "One line of text" in
"its draw" and press "Add". In its "params" set `ink` to `accent` and `paper` to "null, what lies under": the icons are
drawn in the colour accent, straight on the page. Go back to the tab "Widget".

**Two lines.** Click the last box in the tree, the lower third, and give it "Padding" 8; it stays "in a column". Add two
boxes into it: both times click the lower third, "+ Add a widget", "Box". In the "Layout" of each of them check "in a
row" ("in a column" is unchecked by it), "to the full width" and "take the rest": the lines share the lower third
equally.

**The labels.** Two labels in each line: click the line, "+ Add a widget", "Label": it goes into it; then, while that
label is selected, "Label" once more: it goes after it. In the first line the icon of the temperature and the
temperature, in the second the icon of the humidity and the humidity.

| | The icon of the temperature | The temperature | The icon of the humidity | The humidity |
| --- | --- | --- | --- | --- |
| Look | `icon` | | `icon` | |
| Text | "Icon…", `device_thermostat` | `--.- °C` | "Icon…", `humidity_percentage` | `-- %` |
| Text style | `icon` | `reading` | `icon` | `reading` |
| Layout | "to the full height" | "to the full height", "take the rest" | "to the full height" | "to the full height", "take the rest" |
| Size, wide | 96 | | 96 | |
| Name for the program | | `temperature` | | `humidity` |
| Text buffer, bytes | | 16 | | 8 |
| Messages | | "a new name…", `temperature` | | "a new name…", `humidity` |

Save: Ctrl+S.

### What came out

The lower box of `main/home.json` is now (the order of the keys may differ):

```json
      {
        "kind": "box",
        "flags": ["column", "rest"],
        "pad": 8,
        "children": [
          {
            "kind": "box",
            "flags": ["row", "stretch", "rest"],
            "children": [
              {
                "kind": "label",
                "flags": ["stretch"],
                "look": "icon",
                "style": "icon",
                "text": "",
                "want": [96, 0]
              },
              {
                "kind": "label",
                "id": "temperature",
                "flags": ["stretch", "rest"],
                "style": "reading",
                "text": "--.- °C",
                "text_size": 16,
                "take": "temperature"
              }
            ]
          },
          {
            "kind": "box",
            "flags": ["row", "stretch", "rest"],
            "children": [
              {
                "kind": "label",
                "flags": ["stretch"],
                "look": "icon",
                "style": "icon",
                "text": "",
                "want": [96, 0]
              },
              {
                "kind": "label",
                "id": "humidity",
                "flags": ["stretch", "rest"],
                "style": "reading",
                "text": "-- %",
                "text_size": 8,
                "take": "humidity"
              }
            ]
          }
        ]
      }
```

In `main/main_time.json` a second style stands beside `text`, and the look of the icons:

```json
    "reading": {"fonts": ["reading"], "align": "left", "flags": ["middle"]}
```

```json
  "looks": {
    "icon": {"draw": "text", "params": {"ink": "accent", "paper": null}}
  }
```

and at the end of `main/CMakeLists.txt`, the lines of the font:

```cmake
dgx_ui_texts(reading_texts reading)
dgx_font_need(reading SIZE 40px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${reading_texts} LETTERS "0123456789")  # size: 12.5% of the width
```

The font `reading` takes the characters `-`, `.`, `°`, `C` and `%` from the texts of the labels, and the digits from
`LETTERS`. The two icons go into the font of the icons by themselves: `dgx_ui_texts(... ICONS)` of step 11 gives it the
icons of the pages.

**The program.** boards starts the sensor: `board_sensor_start()` finds the sensor of humidity on the board and starts it
as its library does, and `board_aht10()` gives the handle of that library. The program reads it itself, through the
library k0i05/esp_ahtxx, which boards added to the project with the board. A reading waits for the sensor about 80 ms, so
it runs in a task of its own, and the loop of the page does not wait. Every 2 seconds the task sends the message
`MSG_CLIMATE`. Both labels read it, each in its own function, `temperature()` and `humidity()`: a message two widgets
read is claimed by neither, so each returns `false`.

Add the second message to `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK   = 1, /* the ticker of the loop, once a second */
    MSG_CLIMATE = 2, /* a measurement of the sensor, every 2 s */
};
```

Make `main/climate.h`:

```c
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* the task of the sensor started: every 2 s a measurement, sent to the loop's queue as MSG_CLIMATE */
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
#include "home.h" /* made from home.json: temperature() and humidity() declared */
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

/* The takes of the two labels: each writes its value of MSG_CLIMATE. The message is for both, so neither claims it. */
bool temperature(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    measurement_t now;
    if (dgx_ui_msg_copy(msg, MSG_CLIMATE, &now, sizeof now) == ESP_OK) dgx_ui_text_printf(ui, i, "%.1f °C", now.temperature);
    return false;
}

bool humidity(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    measurement_t now;
    if (dgx_ui_msg_copy(msg, MSG_CLIMATE, &now, sizeof now) == ESP_OK) dgx_ui_text_printf(ui, i, "%.0f %%", now.humidity);
    return false;
}
```

`temperature()` and `humidity()` are declared by `home.h`, which the build makes of the page.

At the end of `main/CMakeLists.txt` add the line that joins `climate.c` to the program; the builder's tab "Page" then
lists it among the program's files:

```cmake
dgx_ui_program(climate.c)
```

In `main/main.c` include the header:

```c
#include "climate.h"
```

start the task of the sensor when the loop starts, a function before `app_main()`:

```c
/* the loop started: the task of the sensor, its messages to the loop's queue */
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    (void)ui, (void)ctx;
    climate_start(queue);
}
```

and give it to `dgx_ui_run()`, the last two lines of its call:

```c
                               .ticker_count = 1,
                               .started      = started});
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
| `main/settings.html` | you or the agent | the page of settings |
| `main/climate.*` | you or the agent | the sensor: the task that reads it, and the functions of its labels |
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
| `undefined reference to 'wifi_event'` or `'temperature'` | the page names a function the program has not yet: copy the code, then build |
| a square in place of an icon | the font of the icons has not that icon: one the program writes goes into `dgx_ui_icons()` of its need, "Icon…" under "Letters besides" in the builder |
| `dgx_ui_icons(...): <name>: no icon of that name` | a name of no icon: the names are those of the choice of an icon in the builder |
| the builder shows a gear where the board shows the Wi-Fi sign | no error: the page gives the first icon, the program changes it while it runs |
| on another board the time is small or does not fit | the font was counted for the previous display: press "Recount" under the font in the builder |
| the digits are not in the middle, the program is large | the line of the font has `TEXTS home.json`, as older builders wrote it: replace it with `TEXTS ${timer_texts}` and add `dgx_ui_texts()` (step 6) |
| `app partition is too small` | no lines of step 10 in `sdkconfig.defaults`. On ESP-IDF 5, also delete `sdkconfig.<board>` after adding them |
| the board restarts again and again, the log says `stack overflow in task main` | boards older than 0.2.6, which does not give `app_main` 8 KB of stack: raise its version as the beginning of step 13 says, and run `board_select.py` of step 3 again |
| the builder shows a display of 320 x 240 | the new board has not been built yet: `idf.py build`, then reload the page of the builder |
| dashes on the board, and `the board has no AHT10` in the log | the module does not answer: check the wires by the card of the kit, SDA and SCL not swapped, and the module on P3 |
| dashes on the computer, and `the board has no AHT10` in the log | no error: the computer has no sensor |
| `Unknown CMake command "dgx_ui_icons"` | dgx-ui is older than 0.1.18: raise its version as the beginning of step 11 says |
| `boards_esp_ahtxx.h: No such file or directory` in the build for the computer | boards is older than 0.2.7: raise its version as the beginning of step 13 says |
| the editor puts the module elsewhere than P3, and its supply wires nowhere | boards is older than 0.2.7: raise its version as the beginning of step 13 says |
| the flash does not connect to the port | a monitor or an agent holds the port: close the monitor, stop the reading of the log |
| the clock shows a wrong time | with no network it is as it should be; with the Wi-Fi sign, check the time zone |

## What next

- [Getting started](getting-started.md): a program with a sensor, written without the builder.
- [How it works](how-it-works.md): the layout, the messages, the drawing.
- [Cookbook](cookbook.md): buttons, lists, sliders, pages and transitions.
- [API reference](api.md): every call, and the keys of the descriptions.
