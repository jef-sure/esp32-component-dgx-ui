#include "boards_dgx_ui.h"
#include "second.h"      /* made from second.json: second_add() */
#include "second_look.h" /* made from second_look.json: second_look_appearance */

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &second_look_appearance, .page = second_add});
}
