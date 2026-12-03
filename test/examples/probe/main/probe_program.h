#pragma once
/* what the names file names of the program's: the handlers, and the tree of the second page the action page opens */
#include "dgx_ui.h"

extern dgx_ui_t second_tree;
void probe_root(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
void probe_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
void probe_tile(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
void second_root(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
