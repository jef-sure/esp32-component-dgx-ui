# The icons

`MaterialSymbolsRounded-Fill.ttf` is a font of icons: Material Symbols Rounded of Google, filled. Each icon is a
character of the font, and a text draws it as any character. DGX makes of it, at build time, a font of only the icons a
program shows, at the size it asks:

```cmake
dgx_ui_texts(icons_texts icons ICONS)
dgx_ui_icons(icons_more wifi wifi_off)
dgx_font_need(icons SOURCE ${DGX_UI_ICONS_FONT} SIZE 40px BITS 4 TEXTS ${icons_texts} ${icons_more})
```

`DGX_UI_ICONS_FONT` is the path of this file, set by the component's `project_include.cmake`. A label of a page whose
style has the font `icons` shows an icon; the program writes one by its name from `dgx_ui_icons.h`:
`dgx_ui_text_set(ui, i, DGX_UI_ICON_WIFI)`. The icons the program writes, and no page shows, are named by
`dgx_ui_icons()`. The names are those of `material_symbols.codepoints`, which the builder of pages searches.

## Where it comes from

The variable font `MaterialSymbolsRounded[FILL,GRAD,opsz,wght].ttf` and its `.codepoints`, of `variablefont/` of
[google/material-design-icons](https://github.com/google/material-design-icons), commit
`10ecc14790612ca8fd164e3f4ffe9c16fc50d5b7` (2026-10-23). Copyright Google LLC, licensed under the Apache License,
Version 2.0: `LICENSE` beside this file.

## What was changed

`make_icons.py` made the files here of the source, with fontTools:

- the instance of the axes FILL 1, wght 400, GRAD 0, opsz 48: a static font of the filled icons;
- the glyphs taken by their codepoints alone: the ligatures, by which a word becomes an icon, and the hinting left out;
- the names 10, 13 and 14 of its name table written: what was changed, and the license and its address, which the
  source font does not say;
- `material_symbols.codepoints`: the names of the source whose icons the font has; `include/dgx_ui_icons.h` of the
  component made of them.

To make them again of a newer source: `python3 make_icons.py <font.ttf> <font.codepoints>`, and the commit here.
