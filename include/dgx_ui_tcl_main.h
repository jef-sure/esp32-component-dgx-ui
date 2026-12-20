#pragma once
/*
 *  dgx_ui_tcl_main.h: app_main() of a program in Tcl made by dgx_ui_tcl_program() of CMake. Its main.c is this one line:
 *
 *      #include "dgx_ui_tcl_main.h"
 *
 *  The loop of dgx-ui runs the module of the program's scripts on the display, with the appearance and the scale of
 *  points the function names. With jef-sure/boards in the project, on the display and the touch of the board chosen,
 *  board_dgx_ui_run(); without it, on the screen display_init() gives, a function of the program's (the builder writes
 *  it into display.c). A program that does more in C before the loop, or has an interpreter of its own, writes its
 *  app_main() itself, as docs/en/tk.md says.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#if !defined(DGX_UI_TCL_LOOK) || !defined(DGX_UI_TCL_LOOK_HEADER) || !defined(DGX_UI_TCL_MODULE) || !defined(DGX_UI_TCL_MODULE_SIZE)
#error "dgx_ui_tcl_main.h: it is the main.c of a component whose CMakeLists calls dgx_ui_tcl_program(), which names the appearance and the module"
#endif

#include "dgx_assets.h" /* the module of the scripts, compiled when the program is built */
#include "dgx_fonts.h"  /* DGX_FONTS_SCALE16: the scale its fonts in points were made at on this display */
#include DGX_UI_TCL_LOOK_HEADER

#if __has_include("boards_dgx_ui.h")
#include "boards_dgx_ui.h"
#define DGX_UI_TCL_RUN(run) board_dgx_ui_run(run)
#else
#include "dgx_ui_run.h"
dgx_screen_t *display_init(void); /* the program's: its display, display.c of the builder */
static bool   dgx_ui_tcl_run_on_display(dgx_ui_run_t *run)
{
    run->scr = display_init();
    return run->scr && dgx_ui_run(run);
}
#define DGX_UI_TCL_RUN(run) dgx_ui_tcl_run_on_display(run)
#endif

void app_main(void)
{
    dgx_ui_run_t run = {.appearance  = &DGX_UI_TCL_LOOK,
                        .unit16      = DGX_FONTS_SCALE16,
                        .module      = DGX_UI_TCL_MODULE,
                        .module_size = DGX_UI_TCL_MODULE_SIZE};
    DGX_UI_TCL_RUN(&run);
}
