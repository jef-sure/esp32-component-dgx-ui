#include <stdint.h>

#include "controls_page.h" /* made from controls_page.json: declares the four functions, the values and the ids */
#include "dgx_ui_text.h"

/* the places of the switch, the slider and the three radios ("value" of controls_page.json): the finger writes them,
   the program reads them, and a value the program writes is drawn at the painter's next pass */
int32_t light = 1, brightness = 70, mode = 1;

/* the minutes of the timer, which the label between - and + shows */
static int timer_minutes = 15;

/* The switch Light, told DGX_UI_EVENT_CHANGED when the finger turned it: light is 0 or 1 already. */
void light_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    dgx_ui_text_printf(ui, controls_page_status, "the light is %s", light ? "on" : "off");
}

/* The slider, told DGX_UI_EVENT_CHANGED at every step the finger moves it: brightness holds the new value. */
void brightness_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    dgx_ui_text_printf(ui, controls_page_brightness_text, "%d %%", (int)brightness);
    dgx_ui_text_printf(ui, controls_page_status, "brightness %d %%", (int)brightness);
}

/* The buttons - and +, told DGX_UI_EVENT_ACTIVATED when the finger goes down and again while it holds them ("repeat");
   their "ctx" is the step, -1 or 1. The timer stays within 1 to 120 minutes. */
void timer_step(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_ACTIVATED) return;
    const int stepped = timer_minutes + (int)(intptr_t)ctx;
    timer_minutes     = stepped < 1 ? 1 : stepped > 120 ? 120 : stepped;
    dgx_ui_text_printf(ui, controls_page_timer_text, "%d min", timer_minutes);
    dgx_ui_text_printf(ui, controls_page_status, "the timer: %d min", timer_minutes);
}

/* The radios Off, Auto and On, one place: the one touched is told DGX_UI_EVENT_CHANGED, and mode holds its "step". */
void mode_chosen(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    static const char *const modes[] = {"Off", "Auto", "On"};
    if (what != DGX_UI_EVENT_CHANGED || mode < 0 || mode > 2) return;
    dgx_ui_text_printf(ui, controls_page_status, "the mode: %s", modes[mode]);
}
