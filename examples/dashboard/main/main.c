#include "boards_dgx_ui.h"
#include "dashboard.h"      /* made from dashboard.json: dashboard_add() */
#include "dashboard_look.h" /* made from dashboard_look.json: dashboard_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &dashboard_look_appearance, .page = dashboard_add});
}
