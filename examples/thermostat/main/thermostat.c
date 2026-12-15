#include <stdint.h>
#include <stdlib.h>

#include "dgx_ui_text.h"
#include "thermostat.h" /* made from thermostat.json: declares wanted_step(), room_tick(), the values and the ids */

/* in tenths of a degree: the temperature wanted, which the ring shows ("value" of the dial) and + and - change, and the
   room's, which is yours to set, from a sensor or from the net; heat is the switch Heat, 0 or 1 */
int32_t wanted = 220, room = 215, heat = 1;

/* "21.5°" of tenths of a degree, a minus in front of one below zero */
static void degrees(dgx_ui_t *ui, int i, int32_t tenths)
{
    dgx_ui_text_printf(ui, i, "%s%d.%d°", tenths < 0 ? "-" : "", (int)(labs(tenths) / 10), (int)(labs(tenths) % 10));
}

/* The buttons + and -, told DGX_UI_EVENT_ACTIVATED when the finger goes down and again while it holds them ("repeat");
   their "ctx" is the step, 5 or -5 tenths. The temperature wanted stays within 10 and 30 degrees. */
void wanted_step(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_ACTIVATED) return;
    const int32_t stepped = wanted + (int32_t)(intptr_t)ctx;
    wanted                = stepped < 100 ? 100 : stepped > 300 ? 300 : stepped; /* the ring shows it at the next pass */
    degrees(ui, thermostat_wanted_text, wanted);
}

/* The room's temperature, told every second by its "tick_ms", the first tick at the start: the number in the ring, the
   temperature wanted under it, so a first value of wanted other than the page's text shows at once, and under them what
   the heating does. Set room here from a sensor, or from a message of a task that reads one. */
void room_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    degrees(ui, i, room);
    degrees(ui, thermostat_wanted_text, wanted);
    dgx_ui_text_set(ui, thermostat_state, !heat ? "Off" : room < wanted ? "Heating" : "Idle");
}
