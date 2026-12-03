idf_component_register(SRCS "main.c")
# the probe of what the examples of the pool lean on: an appearance, a names file of its handlers and of the second page,
# the two pages made C, and the program's part
dgx_ui_appearance(probe_look.json)
dgx_ui_names(probe_names.txt APPEARANCE probe_look.json HEADERS probe_program.h)
dgx_ui_tree(probe.json NAMES probe_names.txt APPEARANCE probe_look.json HEADERS probe_program.h)
dgx_ui_tree(second.json NAMES probe_names.txt APPEARANCE probe_look.json HEADERS probe_program.h)
dgx_ui_program(probe.c)
# the font of the texts, made by DGX at build time of DejaVu Sans of the build machine
dgx_font_need(text SIZE 16px POSTSCRIPT DejaVuSans LETTERS "probeScndBakTil")
dgx_fonts_files()
