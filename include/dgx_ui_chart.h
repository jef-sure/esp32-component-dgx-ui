#pragma once
/*
 * dgx_ui_chart.h
 *
 *  A chart with axes and a legend: series of the program's values drawn by DGX's charts (dgx_chart.h), lines, smooth
 *  curves or bars over a grid, with the axes' marks and the series' names, in a widget's box. What the series are is
 *  constant, a page's: their names, their kinds, their scale; the values are the program's, in its RAM; the colours,
 *  the font and what is shown are the look's, an appearance's.
 *
 *      static int32_t temperature[48], rain[48];                      // tenths of a degree, of a millimetre
 *      static dgx_ui_chart_data_t day = DGX_UI_CHART_DATA(48, temperature, rain);
 *      static const dgx_ui_chart_series_t day_series[] = {
 *          {.name = "Temperature", .kind = DGX_CHART_CURVE, .flags = DGX_CHART_AREA, .decimals = 1, .unit = "°"},
 *          {.name = "Rain", .kind = DGX_CHART_BARS, .flags = DGX_CHART_RIGHT, .decimals = 1, .unit = " mm"}};
 *      static const dgx_ui_chart_t day_chart = {.series = day_series, .series_count = 2, .data = &day};
 *      static const dgx_ui_widget_t chart_w = {.kind = DGX_UI_OWN, .look = &dgx_ui_look_chart, .step = 6,
 *                                              .value = &day.version, .own = (void *)&day_chart};
 *
 *      // in the task that owns the tree, a value of each series: the newest at the right, the oldest gone
 *      dgx_ui_chart_push(&day, (const int32_t[]){temperature_now, rain_now});
 *
 *  A page says the same: {"kind": "own", "look": "chart", "data": "day", "step": 6, "series": [{"name":
 *  "Temperature", "kind": "curve", "area": true, "decimals": 1, "unit": "°"}, ...]}, "day" a context of the names
 *  file, the program's dgx_ui_chart_data_t.
 *
 *  A program that names no chart carries none of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <stdbool.h>
#include <stdint.h>

#include "dgx_chart.h"
#include "dgx_ui.h"

#ifdef __cplusplus
// @formatter:off
extern "C" {
// @formatter:on
#endif

/** The most series a chart draws: each takes a colour of its look, color1 ... color4, in their order. */
#define DGX_UI_CHART_MOST 4

/**
 * @brief A series of a chart as the page says it: constant, may lie in flash.
 *
 * The labels of the left axis are written as the first series of the left scale says, those of the right axis as
 * the first of the right scale: `decimals` digits after the point, 254 with 1 is "25.4", then `unit`.
 */
typedef struct dgx_ui_chart_series_t {
    const char *name;     ///< in the legend; NULL: none there
    uint8_t     kind;     ///< DGX_CHART_LINE, DGX_CHART_CURVE or DGX_CHART_BARS
    uint8_t     flags;    ///< DGX_CHART_AREA, DGX_CHART_RIGHT, DGX_CHART_HIDDEN
    uint8_t     decimals; ///< of the labels of its scale, 0 to 9
    const char *unit;     ///< written after every label of its scale: "°", " %"; NULL none
} dgx_ui_chart_series_t;

/**
 * @brief The values of a chart: the program's RAM, changed in the task that owns the tree.
 *
 * values[k] is the array of series k, `count` values each, DGX_CHART_GAP where a value is not there. The members
 * after `mode` are the library's: what it keeps to draw only what changed. A widget shows it by its value, &version,
 * which every change moves on: a change is drawn at the next pass, as a value is.
 */
typedef struct dgx_ui_chart_data_t {
    int32_t *values[DGX_UI_CHART_MOST]; ///< the program's: an array of `count` values for each series
    uint16_t count;                     ///< the program's: the values of each series, the places across the chart
    uint8_t  mode;                      ///< the program's: how dgx_ui_chart_push() takes values, DGX_CHART_SHIFT or DGX_CHART_SWEEP
    /** The program's, may be NULL: the label of a place of the bottom axis, written into buf of size bytes; NULL,
        the number of the place counted with the values. */
    void (*label)(int place, uint32_t shifted, char *buf, int size, void *label_ctx);
    void *label_ctx; ///< the program's: given to label
    /* the library's, read-only */
    int32_t  version;         ///< moved on by every change: the widget's value
    uint16_t first;           ///< the index of the value drawn at the left
    uint16_t next;            ///< with DGX_CHART_SWEEP, the place the next values go to, left empty
    uint32_t shifted;         ///< how many places the values have moved to the left
    uint16_t changed_from;    ///< the places the last change took: the first
    uint16_t changed_count;   ///< and how many; `count`, all of them
    int32_t  drawn_min[2], drawn_max[2]; ///< private: the scales the chart was last drawn with
    const void *drawn_by;     ///< private: the tree whose widget drew it last, NULL none yet
    int16_t     drawn_at;     ///< private: and that widget
    uint32_t    drawn_shifted; ///< private: shifted, as it was then
} dgx_ui_chart_data_t;

