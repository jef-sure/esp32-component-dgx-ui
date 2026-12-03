#include <stdio.h>
#include <time.h>

#include "dgx_ui_text.h"
#include "tiny.h" /* made from tiny.json: declares tiny_tick() */

/* The label's tick, every second ("tick_ms" of tiny.json): the time since the start, minutes and seconds. */
void tiny_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    const long seconds = (long)(clock() / CLOCKS_PER_SEC);
    char       text[8];
    snprintf(text, sizeof text, "%02ld:%02ld", seconds / 60 % 100, seconds % 60);
    dgx_ui_text_set(ui, i, text);
}
