#include "boards_dgx_ui.h"
#include "controls_page.h"      /* made from controls_page.json: controls_page_add() */
#include "controls_page_look.h" /* made from controls_page_look.json: controls_page_look_appearance */
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task. Its points grow with
       its fonts in pt, by the scale DGX made them at for the display */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &controls_page_look_appearance,
                                     .page       = controls_page_add,
                                     .unit16     = DGX_FONTS_SCALE16});
}
