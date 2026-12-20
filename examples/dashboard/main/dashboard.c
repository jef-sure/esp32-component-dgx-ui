#include <stdint.h>

#include "dashboard.h" /* made from dashboard.json: declares dashboard_tick(), the values, the chart's values and the ids */
#include "dgx_ui_chart.h"
#include "dgx_ui_text.h"

/* the three levels under the numbers, in percent */
int32_t voltage_level, current_level, today_level;

/* the chart's values: the power of the last minute, a value a second in tenths of a kW, written from the left and round
   again, the place after the newest left empty */
enum { SECONDS = 60 };
static int32_t      power_tenths[SECONDS] = {[0 ... SECONDS - 1] = DGX_CHART_GAP}; /* empty till measured */
dgx_ui_chart_data_t power = {.values = {power_tenths}, .count = SECONDS, .mode = DGX_CHART_SWEEP};

static int32_t watts = 1800, rising = 1, volts_tenths = 2300, today_mwh;

static int32_t percent(int32_t value, int32_t least, int32_t most)
{
    return value <= least ? 0 : value >= most ? 100 : (value - least) * 100 / (most - least);
}

/* The page's root, told every second by its "tick_ms": the next numbers, written into the labels, the levels and the
   chart. */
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
    /* the power of this second on the chart, drawn at the next pass */
    dgx_ui_chart_push(&power, (const int32_t[]){watts / 100});
}
