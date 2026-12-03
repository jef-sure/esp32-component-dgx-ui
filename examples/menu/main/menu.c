#include <stdint.h>

#include "light.h" /* made from light.json: light_add() */
#include "menu_program.h"

/* the page Light: a tree of its own, which the tile Light opens by the action page and its button < closes by back */
dgx_ui_t             light;
static dgx_ui_node_t light_nodes[16];

/* the values of the page Light: its switch, its slider and its three radios; a program acts on them */
int32_t ceiling = 1, ceiling_level = 70, scene = 1;

/* Before the first page is first drawn (.started of main.c): the tree of the page Light built, so the tile can open it.
   The root of a page opened is told DGX_UI_EVENT_SHOWN; the first page at the start is not. */
void menu_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    dgx_ui_init(&light, light_nodes, sizeof light_nodes / sizeof *light_nodes, ui->unit);
    light_add(&light, -1);
}
