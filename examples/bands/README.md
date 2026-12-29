# Bands

A page that moves all the time, drawn in memory and sent to the display by bands, DGX's `dgx_bands.h`: a ring that
goes there and back, two waves across the whole page, and the number of frames a second. The switch Bands turns to
drawing straight on the display, `dgx_ui_paint()`, and back, so the two can be compared on one board. One page,
`main/bands.json`, on its appearance `main/bands_look.json`; `main/bands.c` moves things and draws the waves, a look of
the program's own; `main/main.c` is the loop. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_bands jef-sure/dgx-ui:bands
cd my_bands
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/bands.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.

## A frame

1. `dgx_bands_shown_us()` tells when the frame will be seen, and `bands_move()` puts everything where it is then.
2. `dgx_ui_paint_changes()` tells what has changed and draws nothing; each place goes to `dgx_bands_mark()`.
3. `dgx_bands_begin()` and `dgx_bands_next()` hand out the marked places in pieces, each a small screen in internal
   memory. `dgx_ui_paint_area_to()` draws the page's part of it, and DGX sends it.

A piece goes out whole, so nothing flickers on a display behind a bus, as the CYD's is, and a look may draw over
itself: the waves lay their paper and then the columns. Straight on such a display the paper is seen for a moment. The
looks of dgx-ui write every pixel once and do not flicker either way. Where DGX knows the scan of
the display, the pieces go right behind it, and one frame buffer is enough for a picture that does not tear.

## Which displays gain

| The display | What the bands give |
| --- | --- |
| on SPI or QSPI | no flicker of a look that draws over itself; the pieces go out as they are ready, and a moving picture may tear |
| DSI or RGB with one frame buffer | no tearing while a frame is drawn and copied in less than two scans, and no memory for a second frame buffer |
| DSI or RGB with two frame buffers | no tearing, as without the bands; straight drawing gives more frames there |
| CO5300 or AXS15231B made with `no_copy` | no copy of the screen in memory |

jef-sure/boards makes DSI and RGB displays with two frame buffers. A program that wants one makes its display itself,
with `DgxDsiOneFrame` or `DgxRgbOneFrame`: see "A picture sent by bands" in the API of
[DGX](https://components.espressif.com/components/jef-sure/dgx). The rest of this example stays as it is.

Frames a second of this page, compiled with the settings of the example, ESP-IDF 5.5.4:

| The board | By bands | Straight |
| --- | --- | --- |
| CYD, ESP32, 320x240 on SPI at 40 MHz | 63 | 70, the waves flicker |
| Guition JC8012P4A1C, ESP32-P4, 800x1280 on DSI at 60 scans a second, one frame buffer | 60 | 190, the picture tears |
| the same, two frame buffers, as jef-sure/boards makes it | 29 | 59 |

- A piece has little time: for 60 frames a second on the P4 all the pieces of a frame are to be drawn between two
  scans, each copied while the next one is drawn. `CONFIG_COMPILER_OPTIMIZATION_PERF` is in `sdkconfig.defaults` for
  that: with it the pieces of this page take a quarter less time. The page writes the time of its slowest piece under
  the waves.
- A tree is led by `dgx_ui_paint()` or by `dgx_ui_paint_changes()`, not by both at once: when the switch turns, the whole
  page is drawn anew.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
