idf_component_register(SRCS "main.c")
dgx_ui_appearance(clock_net_look.json)
dgx_ui_tree(clock_net.json APPEARANCE clock_net_look.json)
dgx_ui_program(clock_net.c)
dgx_ui_texts(clock_net_big_texts clock_net_big)
dgx_font_need(clock_net_big SIZE 86px BITS 4 POSTSCRIPT DejaVuSans-Bold TEXTS ${clock_net_big_texts} LETTERS "0123456789:")  # size: 35.83% of the height
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_ui_texts(small_texts small)
dgx_font_need(small SIZE 13px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${small_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 5.42% of the height
dgx_fonts_files()
