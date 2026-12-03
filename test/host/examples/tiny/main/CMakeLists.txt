idf_component_register(SRCS "main.c")
dgx_ui_appearance(tiny_look.json)
dgx_ui_tree(tiny.json APPEARANCE tiny_look.json)
dgx_ui_program(tiny.c)
dgx_ui_texts(tiny_big_texts tiny_big)
dgx_font_need(tiny_big SIZE 72px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${tiny_big_texts} LETTERS "0123456789:")  # size: 30% of the height
dgx_fonts_files()
