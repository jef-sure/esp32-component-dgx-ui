idf_component_register(SRCS "main.c")
# the program in Tcl, app.tcl, on its own appearance, look.json
dgx_ui_tcl_program(app.tcl LOOK look.json)
# the icons the script writes as \u...., by their names
dgx_ui_icons(icons power_settings_new autorenew mode_cool mode_heat water_drop mode_fan tune eco dark_mode spa
             airwave swap_vert swap_horiz open_with)
dgx_font_need(icons SOURCE ${DGX_UI_ICONS_FONT} SIZE 22pt BITS 4 TEXTS ${icons})
# the texts in the middle of the dial grow with it: its diameter, as app.tcl lays it on the display of the board, whose
# size BOARD_PIXELS of jef-sure/boards tells
set(width 320)
set(height 240)
if(BOARD_PIXELS)
    list(GET BOARD_PIXELS 0 width)
    list(GET BOARD_PIXELS 1 height)
endif()
# in points, whose size dgx_ui_tcl_program() chooses: as many pixels as 320x240 of them fit the display with, in sixteenths
math(EXPR unit "${width} / 20")
math(EXPR unit_down "${height} / 15")
if(unit_down LESS unit)
    set(unit ${unit_down})
endif()
if(unit LESS 16)
    set(unit 16)
endif()
math(EXPR width "${width} * 16 / ${unit}")
math(EXPR height "${height} * 16 / ${unit}")
if(width LESS height)
    math(EXPR across "${width} - 16")   # the tiles under it, two rows
    math(EXPR down "${height} - 168")
else()
    math(EXPR across "${width} - 142")  # the tiles at its right
    math(EXPR down "${height} - 52")
endif()
if(across LESS down)
    set(dial ${across})
else()
    set(dial ${down})
endif()
# the temperature wanted, three tenths of the dial, and over it the name of the mode
math(EXPR large "${dial} * 30 / 100")
math(EXPR state "${dial} * 9 / 100")
dgx_font_need(large SIZE ${large}pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "0123456789° ") # an en space, U+2002, last
dgx_font_need(state SIZE ${state}pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "OffAutoCoolHeatDryFan")
