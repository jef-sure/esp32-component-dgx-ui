#include "boards_dgx_ui.h"
#include "tiny.h"      /* made from tiny.json: tiny_add() */
#include "tiny_look.h" /* made from tiny_look.json: tiny_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &tiny_look_appearance, .page = tiny_add});
}
