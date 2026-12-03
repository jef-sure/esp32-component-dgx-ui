idf_component_register(SRCS "main.c")
dgx_ui_appearance(clock_look.json)
dgx_ui_tree(clock.json APPEARANCE clock_look.json)
dgx_ui_program(clock.c)
dgx_ui_texts(clock_big_texts clock_big)
dgx_font_need(clock_big SIZE 86px BITS 4 POSTSCRIPT DejaVuSans-Bold TEXTS ${clock_big_texts} LETTERS "0123456789:")  # size: 35.83% of the height
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_fonts_files()
