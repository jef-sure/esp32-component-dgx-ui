# dgx-ui: a light layer of widgets on DGX. The same sources on a chip and on the linux target of ESP-IDF, where the
# displays of DGX are windows on the computer. DGX-DI is not required: its adapter is a header a program with touch
# includes.
set(srcs "src/dgx_ui.c" "src/dgx_ui_text.c" "src/dgx_ui_rect.c" "src/dgx_ui_msg.c" "src/dgx_ui_post.c" "src/dgx_ui_command.c" "src/dgx_ui_ticker.c"
	"src/dgx_ui_paint.c" "src/dgx_ui_looks.c" "src/dgx_ui_text_look.c" "src/dgx_ui_lines_look.c"
	"src/dgx_ui_button_look.c" "src/dgx_ui_picture_button_look.c" "src/dgx_ui_input_look.c" "src/dgx_ui_control_looks.c" "src/dgx_ui_check_looks.c" "src/dgx_ui_level_look.c" "src/dgx_ui_ring_look.c" "src/dgx_ui_chart_look.c" "src/dgx_ui_list_look.c" "src/dgx_ui_dropdown_look.c" "src/dgx_ui_dropdown.c" "src/dgx_ui_picture_look.c" "src/dgx_ui_rgb565_look.c" "src/dgx_ui_indexed_look.c" "src/dgx_ui_soft_picture_look.c" "src/dgx_ui_nine_look.c" "src/dgx_ui_scroll.c" "src/dgx_ui_scroll_look.c"
	"src/dgx_ui_strips.c" "src/dgx_ui_deep.c" "src/dgx_ui_background.c" "src/dgx_ui_under.c" "src/dgx_ui_shape.c" "src/dgx_ui_canvas.c" "src/dgx_ui_half.c" "src/dgx_ui_dump.c" "src/dgx_ui_hand.c" "src/dgx_ui_hand_canvas.c" "src/dgx_ui_paint_changes.c" "src/dgx_ui_bands.c" "src/dgx_ui_page.c" "src/dgx_ui_transition.c" "src/dgx_ui_hand_lines.c"
	"src/dgx_ui_stats.c" "src/dgx_ui_idle.c" "src/dgx_ui_tick.c" "src/dgx_ui_load.c" "src/dgx_ui_load_actions.c" "src/dgx_ui_json.c" "src/dgx_ui_read.c" "src/dgx_ui_appearance.c" "src/dgx_ui_params.c" "src/dgx_ui_picture_file.c")
# the commands of a page written in Tcl (dgx_ui_tcl.h), only when the interpreter of DGX is on (DGX_ENABLE_TCL)
if(CONFIG_DGX_ENABLE_TCL)
	list(APPEND srcs "src/tcl/dgx_ui_tcl.c")
endif()

idf_component_register(
	SRCS ${srcs}
	INCLUDE_DIRS "include"
	REQUIRES jef-sure__dgx esp_timer  # esp_timer.h in dgx_ui_run.h, a public header; the ticker's timer on a chip
)

# the descriptions of those commands made C by DGX's compiler at build time; the firmware keeps only the commands its
# scripts call, and the program adds the set to its interpreter by dgx_ui_tcl_begin()
if(CONFIG_DGX_ENABLE_TCL)
	dgx_tcl_commands(src/tcl/dgx_ui_cmds.tcmd MANUAL)
endif()
