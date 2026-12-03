#include "boards_dgx_ui.h"
#include "weather.h"      /* made from weather.json: weather_add() */
#include "weather_look.h" /* made from weather_look.json: weather_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &weather_look_appearance, .page = weather_add});
}
