/*
 * dgx_ui_chart_look.c
 *
 *  The look of a chart (dgx_ui_chart.h): the box laid out into the legend, the field and its axes; the field drawn by
 *  dgx_chart_draw() of DGX, the axes by dgx_chart_axis_draw(), the legend here. On a display behind a bus the part to
 *  draw goes through the paint's buffer in strips of rows, a virtual screen of the display's depth over it, each strip
 *  sent once: the paper, the grid and the series of a pixel are mixed there, and the pixel is written once. When the
 *  values changed by one change since the widget drew them, only the columns of the field they reach are drawn;
 *  otherwise, or when a scale changed with them, the whole box. A program that names no chart carries none of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dgx_draw.h"
#include "dgx_ui_chart.h"
#include "dgx_ui_paint_priv.h"
#include "dgx_vscreen.h"
#include "esp_log.h"
/* DGX built with no virtual screens on a chip: the chart is drawn straight. The host tests define it to stand for that */
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#if !CONFIG_DGX_ENABLE_VSCREEN && !defined DGX_UI_NO_VSCREEN
#define DGX_UI_NO_VSCREEN 1
#endif
#endif

static const char *TAG = "dgx_ui";

/* ---- the values ---- */

static void changed(dgx_ui_chart_data_t *data, int from, int n)
{
    if (from < 0) n += from, from = 0;
    if (n >= data->count || from + n > data->count) n = data->count - from;
    if (from == 0 && n >= data->count) data->changed_from = 0, data->changed_count = data->count;
    else data->changed_from = (uint16_t)from, data->changed_count = (uint16_t)(n > 0 ? n : 0);
    ++data->version;
}

void dgx_ui_chart_changed(dgx_ui_chart_data_t *data, int from, int n)
{
    if (data && data->count) changed(data, from, n);
}

void dgx_ui_chart_push(dgx_ui_chart_data_t *data, const int32_t *values)
{
    if (!data || !data->count || !values) return;
    const int count = data->count;
    if (data->mode == DGX_CHART_SWEEP) {
        const int place = data->next < count ? data->next : 0, after = place + 1 < count ? place + 1 : 0;
        for (int k = 0; k < DGX_UI_CHART_MOST; ++k)
            if (data->values[k]) data->values[k][place] = values[k], data->values[k][after] = DGX_CHART_GAP;
        data->first = 0, data->next = (uint16_t)after;
        changed(data, after ? place : 0, after ? 2 : count); /* round the end: the last place and the first */
        return;
    }
    for (int k = 0; k < DGX_UI_CHART_MOST; ++k)
        if (data->values[k]) data->values[k][data->first] = values[k];
    data->first = (uint16_t)(data->first + 1 < count ? data->first + 1 : 0);
    ++data->shifted;
    changed(data, 0, count);
}

/* ---- the layout ---- */

/* what one drawing of the widget works with: the chart of DGX over the field, its series, the axes, the legend */
typedef struct {
    const dgx_ui_chart_look_t *p;
    const dgx_ui_chart_t      *c;
    dgx_chart_t                chart;  /* its field in pixels of the tree's screen */
    dgx_chart_series_t         series[DGX_UI_CHART_MOST];
    dgx_chart_axis_t           axis[3]; /* left, right, bottom; side -1: not drawn */
    dgx_font_context_t         text;
    dgx_ui_rect_t              box, legend;
    int                        label_h; /* a line of the font: its letters from their top to their bottom */
    int                        label_top;
} chart_draw_t;

static const uint8_t *colour_of(const dgx_ui_chart_look_t *p, int k)
{
    const uint8_t *colours[DGX_UI_CHART_MOST] = {&p->color1, &p->color2, &p->color3, &p->color4};
    return colours[k];
}

static void bottom_label(const dgx_chart_t *chart, int place, char *buf, int size, void *user_data)
{
    const dgx_ui_chart_data_t *data = user_data;
    data->label(place, chart->shifted, buf, size, data->label_ctx);
}

