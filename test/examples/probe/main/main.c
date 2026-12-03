#include "boards_dgx_ui.h"
#include "probe.h"      /* made from probe.json: probe_add() */
#include "probe_look.h" /* made from probe_look.json: probe_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &probe_look_appearance, .page = probe_add});
}
