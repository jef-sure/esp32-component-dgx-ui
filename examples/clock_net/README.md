# Clock from the network

An example of the pool of dgx-ui's builder: the time and the date from the network, and under them the state of the
connection. A phone gives the board its network once, by board-setup; after that the board connects by itself and
sets its clock from a time server. One page, `main/clock_net.json`, on its appearance `main/clock_net_look.json`; the
program's part is `main/clock_net.c`, one function, `clock_net_tick`, which writes the time every second, and the value
`seconds`. `main/main.c` starts the display, its touch and Wi-Fi before the page. The display, the touch and the radio
are the board's, by jef-sure/boards and jef-sure/board-setup.

```sh
compote project create-from-example -p my_clock jef-sure/dgx-ui:clock_net
cd my_clock
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py cyd_s028r .
idf.py --preset cyd_s028r build flash monitor
```

The first time the display shows a QR code. Read it with the application ESP BLE Provisioning of Espressif, choose a
network and type its password: the board keeps the network, restarts and shows the clock, the right time in a few
seconds. The device is `CLOCK-XXYYZZ` by its MAC address, its proof of possession `morphing`.

- The time zone is set at the top of `app_main`: Berlin here, `TZ` of POSIX.
- `sdkconfig.defaults` holds what Wi-Fi and Bluetooth ask: a larger partition of the program, the smaller Bluetooth
  stack, 8 KB of stack for `app_main`, which starts Wi-Fi and runs the page; on an ESP32 the hot paths of Wi-Fi left
  in flash, as Wi-Fi, Bluetooth and the display together do not fit its IRAM; and DGX's screen in RAM, in which
  board-setup writes its lines by a soft pen.
- On the computer there is nothing to set up: it has its own network, and the clock is the system's.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
