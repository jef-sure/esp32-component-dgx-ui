#include <stdint.h>

#include "dashboard.h"      /* made from dashboard.json: declares dashboard_tick(), the values and the ids */
#include "dashboard_look.h" /* made from dashboard_look.json: dashboard_look_color_accent */
#include "dgx_draw.h"       /* dgx_fill_rectangle() */
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"

/* the graph's value, how many columns it has; and the three levels under the numbers, in percent */
int32_t graph_columns, voltage_level, current_level, today_level;

/* the height of each column of the graph, in percent of its height: a page cannot give a widget data of its own, so
   the look reads them here. As many as the widest graph has columns. */
enum { GRAPH_MOST = 800 };
static uint8_t graph_level[GRAPH_MOST];

/* The look of the graph: drawn whole, every column and the paper after them; else only the columns that came since it
   was last drawn, one a second. */
static bool trace_draw(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    const dgx_ui_node_t *n     = dgx_ui_node(ui, i);
    const int            count = dgx_ui_value_of(n) < n->w ? dgx_ui_value_of(n) : n->w, was = n->state_drawn.value;
    const bool           all   = paint->whole || count < was; /* drawn whole, or begun again */
    for (int k = all ? 0 : was; k < count; ++k) {
        const int h = graph_level[k] * n->h / 100;
        dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x + k, n->y, 1, n->h - h);
        if (h) dgx_fill_rectangle(paint->scr, n->x + k - paint->ox, n->y + n->h - h - paint->oy, 1, h, dgx_ui_color(paint, dashboard_look_color_accent));
    }
    if (all) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x + count, n->y, n->w - count, n->h);
    return false;
}

/* the look the page's graph names, "look": "trace" */
const dgx_ui_look_t trace = {.draw = trace_draw, .fill = DGX_UI_PAPER};

static int32_t watts = 1800, rising = 1, volts_tenths = 2300, today_mwh;

static int32_t percent(int32_t value, int32_t least, int32_t most)
{
    return value <= least ? 0 : value >= most ? 100 : (value - least) * 100 / (most - least);
}

/* The page's root, told every second by its "tick_ms": the next numbers, written into the labels, the levels and a
   column of the graph. */
void dashboard_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    /* a slow wave made up here: a program puts its own numbers into these three lines, read from a meter */
    watts += rising * 170, rising = watts >= 4200 ? -1 : watts <= 600 ? 1 : rising;
    volts_tenths = 2300 + (watts % 70) - 35;
    today_mwh += watts * 1000 / 3600; /* a second of the power */
    const int32_t amps_tenths = watts * 100 / volts_tenths;
    dgx_ui_text_printf(ui, dashboard_power, "%d.%02d", (int)(watts / 1000), (int)(watts % 1000 / 10));
    dgx_ui_text_printf(ui, dashboard_voltage, "%d.%d", (int)(volts_tenths / 10), (int)(volts_tenths % 10));
    dgx_ui_text_printf(ui, dashboard_current, "%d.%d", (int)(amps_tenths / 10), (int)(amps_tenths % 10));
    dgx_ui_text_printf(ui, dashboard_today, "%d.%02d", (int)(today_mwh / 1000000), (int)(today_mwh % 1000000 / 10000));
    voltage_level = percent(volts_tenths, 2100, 2500), current_level = percent(amps_tenths, 0, 200), today_level = percent(today_mwh / 1000, 0, 10000);
    /* a column of the power in percent of 5 kW; the graph begins again when it is full */
    if (graph_columns >= dgx_ui_node(ui, dashboard_graph)->w || graph_columns >= GRAPH_MOST) graph_columns = 0;
    graph_level[graph_columns++] = (uint8_t)percent(watts, 0, 5000);
}
