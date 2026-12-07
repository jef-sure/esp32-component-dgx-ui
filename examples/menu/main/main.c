#include "boards_dgx_ui.h"
#include "menu.h"      /* made from menu.json: menu_add() */
#include "menu_look.h" /* made from menu_look.json: menu_look_appearance */
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */

/* menu.c: the tree of the second page built, before the first page is first drawn */
void menu_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx);

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task. Its points grow with
       its fonts in pt, by the scale DGX made them at for the display */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &menu_look_appearance,
                                     .page       = menu_add,
                                     .started    = menu_started,
                                     .unit16     = DGX_FONTS_SCALE16});
}
