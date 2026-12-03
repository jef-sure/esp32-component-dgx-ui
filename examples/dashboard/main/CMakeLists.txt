idf_component_register(SRCS "main.c")
dgx_ui_appearance(dashboard_look.json)
dgx_ui_tree(dashboard.json APPEARANCE dashboard_look.json)
dgx_ui_program(dashboard.c)
dgx_ui_texts(dashboard_mid_texts dashboard_mid)
dgx_font_need(dashboard_mid SIZE 34px BITS 4 POSTSCRIPT DejaVuSans-Bold TEXTS ${dashboard_mid_texts} LETTERS "-0123456789.")  # size: 14.17% of the height
dgx_ui_texts(dashboard_large_texts dashboard_large)
dgx_font_need(dashboard_large SIZE 24px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${dashboard_large_texts} LETTERS "-0123456789.")  # size: 10% of the height
dgx_ui_texts(text_texts text)
dgx_font_need(text SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${text_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 6.67% of the height
dgx_ui_texts(small_texts small)
dgx_font_need(small SIZE 13px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${small_texts} LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")  # size: 5.42% of the height
dgx_fonts_files()
