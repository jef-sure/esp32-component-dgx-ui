# Menu with pages

An example of the pool of dgx-ui's builder: six large buttons of pictures, each with its name under it. The button
Light opens a second page, and its button < goes back. Two pages, `main/menu.json` and `main/light.json`, on one
appearance, `main/menu_look.json`. The pages open and close each other by the library's own actions, `page` and
`back`, with no function of the program's. The program's part is `main/menu.c`: the tree of the page Light and the
values of its controls. The display and the touch are the board's, by jef-sure/boards.

```sh
compote project create-from-example -p my_menu jef-sure/dgx-ui:menu
cd my_menu
idf.py reconfigure
python3 managed_components/jef-sure__boards/tools/board_select.py host --as cyd_s028r .
idf.py build && build/host_cyd_s028r/menu.elf
```

That runs it on the computer, in a window with the display of the CYD. `idf.py --preset cyd_s028r build flash monitor`
builds and flashes the board itself.
With `DGX_HOST_SCRIPT=script.txt` before it, the program on the computer is given the touches of `script.txt`, with
no one at it.

- The page Light is a tree of its own, `light` in `menu.c`, built by `menu_started` before the first page is drawn:
  the field `.started` of `main.c`. The button Light names it as its `"ctx"`, and its action `page` opens it.
- The pictures are PNG files of `main/art/`, 32 x 32 in one colour on a transparent ground. DGX makes them one bit when
  the program is built, by the lines of `main/images.txt`.
- A page with pictures of files names them in a names file, `main/menu_names.txt`, as `picture clock @clock`; with a
  names file every name of the page stands in it, and `main/menu_program.h` declares what it leads to.
- The three choices of the page Light are radio buttons of one place, `scene`, drawn by the look `choice`.
- The fonts are made by DGX at build time of DejaVu Sans of the build machine:
  `sudo apt install libfreetype-dev pkg-config fontconfig fonts-dejavu-core` on Debian and Ubuntu.
- The builder of pages edits both pages and their appearance: the page "pages" of the editor of boards.
