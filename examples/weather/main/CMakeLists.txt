idf_component_register(SRCS "main.c")
dgx_ui_appearance(weather_look.json)
dgx_ui_tree(weather.json APPEARANCE weather_look.json)
dgx_ui_program(weather.c)
dgx_ui_texts(weather_big_texts weather_big)
dgx_font_need(weather_big SIZE 64px BITS 4 POSTSCRIPT DejaVuSans-Bold TEXTS ${weather_big_texts} LETTERS "-0123456789. enors")  # size: 26.67% of the height
dgx_ui_texts(weather_mid_texts weather_mid)
dgx_font_need(weather_mid SIZE 28px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${weather_mid_texts} LETTERS "-0123456789. enors")  # size: 11.67% of the height
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_ui_texts(small_texts small)
dgx_font_need(small SIZE 13px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${small_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 5.42% of the height
dgx_fonts_files()
