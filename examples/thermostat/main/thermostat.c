#include <stdint.h>
#include <stdlib.h>

#include "dgx_ui_text.h"
#include "thermostat.h" /* made from thermostat.json: declares wanted_changed(), on_changed(), room_tick(), the values and the ids */
#include "thermostat_look.h" /* made from thermostat_look.json: its looks, thermostat_look_look[], and their places by name */

/* in tenths of a degree: the temperature wanted, which the dial shows and the finger and its - and + set, and the
   room's, which is yours to set, from a sensor or from the net; on is the switch On, 0 or 1 */
int32_t wanted = 220, room = 215, on = 1;

/* "21.5°" of tenths of a degree, a minus in front of one below zero */
static void degrees(dgx_ui_t *ui, int i, int32_t tenths)
{
    dgx_ui_text_printf(ui, i, "%s%d.%d°", tenths < 0 ? "-" : "", (int)(labs(tenths) / 10), (int)(labs(tenths) % 10));
}

/* what the thermostat does, under the dial and by the colour of the dial and of the temperature wanted: heats a room
   colder than wanted, cools a warmer one, and does nothing when it is as wanted or turned off */
static void show_state(dgx_ui_t *ui)
{
    enum { IDLE, HEATING, COOLING };
    static const uint8_t dials[] = {thermostat_look_look_dial_idle, thermostat_look_look_dial, thermostat_look_look_dial_cool};
    static const uint8_t texts[] = {thermostat_look_look_wanted_idle, thermostat_look_look_wanted, thermostat_look_look_wanted_cool};
    static dgx_ui_widget_t dial_copy, text_copy; /* a widget is a constant: the copies of the two whose looks change */

    const int does = !on || room == wanted ? IDLE : room < wanted ? HEATING : COOLING;
    dgx_ui_text_set(ui, thermostat_state, !on ? "Off" : does == HEATING ? "Heating" : does == COOLING ? "Cooling" : "Idle");
    dgx_ui_set_look(ui, thermostat_dial, &thermostat_look_look[dials[does]], &dial_copy);
    dgx_ui_set_look(ui, thermostat_wanted_text, &thermostat_look_look[texts[does]], &text_copy);
}

/* The dial, told DGX_UI_EVENT_CHANGED when the finger or its - and + set wanted, within 10 and 30 degrees in steps of
   half a degree ("min", "max", "step"): the temperature wanted written under the room's, and what the thermostat does. */
void wanted_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    degrees(ui, thermostat_wanted_text, wanted);
    show_state(ui);
}

/* The switch On turned. */
void on_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_CHANGED) show_state(ui);
}

/* The room's temperature, told every second by its "tick_ms", the first tick at the start: the number in the dial, the
   temperature wanted under it, so a first value of wanted other than the page's text shows at once, and what the
   thermostat does. Set room here from a sensor, or from a message of a task that reads one. */
void room_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    degrees(ui, i, room);
    degrees(ui, thermostat_wanted_text, wanted);
    show_state(ui);
}