/** The data of a chart of n places over the program's arrays, one for each series: DGX_UI_CHART_DATA(48, t, rain). */
#define DGX_UI_CHART_DATA(n, ...) {.values = {__VA_ARGS__}, .count = (n)}

/**
 * @brief A chart: its series and its values. Constant, may lie in flash; a widget's `own`, its `value` &data->version.
 *
 * The widget's `min` and `max`, when min < max, are the left scale, the bottom of the field and its top; otherwise the
 * scale is found from the values. Its `step` is a line of the grid down the field and a mark of the bottom axis at
 * every step-th value; 0 none.
 */
typedef struct dgx_ui_chart_t {
    const dgx_ui_chart_series_t *series;       ///< drawn in this order, each over the ones before
    uint8_t                      series_count; ///< 1 to DGX_UI_CHART_MOST
    dgx_ui_chart_data_t         *data;         ///< the values, the program's
} dgx_ui_chart_t;

/**
 * @brief A value for every series at once, in the task that owns the tree: with DGX_CHART_SHIFT the newest at the right
 * and the others moved left, the oldest gone; with DGX_CHART_SWEEP in the place of the oldest, from left to right and
 * round again, the place after it left empty. Drawn at the next pass.
 * @param values A value for each series of the data, in their order: DGX_CHART_GAP for none.
 */
void dgx_ui_chart_push(dgx_ui_chart_data_t *data, const int32_t *values);

/**
 * @brief Values the program wrote into the arrays itself, in the task that owns the tree: n places from `from`,
 * counted from 0 at the left; n of `count` or more, all of them. Drawn at the next pass.
 */
void dgx_ui_chart_changed(dgx_ui_chart_data_t *data, int from, int n);

/** Which axes a chart's look draws: dgx_ui_chart_look_t::axes. */
#define DGX_UI_CHART_AXIS_LEFT   0x1u
#define DGX_UI_CHART_AXIS_RIGHT  0x2u
#define DGX_UI_CHART_AXIS_BOTTOM 0x4u

/** Where a chart's look writes the legend: dgx_ui_chart_look_t::legend. */
enum { DGX_UI_CHART_LEGEND_NONE, DGX_UI_CHART_LEGEND_TOP, DGX_UI_CHART_LEGEND_BOTTOM };

/**
 * @brief The parameters of a chart's look, the draw `"chart"` of an appearance.
 *
 * The box of the widget holds, from the top: the legend at the top, the field with the axes beside it and below it,
 * the legend at the bottom. Around the field and the legend lies `paper`; the field is `field`, the grid `grid` over
 * it. The labels of the axes and the names of the legend are in `font`, of colour `ink`; a name follows a mark of its
 * series' colour.
 */
typedef struct dgx_ui_chart_look_t {
    uint8_t           paper;  ///< around the field; DGX_UI_PAPER: what lies under the widget
    uint8_t           field;  ///< the field under the series
    uint8_t           grid;   ///< the lines of the grid; DGX_UI_PAPER: none
    uint8_t           axis;   ///< the lines along the field and the ticks
    uint8_t           ink;    ///< the labels and the names of the legend
    uint8_t           color1, color2, color3, color4; ///< the series', in their order
    uint8_t           axes;   ///< DGX_UI_CHART_AXIS_LEFT, _RIGHT, _BOTTOM
    uint8_t           legend; ///< DGX_UI_CHART_LEGEND_NONE, _TOP or _BOTTOM
    uint8_t           width;  ///< of a line or a curve, in pixels; 0 for 1
    uint8_t           area;   ///< the opacity of an area under a line, 0..255; 0 for 64
    bool              soft;   ///< soft edges of the lines and the curves
    const dgx_font_t *font;   ///< of the labels and the legend; NULL: none written, no labels and no legend
} dgx_ui_chart_look_t;

/**
 * The look of a chart, `dgx_ui_look_chart`, on a widget of DGX_UI_OWN with no behaviour: of the colours 0 around the
 * field and the field, 3 the grid and the axes, 1 the labels, the series 1, 3, 2 and 1; the axes left and bottom, no
 * legend, no font: the program's own look names one. On a display behind a bus the chart is drawn in strips of rows
 * through the paint's buffer, each strip sent once, every pixel once; with no buffer, or no room in it for a row, through
 * a band of the heap of 4 KB at most, taken while it is drawn and given back; with no memory for that, straight, its
 * paper first. When only some values changed, only the columns they take are drawn; a change of a
 * scale draws the whole widget, its marks too.
 */
extern const dgx_ui_look_t dgx_ui_look_chart;

/** The draw of a chart's look, for a look of the program's own: {.draw = dgx_ui_draw_chart, .params = &its_look}. */
bool dgx_ui_draw_chart(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms);

#ifdef __cplusplus
// @formatter:off
}
// @formatter:on
#endif
