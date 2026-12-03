/*
 * The probe's part: it prints what it was told, a line a question, as the test of the probe reads them. The only program
 * of the pool that prints.
 */
#include <stdbool.h>
#include <stdio.h>

#include "probe_program.h"
#include "second.h" /* made from second.json: second_add() */

dgx_ui_t             second_tree;
static dgx_ui_node_t second_nodes[8];
static bool          shown, asked;

/* shown: the root told DGX_UI_EVENT_SHOWN before the first tick of its label */
void probe_root(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_SHOWN) shown = true;
}

void probe_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK || asked) return;
    asked = true;
    printf("shown: %s\n", shown ? "yes" : "no");
    /* the second page's tree, which the action page opens: made here, at the first tick, as no example has a .started */
    dgx_ui_init(&second_tree, second_nodes, 8, ui->unit);
    second_add(&second_tree, -1);
    fflush(stdout);
}

/* page: the root of the second page told it is shown */
void second_root(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_SHOWN) printf("page: yes\n"), fflush(stdout);
}

/* tile: an own widget told it is activated by a touch on the label inside it */
void probe_tile(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_ACTIVATED) printf("tile: yes\n"), fflush(stdout);
}
