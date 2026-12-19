/*
 * dgx_ui_shape.c
 *
 *  A column laid within the shape of its look (dgx_ui_shape_t): the rows moved together where each fits the room the
 *  shape has at its height, then each as wide as that room. Reached by the layout through the look's shape only: a
 *  program with no shape carries none of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#include <limits.h>
#include <stdatomic.h>

#include "dgx_ui_priv.h"
#include "dgx_ui_text_priv.h"
#include "esp_log.h"

static const char *TAG = "dgx_ui_shape";

/* the width a row asks of the room: its points; a label's text in the first variant of its style it can draw; 0 for
   one as wide as the room (a percent of it, a stretch, a box) */
static int asked_width(const dgx_ui_t *ui, const dgx_ui_widget_t *w)
{
    if (w->flags & (DGX_UI_STRETCH | DGX_UI_PERCENT_W)) return 0;
    if (w->want_w) return dgx_ui_points(ui, w->want_w);
    const dgx_ui_textbox_t *box = w->text;
    if (w->kind != DGX_UI_LABEL || !box || !box->style || !box->buf) return 0;
    const int unit16 = dgx_ui_unit16(ui);
    for (int v = 0; v < box->style->count; ++v) {
        const dgx_ui_font_variant_t *variant = &box->style->fonts[v];
        if (variant->hand || !dgx_ui_variant_usable(variant->font)) continue;
        return dgx_ui_width_of(variant->font, box->buf, (int)strlen(box->buf)) * dgx_ui_variant_scale(variant, unit16);
    }
    return 0;
}

/* the room of the shape across the rows y0..y1, less the pad at each end; false none */
static bool room_at(const dgx_ui_look_t *look, const dgx_ui_t *ui, int i, int pad, int y0, int y1, int *x0, int *x1)
{
    int top = y0 - pad, bottom = y1 + pad;
    *x0 = *x1 = DGX_UI_SHAPE_ASK;
    if (!look->shape->box(look, ui, i, &top, &bottom, x0, x1)) return false;
    *x0 += pad, *x1 -= pad;
    return *x1 > *x0;
}

void dgx_ui_shape_lay(dgx_ui_t *ui, int i)
{
    dgx_ui_lay_children(ui, i, 0); /* as a column: the heights of the rows */
    const dgx_ui_node_t *n    = dgx_ui_at(ui, i);
    const dgx_ui_look_t *look = n->widget->look;
    const int            pad = dgx_ui_pad(ui, n), gap = dgx_ui_column_gap(ui, n), middle = n->x + n->w / 2;
    /* the block: each row's place from its top, the rests' lying above it or below it */
    int  total = 0, rows = 0;
    bool rest_above = false, rest_below = false;
    for (int c = n->child; c >= 0; c = dgx_ui_at(ui, c)->next) {
        const dgx_ui_node_t *k = dgx_ui_at(ui, c);
        if (k->state.bits & DGX_UI_HIDDEN) continue;
        if (k->widget->flags & DGX_UI_REST) {
            if (rows) rest_below = true;
            else rest_above = true;
            continue;
        }
        rest_below = false; /* a rest between rows is neither */
        total += (rows++ ? gap : 0) + k->h;
    }
    /* where the block may lie: within the shape, and each row where its width fits */
    int top = DGX_UI_SHAPE_ASK, bottom = DGX_UI_SHAPE_ASK, left = DGX_UI_SHAPE_ASK, right = DGX_UI_SHAPE_ASK;
    bool fits = look->shape->box(look, ui, i, &top, &bottom, &left, &right);
    int  lo = top + pad, hi = bottom - pad - total;
    for (int c = n->child, at = 0; fits && c >= 0; c = dgx_ui_at(ui, c)->next) {
        const dgx_ui_node_t *k = dgx_ui_at(ui, c);
        if ((k->state.bits & DGX_UI_HIDDEN) || (k->widget->flags & DGX_UI_REST)) continue;
        const int width = asked_width(ui, k->widget);
        if (width > 0) {
            int y0 = DGX_UI_SHAPE_ASK, y1 = DGX_UI_SHAPE_ASK, x0 = middle - width / 2 - pad, x1 = x0 + width + 2 * pad;
            fits = look->shape->box(look, ui, i, &y0, &y1, &x0, &x1);
            if (y0 + pad - at > lo) lo = y0 + pad - at;
            if (y1 - pad - at - k->h < hi) hi = y1 - pad - at - k->h;
        }
        at += k->h + gap;
    }
    if (!fits || lo > hi) { /* laid as a column, as without a shape */
        static atomic_bool told; /* once for the program, every tree and task */
        if (DGX_UI_FIRST(told)) ESP_LOGW(TAG, "widget %d: its rows fit its shape at no height, its pad kept from the edge: laid as a column", i);
        return;
    }
    int y = rest_above && !rest_below ? hi : rest_below && !rest_above ? lo : lo + (hi - lo) / 2;
    /* each row at its place, as wide as the room there or as it asks; a rest empty where it lies */
    for (int c = n->child, first = 1; c >= 0; c = dgx_ui_at(ui, c)->next) {
        const dgx_ui_node_t   *k = dgx_ui_at(ui, c);
        const dgx_ui_widget_t *w = k->widget;
        if (k->state.bits & DGX_UI_HIDDEN) continue;
        if (w->flags & DGX_UI_REST) {
            dgx_ui_place(ui, c, middle, y, 0, 0);
            continue;
        }
        if (!first) y += gap;
        first = 0;
        int x0, x1, width = 0;
        if (room_at(look, ui, i, pad, y, y + k->h, &x0, &x1)) {
            const int room = x1 - x0;
            width          = w->flags & DGX_UI_STRETCH  ? room
                             : w->flags & DGX_UI_PERCENT_W ? dgx_ui_percent_of(room, w->want_w)
                             : w->want_w                 ? dgx_ui_points(ui, w->want_w)
                                                         : room;
            if (width > room) width = room;
        } else x0 = x1 = middle;
        dgx_ui_place(ui, c, x0 + (x1 - x0 - width) / 2, y, width, k->h);
        dgx_ui_lay_children(ui, c, -1);
        y += k->h;
    }
}
