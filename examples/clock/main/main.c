#include "boards_dgx_ui.h"
#include "clock.h"      /* made from clock.json: clock_add() */
#include "clock_look.h" /* made from clock_look.json: clock_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &clock_look_appearance, .page = clock_add});
}
