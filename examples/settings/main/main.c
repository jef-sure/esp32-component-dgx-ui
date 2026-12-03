#include "boards_dgx_ui.h"
#include "settings.h"      /* made from settings.json: settings_add() */
#include "settings_look.h" /* made from settings_look.json: settings_look_appearance */

/* settings.c: the values read from flash, before the page is first drawn */
void settings_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx);

void app_main(void)
{
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &settings_look_appearance, .page = settings_add, .started = settings_started});
}
