idf_component_register(SRCS "main.c")
dgx_ui_appearance(settings_look.json)
dgx_ui_tree(settings.json APPEARANCE settings_look.json)
dgx_ui_program(settings.c)
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_fonts_files()
