#include "boards_dgx_ui.h"
#include "settings.h"      /* made from settings.json: settings_add() */
#include "settings_look.h" /* made from settings_look.json: settings_look_appearance */
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */

/* settings.c: the values read from flash, before the page is first drawn */
void settings_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx);

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task. Its points grow with
       its fonts in pt, by the scale DGX made them at for the display */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &settings_look_appearance,
                                     .page       = settings_add,
                                     .started    = settings_started,
                                     .unit16     = DGX_FONTS_SCALE16});
}
