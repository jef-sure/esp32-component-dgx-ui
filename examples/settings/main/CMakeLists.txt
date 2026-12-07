idf_component_register(SRCS "main.c")
dgx_fonts_scale(FIT 320 240 FRACTION)  # the page in points of a frame of 320 x 240, as large as the display lets it
dgx_ui_appearance(settings_look.json)
dgx_ui_tree(settings.json APPEARANCE settings_look.json)
dgx_ui_program(settings.c)
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16pt BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")
dgx_fonts_files()
