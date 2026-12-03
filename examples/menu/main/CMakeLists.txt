idf_component_register(SRCS "main.c")
dgx_image_needs_file(images.txt)
dgx_ui_appearance(menu_look.json)
dgx_ui_tree(menu.json NAMES menu_names.txt APPEARANCE menu_look.json HEADERS menu_program.h)
dgx_ui_tree(light.json NAMES menu_names.txt APPEARANCE menu_look.json HEADERS menu_program.h)
dgx_ui_program(menu.c)
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_fonts_files()