/* the field and the axes within the box; false: no room for a field */
static bool lay_out(chart_draw_t *d, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i)
{
    const dgx_ui_node_t       *n    = dgx_ui_node(ui, i);
    const dgx_ui_chart_look_t *p    = d->p;
    const dgx_ui_chart_t      *c    = d->c;
    dgx_ui_chart_data_t       *data = c->data;
    d->box                          = (dgx_ui_rect_t){n->x, n->y, n->w, n->h};
    d->text                         = (dgx_font_context_t){.scr = paint->scr, .font = p->font, .color = dgx_ui_color(paint, p->ink)};
    d->label_h = d->label_top = 0;
    if (p->font) {
        int top, height;
        dgx_font_bounds(&d->text, "0123456789", &top, &height);
        d->label_h = height, d->label_top = top;
    }
    int top = n->y, bottom = n->y + n->h;
    d->legend = (dgx_ui_rect_t){n->x, n->y, 0, 0};
    if (p->font && p->legend != DGX_UI_CHART_LEGEND_NONE) {
        const int h = d->label_h + 4;
        d->legend   = (dgx_ui_rect_t){n->x, p->legend == DGX_UI_CHART_LEGEND_TOP ? top : bottom - h, n->w, h};
        if (p->legend == DGX_UI_CHART_LEGEND_TOP) top += h;
        else bottom -= h;
    }
    /* the series as DGX draws them */
    const int count = c->series_count < DGX_UI_CHART_MOST ? c->series_count : DGX_UI_CHART_MOST;
    for (int k = 0; k < count; ++k) {
        const dgx_ui_chart_series_t *s      = &c->series[k];
        const uint32_t               colour = dgx_ui_color(paint, *colour_of(p, k));
        d->series[k]                        = (dgx_chart_series_t){
                                   .values = data->values[k],
                                   .kind   = s->kind,
                                   .width  = s->kind == DGX_CHART_BARS ? 0 : (p->width > 1 ? p->width : 1) * DGX_SUBPIXEL,
                                   .flags  = s->flags,
                                   .paint  = {.color = colour, .flags = p->soft ? DGX_PAINT_SOFT : 0},
                                   .area   = {.color = colour, .opacity = p->area ? p->area : 64, .flags = DGX_PAINT_OPACITY},
                                   .name   = s->name};
    }
    const dgx_ui_widget_t *w = n->widget;
    d->chart = (dgx_chart_t){.series       = d->series,
                             .series_count = count,
                             .count        = data->count,
                             .first        = data->mode == DGX_CHART_SWEEP ? 0 : data->first,
                             .min          = {w->min < w->max ? w->min : 0, 0},
                             .max          = {w->min < w->max ? w->max : 0, 0},
                             .paper        = dgx_ui_color(paint, p->field),
                             .grid         = p->grid == DGX_UI_PAPER ? 0 : dgx_ui_color(paint, p->grid),
                             .grid_x       = w->step > 0 ? w->step : 0,
                             .flags        = p->grid == DGX_UI_PAPER ? 0 : DGX_CHART_GRID,
                             .mode         = data->mode,
                             .next         = data->next,
                             .shifted      = data->shifted};
    /* the axes, each written as the first series of its scale says */
    static const int sides[3] = {DGX_CHART_AXIS_LEFT, DGX_CHART_AXIS_RIGHT, DGX_CHART_AXIS_BOTTOM};
    for (int a = 0; a < 3; ++a) {
        d->axis[a].side = -1;
        if (!(p->axes & 1u << a)) continue;
        const dgx_ui_chart_series_t *first = NULL;
        for (int k = 0; k < count && !first && a < 2; ++k)
            if (!(c->series[k].flags & DGX_CHART_RIGHT) == (a == 0)) first = &c->series[k];
        if (a < 2 && !first) continue; /* no series of that scale: no axis */
        d->axis[a] = (dgx_chart_axis_t){.side      = sides[a],
                                        .flags     = DGX_CHART_AXIS_LINE,
                                        .color     = dgx_ui_color(paint, p->axis),
                                        .tick      = 3,
                                        .gap       = 2,
                                        .text      = p->font ? &d->text : NULL,
                                        .decimals  = first ? first->decimals : 0,
                                        .unit      = first ? first->unit : NULL,
                                        .label     = a == 2 && data->label ? bottom_label : NULL,
                                        .user_data = data};
    }
    /* the field: the box less the axes, and half a label above and below for the marks of the scales, and at the ends
       for those of the bottom axis */
    const int half  = d->label_h / 2;
    const int below = d->axis[2].side >= 0 ? dgx_chart_axis_size(&d->chart, &d->axis[2]) : 0;
    top += d->axis[0].side >= 0 || d->axis[1].side >= 0 ? half + 1 : 0;
    bottom -= below ? below : d->axis[0].side >= 0 || d->axis[1].side >= 0 ? half + 1 : 0;
    d->chart.y = top, d->chart.h = bottom - top;
    d->chart.x = n->x, d->chart.w = n->w;
    if (d->chart.h < 2) return false;
    const int left  = d->axis[0].side >= 0 ? dgx_chart_axis_size(&d->chart, &d->axis[0]) : 0;
    const int right = d->axis[1].side >= 0 ? dgx_chart_axis_size(&d->chart, &d->axis[1]) : 0;
    const int ends  = d->axis[2].side >= 0 && p->font ? d->label_h : 0; /* about half a label of the bottom axis */
    d->chart.x      = n->x + (left ? left : ends);
    d->chart.w      = n->x + n->w - (right ? right : ends) - d->chart.x;
    return d->chart.w >= 2 && d->chart.count <= 16 * d->chart.w;
}

