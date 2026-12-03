#include "boards_dgx_ui.h"
#include "menu.h"      /* made from menu.json: menu_add() */
#include "menu_look.h" /* made from menu_look.json: menu_look_appearance */

/* menu.c: the tree of the second page built, before the first page is first drawn */
void menu_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx);

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &menu_look_appearance, .page = menu_add, .started = menu_started});
}
