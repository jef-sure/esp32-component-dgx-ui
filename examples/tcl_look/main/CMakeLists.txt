idf_component_register(SRCS "main.c")
# the program in Tcl, app.tcl, on its own appearance, look.json
dgx_ui_tcl_program(app.tcl LOOK look.json)
# the font big of the style mid, larger than the 16pt a font of no line here is made at
dgx_ui_texts(big_texts big)
dgx_font_need(big SIZE 34pt BITS 4 POSTSCRIPT DejaVuSans TEXTS ${big_texts} LETTERS "-0123456789.°")
