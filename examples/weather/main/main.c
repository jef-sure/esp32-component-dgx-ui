#include "boards_dgx_ui.h"
#include "weather.h"      /* made from weather.json: weather_add() */
#include "weather_look.h" /* made from weather_look.json: weather_look_appearance */
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task. Its points grow with
       its fonts in pt, by the scale DGX made them at for the display */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &weather_look_appearance,
                                     .page       = weather_add,
                                     .unit16     = DGX_FONTS_SCALE16});
}
