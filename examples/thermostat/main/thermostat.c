#include <stdint.h>
#include <stdlib.h>

#include "dgx_ui_text.h"
#include "thermostat.h" /* made from thermostat.json: declares wanted_changed(), room_tick(), the values and the ids */

/* in tenths of a degree: the temperature wanted, which the dial shows and the finger and its - and + set, and the
   room's, which is yours to set, from a sensor or from the net; heat is the switch Heat, 0 or 1 */
int32_t wanted = 220, room = 215, heat = 1;

/* "21.5°" of tenths of a degree, a minus in front of one below zero */
static void degrees(dgx_ui_t *ui, int i, int32_t tenths)
{
    dgx_ui_text_printf(ui, i, "%s%d.%d°", tenths < 0 ? "-" : "", (int)(labs(tenths) / 10), (int)(labs(tenths) % 10));
}

/* what the heating does, under the dial */
static void heating(dgx_ui_t *ui)
{
    dgx_ui_text_set(ui, thermostat_state, !heat ? "Off" : room < wanted ? "Heating" : "Idle");
}

/* The dial, told DGX_UI_EVENT_CHANGED when the finger or its - and + set wanted, within 10 and 30 degrees in steps of
   half a degree ("min", "max", "step"): the temperature wanted written under the room's, and what the heating does. */
void wanted_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    degrees(ui, thermostat_wanted_text, wanted);
    heating(ui);
}

/* The room's temperature, told every second by its "tick_ms", the first tick at the start: the number in the dial, the
   temperature wanted under it, so a first value of wanted other than the page's text shows at once, and what the
   heating does. Set room here from a sensor, or from a message of a task that reads one. */
void room_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    degrees(ui, i, room);
    degrees(ui, thermostat_wanted_text, wanted);
    heating(ui);
}