/* ---- drawing ---- */

/* the legend: a mark of each series' colour and its name, from the left */
static void draw_legend(chart_draw_t *d, dgx_ui_paint_t *paint)
{
    dgx_font_context_t text = d->text;
    text.scr                = paint->scr;
    int       x             = d->legend.x + 2;
    const int base          = d->legend.y + 2 - d->label_top;
    for (int k = 0; k < d->chart.series_count; ++k) {
        const char *name = d->c->series[k].name;
        if (!name || (d->c->series[k].flags & DGX_CHART_HIDDEN)) continue;
        const int mark = d->label_h > 4 ? d->label_h - 2 : 3, width = dgx_font_bounds(&text, name, NULL, NULL);
        if (x + mark + 3 + width > d->legend.x + d->legend.w) break;
        dgx_fill_rectangle(paint->scr, x - paint->ox, d->legend.y + 2 + (d->label_h - mark) / 2 - paint->oy, mark, mark, d->series[k].paint.color);
        dgx_font_draw(&text, x + mark + 3 - paint->ox, base - paint->oy, name);
        x += mark + 3 + width + 8;
    }
}

/* what one drawing writes: all of the box, or only the field's columns x0..x1 */
typedef struct {
    chart_draw_t *d;
    bool          whole;
} what_t;

/* the drawing of what, on paint->scr less paint's ox and oy */
static void draw_what(const what_t *what, dgx_ui_paint_t *paint)
{
    chart_draw_t *d   = what->d;
    dgx_chart_t   chart = d->chart;
    chart.x -= paint->ox, chart.y -= paint->oy;
    const bool readable = paint->scr->screen_subtype != DgxPhysicalScreenWithBus;
    for (int k = 0; k < chart.series_count; ++k) { /* soft edges and areas mixed with the field where the screen cannot be read */
        if (d->series[k].paint.flags & DGX_PAINT_SOFT)
            d->series[k].paint.flags = readable ? DGX_PAINT_SOFT : DGX_PAINT_SOFT | DGX_PAINT_PAPER, d->series[k].paint.paper = chart.paper;
        d->series[k].area.flags = readable ? DGX_PAINT_OPACITY : DGX_PAINT_OPACITY | DGX_PAINT_PAPER, d->series[k].area.paper = chart.paper;
    }
    if (what->whole) {
        const dgx_ui_rect_t b = d->box;
        const uint8_t       paper = d->p->paper;
        /* the paper around the field, in four bands: above, below, left, right */
        dgx_ui_lay_paper(paint, paper, b.x, b.y, b.w, d->chart.y - b.y);
        dgx_ui_lay_paper(paint, paper, b.x, d->chart.y + d->chart.h, b.w, b.y + b.h - d->chart.y - d->chart.h);
        dgx_ui_lay_paper(paint, paper, b.x, d->chart.y, d->chart.x - b.x, d->chart.h);
        dgx_ui_lay_paper(paint, paper, d->chart.x + d->chart.w, d->chart.y, b.x + b.w - d->chart.x - d->chart.w, d->chart.h);
        if (d->legend.h) draw_legend(d, paint);
        for (int a = 0; a < 3; ++a) {
            if (d->axis[a].side < 0) continue;
            d->text.scr = paint->scr;
            dgx_chart_axis_draw(paint->scr, &chart, &d->axis[a]);
        }
    }
    dgx_chart_draw(paint->scr, &chart);
}

