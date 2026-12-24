idf_component_register(SRCS "main.c")
# the program in Tcl, app.tcl, on its own appearance, look.json
dgx_ui_tcl_program(app.tcl LOOK look.json)
# the icons the script writes as \u...., by their names
dgx_ui_icons(icons power_settings_new autorenew mode_cool mode_heat water_drop mode_fan tune eco dark_mode spa
             airwave swap_vert swap_horiz open_with)
dgx_font_need(icons SOURCE ${DGX_UI_ICONS_FONT} SIZE 22pt BITS 4 TEXTS ${icons})
# the temperature wanted, in the middle of the dial
dgx_font_need(large SIZE 44pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "0123456789°")
