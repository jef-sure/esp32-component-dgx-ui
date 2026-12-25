# Tcl: a panel for a TCL air conditioner

A wall panel for a split air conditioner of the brand TCL, on an ESP32 with a touch display: no cloud, no Wi-Fi, no
smart home. It stands in place of the Wi-Fi module of the air conditioner, speaks to it by a UART, and is one script in
the language Tcl. The language Tcl and the brand TCL share the name alone, and here they meet.

![The panel: a dial at 22° in blue, over it the room's temperature; at the right the tiles Mode, Cool, Preset, None, Fan, Auto, and Swing, Vertical](../../docs/images/example-tcl_aircon.png)

- The dial sets the temperature, 16 to 31 °C, by the finger or by - and +; it has the colour of the mode.
- A touch on a tile takes its next value. Mode: Off, Auto, Cool, Heat, Dry, Fan. Preset: None, Eco, Sleep, Comfort. Fan:
  Auto, Quiet, five speeds, Turbo. Swing of the louvres: Off, Vertical, Horizontal, Both.
- Over the dial is the room's temperature, as the air conditioner measures it. What its own remote control sets, the
  panel shows within 5 seconds.
- On a screen that stands, as that of the JC3248W535, the tiles lie two by two under the dial.
- Until an air conditioner has answered, the panel plays one and says Demo: a board alone on the desk works too. When
  one that answered is silent, it says No answer.

## Build it

For the CYD, ESP32-2432S028R, one of the boards of [jef-sure/boards](https://github.com/jef-sure/esp32-component-boards):

```sh
compote project create-from-example -p my_aircon jef-sure/dgx-ui:tcl_aircon
cd my_aircon
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py cyd_s028r .
idf.py --preset cyd_s028r build flash monitor
```

## Which air conditioners

Those whose Wi-Fi module speaks the protocol of the ESPHome component
[tclac](https://github.com/I-am-nightingale/tclac), whose page lists the models: split units of TCL, and others made on
the same board. The name on the case does not settle it. Units sold as Kältebringer come with three protocols, as their
owners found in
[a thread of the simon42 forum](https://community.simon42.com/t/tcl-kaeltebringer-split-klimaanlagen-lokal-steuern-smart-mit-esp32-home-assistant-ganz-ohne-tuya-oder-cloud/58458)
(in German, with photographs of the modules and connectors):

| The unit | Its protocol | This panel |
| --- | --- | --- |
| TCL, and a part of Kältebringer | that of tclac: 9600 baud, a packet begins with `BB` | works |
| with a USB module named SmartKit | Midea | does not |
| Kältebringer R290, KBO12 and KBO18, with a module WBR1 | Tuya: 9600 baud, a packet begins with `55 AA` | does not |

With a unit of another protocol the panel stays at Demo, whichever way the wires go. ESPHome has components for both of
the others, `midea` and `tuya`.

## The wires

Switch the air conditioner off the mains before you open it, and unplug its Wi-Fi module: the panel takes its connector,
and the maker's app no longer reaches the unit.

| Air conditioner | The panel | On the CYD |
| --- | --- | --- |
| 5V | the 5 V supply | the connector P1, VIN |
| GND | GND | GND of CN1 or P1 |
| TX, 5 V | RX, `set rx 27` of `main/app.tcl` | CN1, GPIO27, through a divider: 10 kΩ from TX to RX, 20 kΩ from RX to GND |
| RX | TX, `set tx 22` | CN1, GPIO22 |

A pin of an ESP32 takes 3.3 V: without the divider the 5 V of the air conditioner may damage it. One owner measured 5 V
on its RX as well, so a level shifter of two channels, 3.3 V to 5 V, in both lines is the safer way; it takes the place
of the divider. The marks TX and RX on the board of the air conditioner may be those of the other end: when the panel
stays at Demo, change the two wires over. On another board name two free pins at the top of `main/app.tcl`: an
ESP32-S3 has no GPIO22, and its GPIO27 is a line of the flash. On the JC3248W535 GPIO16 and GPIO15 are free, on P2.

**A USB socket for the module is not USB.** On the units of TCL a USB-A socket carries the same four lines in an order
of its own, with 5 V where a USB plug has its ground:

| Contact of the USB-A socket | Air conditioner |
| --- | --- |
| GND | 5V |
| D+ | GND |
| D- | TX |
| VBUS | RX |

Plug no USB device into it, and find 5V and GND with a meter before you connect the panel: other makers wire theirs
otherwise.

## On the computer

`aircon.py` plays an air conditioner on a serial port of its own and prints that port's name; the panel in a window
speaks to it as to a real one. In one terminal:

```sh
python3 aircon.py
```

In another, with the name it printed:

```sh
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && DGX_UART1=/dev/pts/3 build/host_cyd_s028r/tcl_aircon.elf
```

A word typed at `aircon.py` is its remote control: `heat`, `28`, `off`. `DGX_UART1` may name a USB serial adapter as
well, `/dev/ttyUSB0`, with a real air conditioner at its other end.

## The program

- `main/app.tcl` is the whole of it: `command_packet` makes the command of 38 bytes, `ask_status` and `state_of` read
  the status, `talk` sends a command up to three times, until the status shows it; then the page and the loop. The class
  `uart` is of [DGX Tcl Extra](https://github.com/jef-sure/esp32-component-dgx-tcl-extra).
- `main/look.json` gives the colours and a look of the dial for each mode; `.dial configure -look dial_cool` changes it
  while the program runs.
- `main/CMakeLists.txt` sizes the fonts of the temperature and of the mode by the dial, whose diameter it reckons from
  the display of the board.
- It names the icons as well, of the Material Symbols dgx-ui brings; the script writes them by their codes,
  `\uf166` for `mode_cool`.