/* the most a chart takes of the heap for its strips while it is drawn, when the paint gives no buffer: a band of rows.
   Every strip draws all of the lines anew, so few high ones are drawn sooner: a field of 269 x 103 pixels with two lines
   on an ESP32 in 134 ms by bands of 4 KB, 57 ms of 16 KB. Halved while the heap has no such block */
enum { OWN_STRIP_BYTES = 16384 };

/* the part r of the box (pixels of the tree's screen) drawn through the paint's buffer in strips of rows, each a virtual
   screen of the display's depth over it, sent by one transfer; with no buffer, or no room in it for a row, through a
   band of the heap of its own, freed once drawn; false: not so, no memory or no virtual screens */
static bool in_strips(const what_t *what, dgx_ui_paint_t *paint, dgx_ui_rect_t r)
{
#if DGX_UI_NO_VSCREEN
    static atomic_bool told; /* once for the program, every tree and task */
    if (paint->scr->screen_subtype == DgxPhysicalScreenWithBus && DGX_UI_FIRST(told))
        ESP_LOGW(TAG, "a chart is drawn straight on the display and flickers: CONFIG_DGX_ENABLE_VSCREEN=y draws it in memory first");
    return false;
#else
    dgx_screen_t *scr  = paint->scr;
    const uint8_t bits = scr->color_bits;
    if (scr->screen_subtype != DgxPhysicalScreenWithBus || r.w <= 0 || r.h <= 0) return false;
    size_t       room;
    void        *buffer = dgx_ui_buffer_free(paint, &room), *own = NULL;
    const size_t row    = dgx_color_points_to_bytes(bits, (uint32_t)r.w);
    int          fit    = buffer && row ? (int)(room / row) : 0;
    if (fit < 1 && row) { /* a band of its own: as many rows as OWN_STRIP_BYTES hold, one at least */
        fit = row < OWN_STRIP_BYTES ? (int)(OWN_STRIP_BYTES / row) : 1;
        if (fit > r.h) fit = r.h;
        while (!(own = malloc((size_t)fit * row)) && fit > 1) fit /= 2;
        if (!own) return false;
        buffer = own;
    }
    const int rows = fit < r.h ? fit : r.h;
    if (rows < 1) return free(own), false;
    if (paint->strip && paint->strip->color_bits != bits) dgx_screen_destroy(&paint->strip);
    if (!paint->strip) paint->strip = dgx_vscreen_from_array(buffer, r.w, 1, bits, scr->rgb_order);
    if (!paint->strip) return free(own), false;
    const int16_t ox = paint->ox, oy = paint->oy;
    for (int y0 = r.y; y0 < r.y + r.h; y0 += rows) {
        const int h = r.y + r.h - y0 < rows ? r.y + r.h - y0 : rows;
        dgx_vscreen_array_set(paint->strip, buffer, r.w, h);
        paint->scr = paint->strip, paint->ox = (int16_t)r.x, paint->oy = (int16_t)y0;
        draw_what(what, paint);
        paint->scr = scr, paint->ox = ox, paint->oy = oy;
        dgx_vscreen_to_screen(scr, r.x - ox, y0 - oy, paint->strip, 0);
    }
    free(own); /* the strip's screen is pointed at the memory again before it is drawn on */
    return true;
#endif
}

/* the rectangle a and b both take; w or h 0: none */
static dgx_ui_rect_t meet(dgx_ui_rect_t a, dgx_ui_rect_t b)
{
    const int x0 = a.x > b.x ? a.x : b.x, y0 = a.y > b.y ? a.y : b.y;
    const int x1 = a.x + a.w < b.x + b.w ? a.x + a.w : b.x + b.w, y1 = a.y + a.h < b.y + b.h ? a.y + a.h : b.y + b.h;
    return x1 > x0 && y1 > y0 ? (dgx_ui_rect_t){x0, y0, x1 - x0, y1 - y0} : (dgx_ui_rect_t){x0, y0, 0, 0};
}

