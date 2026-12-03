# Weather

An example of the pool of dgx-ui's builder: the temperature, the humidity and the CO2 of a sensor on the board, each
read every 2 s. One page, `main/weather.json`, on its appearance `main/weather_look.json`; the program's part is
`main/weather.c`: three functions, `temperature_tick`, `humidity_tick` and `co2_tick`, which ask the board for a
reading and write it into their labels, and the two levels under the humidity and the CO2. The display, the touch and
the sensor are the board's, by jef-sure/boards: the program names no chip, no pin and no library.

```sh
compote project create-from-example -p my_weather jef-sure/dgx-ui:weather
cd my_weather
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/weather.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.

- A sensor comes with the board: on a CYD, a kit of the editor of boards, the CYD with an SCD40 module on CN1
  (3V3, GPIO27, GPIO22, GND). On a board with no sensor the page says "no sensor" and runs on.
- A label reads `--` while no value has come yet, and `no sensor` when the board measures no such thing.
- Under the CO2: Good under 800 ppm, Fair under 1200, and above that Air the room.
- It reads the sensors by `board_sensor_find()` and `board_sensor_read()` of boards; a version of boards that has them
  is needed.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits the page and its appearance: the page "pages" of the editor of boards.
