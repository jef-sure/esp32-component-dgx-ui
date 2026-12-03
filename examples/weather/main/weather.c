#include <stdbool.h>
#include <stdint.h>

#include "boards.h"
#include "dgx_ui_text.h"
#include "weather.h" /* made from weather.json: declares the three handlers, the levels and the ids */

/* the bars under the humidity and under the CO2, in percent */
int32_t humidity_level, co2_level;

/* The reading of a kind: true with *value when the board has one now, else the label says why not: the board measures
   no such thing, or no value has come yet. */
static bool reading(dgx_ui_t *ui, int i, const char *kind, float *value)
{
    const int sensor = board_sensor_find(kind);
    if (sensor < 0) dgx_ui_text_set(ui, i, "no sensor");
    else if (!board_sensor_read(sensor, value)) dgx_ui_text_set(ui, i, "--");
    else return true;
    return false;
}

static int32_t percent(float value, float least, float most)
{
    return value <= least ? 0 : value >= most ? 100 : (int32_t)((value - least) * 100 / (most - least));
}

/* Each label asks for its reading every 2 s: "tick_ms" of the label in weather.json. */
void temperature_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    float celsius;
    if (what == DGX_UI_EVENT_TICK && reading(ui, i, "temperature", &celsius)) dgx_ui_text_printf(ui, i, "%.1f", celsius);
}

void humidity_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    float relative;
    if (what != DGX_UI_EVENT_TICK) return;
    humidity_level = 0;
    if (!reading(ui, i, "humidity", &relative)) return;
    dgx_ui_text_printf(ui, i, "%.0f", relative);
    humidity_level = percent(relative, 0, 100);
}

/* The CO2, and under it what it means: good under 800 ppm, fair under 1200, and above that time to air the room. */
void co2_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    float ppm;
    if (what != DGX_UI_EVENT_TICK) return;
    co2_level = 0;
    if (!reading(ui, i, "air.co2", &ppm)) return dgx_ui_text_set(ui, weather_air, ""), (void)0;
    dgx_ui_text_printf(ui, i, "%.0f", ppm);
    dgx_ui_text_set(ui, weather_air, ppm < 800 ? "Good" : ppm < 1200 ? "Fair" : "Air the room");
    co2_level = percent(ppm, 400, 2000);
}