bool dgx_ui_draw_chart(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    const dgx_ui_node_t       *n = dgx_ui_node(ui, i);
    const dgx_ui_chart_look_t *p = look->params;
    const dgx_ui_chart_t      *c = n->widget->own;
    chart_draw_t               d = {.p = p, .c = c};
    if (!c || !c->data || !c->data->count || !c->series_count || !lay_out(&d, paint, ui, i)) {
        static atomic_bool told; /* once for the program, every tree and task */
        if (DGX_UI_FIRST(told)) ESP_LOGW(TAG, "widget %d: a chart of no values, no series or no room for its field: its box is paper", i);
        dgx_ui_lay_paper(paint, p->paper, n->x, n->y, n->w, n->h);
        return false;
    }
    dgx_ui_chart_data_t *data = c->data;
    /* the scales now: another than those drawn, the whole box, its marks too */
    bool scales_moved = false;
    for (int side = 0; side < 2; ++side) {
        dgx_chart_scale_t s;
        dgx_chart_scale(&d.chart, side, &s);
        scales_moved |= s.min != data->drawn_min[side] || s.max != data->drawn_max[side];
        d.chart.min[side] = s.min, d.chart.max[side] = s.max; /* the same scale in every strip and part */
    }
    /* one change of some places since this widget drew the values: its columns alone; other changes, the field; what the
       axes and the legend show another, or no change of the values at all, the whole box */
    const bool mine  = data->drawn_by == ui && data->drawn_at == i;
    const bool marks = d.axis[2].side >= 0 && p->font && (data->label || data->shifted != data->drawn_shifted); /* the bottom axis's */
    const bool whole = paint->whole || scales_moved || !mine || marks || dgx_ui_value_of(n) == n->state_drawn.value ||
                       dgx_ui_bits_shown(ui, n) != n->state_drawn.bits;
    const bool all   = dgx_ui_value_of(n) != n->state_drawn.value + 1 || data->changed_count >= data->count;
    what_t        what = {.d = &d, .whole = whole};
    dgx_ui_rect_t r    = d.box;
    if (!whole && all) r = (dgx_ui_rect_t){d.chart.x, d.chart.y, d.chart.w, d.chart.h};
    else if (!whole) { /* the columns of the places changed, and of two places either side: a line or a curve through them */
        const int from = data->changed_from - 2 > 0 ? data->changed_from - 2 : 0;
        const int to   = data->changed_from + data->changed_count + 1 < data->count ? data->changed_from + data->changed_count + 1 : data->count - 1;
        const int x0   = dgx_chart_x_of(&d.chart, from) / DGX_SUBPIXEL - 1, x1 = dgx_chart_x_of(&d.chart, to) / DGX_SUBPIXEL + 2;
        r              = meet((dgx_ui_rect_t){x0, d.chart.y, x1 - x0, d.chart.h}, (dgx_ui_rect_t){d.chart.x, d.chart.y, d.chart.w, d.chart.h});
    }
    int cx, cy, cw, ch; /* the painter's clip: the part of the box drawn now, in pixels of the tree's screen */
    dgx_screen_clip_get(paint->scr, &cx, &cy, &cw, &ch);
    r = meet(r, (dgx_ui_rect_t){cx + paint->ox, cy + paint->oy, cw, ch});
    if (r.w && r.h && !in_strips(&what, paint, r)) {
        dgx_screen_clip(paint->scr, r.x - paint->ox, r.y - paint->oy, r.w, r.h);
        draw_what(&what, paint);
        dgx_screen_clip(paint->scr, cx, cy, cw, ch);
    }
    /* remembered in the last part of the painter's own pass */
    if (paint->part == paint->parts - 1 && !paint->composing) {
        for (int side = 0; side < 2; ++side) data->drawn_min[side] = d.chart.min[side], data->drawn_max[side] = d.chart.max[side];
        data->drawn_by = ui, data->drawn_at = (int16_t)i, data->drawn_shifted = data->shifted;
    }
    return false;
}

static const dgx_ui_chart_look_t chart_look_default = {.paper  = 0,
                                                       .field  = 0,
                                                       .grid   = 3,
                                                       .axis   = 3,
                                                       .ink    = 1,
                                                       .color1 = 1,
                                                       .color2 = 3,
                                                       .color3 = 2,
                                                       .color4 = 1,
                                                       .axes   = DGX_UI_CHART_AXIS_LEFT | DGX_UI_CHART_AXIS_BOTTOM};
const dgx_ui_look_t dgx_ui_look_chart = {.draw = dgx_ui_draw_chart, .params = &chart_look_default, .fill = DGX_UI_PAPER};
