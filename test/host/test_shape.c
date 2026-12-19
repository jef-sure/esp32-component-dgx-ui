/*
 * A column laid within the shape of its look (dgx_ui_shape_lay()), on a ring scale's: the room the ring answers, held
 * to the exact circle at every band and every span asked; the rows inside it, their pad kept, each as wide as the
 * room at its height; the block pushed up by a rest below it and down by a rest above it, a pixel further taking a row
 * out; a block that fits nowhere laid as a column; and the appearance's ring carrying the shape.
 */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "dgx_ui.h"
#include "dgx_ui_appearance.h"
#include "dgx_font.h"
#include "dgx_ui_paint.h"
#include "fonts/TerminusTTFMedium12.h"

enum { NODES = 16, SIDE = 120 };
static dgx_ui_node_t nodes[NODES];
static dgx_ui_t      ui;

static const dgx_ui_font_variant_t variant[1] = {{.font = &TerminusTTFMedium12}};
static const dgx_ui_text_style_t   style      = {.fonts = variant, .count = 1, .align = DGX_FONT_ALIGN_CENTER};
static dgx_ui_textbox_t            title_box, value_box;
static char                        title_text[] = "AIR QUALITY", value_text[] = "639 ppm";

static const dgx_ui_widget_t title_w = {.kind = DGX_UI_LABEL, .text = &title_box};
static const dgx_ui_widget_t value_w = {.kind = DGX_UI_LABEL, .text = &value_box};
static const dgx_ui_widget_t rest_w  = {.kind = DGX_UI_BOX, .flags = DGX_UI_REST};

/* the ring's room asked of its shape */
static bool room(int i, int *y0, int *y1, int *x0, int *x1)
{
    const dgx_ui_look_t *look = dgx_ui_node(&ui, i)->widget->look;
    return look->shape->box(look, &ui, i, y0, y1, x0, x1);
}

/* whether a rectangle, its pad around it, lies within the ring's room */
static bool within(int i, int pad, int x, int y, int w, int h)
{
    int y0 = y - pad, y1 = y + h + pad, x0 = x - pad, x1 = x + w + pad;
    return room(i, &y0, &y1, &x0, &x1);
}

/* a ring of the look given, the rows after it: a rest first when above, last when below */
static int lay_ring(const dgx_ui_widget_t *ring_w, bool rest_above, bool rest_below)
{
    dgx_ui_init(&ui, nodes, NODES, 1);
    dgx_ui_screen(&ui, SIDE, SIDE, 0);
    const int i = dgx_ui_add(&ui, -1, ring_w);
    if (rest_above) dgx_ui_add(&ui, i, &rest_w);
    dgx_ui_add(&ui, i, &title_w), dgx_ui_add(&ui, i, &value_w);
    if (rest_below) dgx_ui_add(&ui, i, &rest_w);
    dgx_ui_layout(&ui);
    return i;
}

/* the circle of the room in halves of a pixel: its middle and radius, as the ring lays it */
static void circle(int i, int width, int *cx2, int *cy2, int *radius)
{
    const dgx_ui_node_t *n = dgx_ui_node(&ui, i);
    const int            side = n->w < n->h ? n->w : n->h;
    *cx2 = 2 * n->x + n->w, *cy2 = 2 * n->y + n->h, *radius = side - 2 * width; /* a point a pixel */
}

/* every answer of the room against the circle itself: the span of a band lies within at both its edges, a pixel more
   on either side does not; the band of a span likewise */
static void exact_room(int i, int width)
{
    int cx2, cy2, radius;
    circle(i, width, &cx2, &cy2, &radius);
    for (int y = 0; y < SIDE; ++y)
        for (int h = 1; y + h <= SIDE; h += 7) {
            int y0 = y, y1 = y + h, x0 = DGX_UI_SHAPE_ASK, x1 = DGX_UI_SHAPE_ASK;
            if (!room(i, &y0, &y1, &x0, &x1)) continue;
            const int far = abs(2 * y - cy2) > abs(2 * (y + h) - cy2) ? abs(2 * y - cy2) : abs(2 * (y + h) - cy2);
            /* the room's edges within the circle on the far line, the next pixels out */
            CHECK((2 * x0 - cx2) * (2 * x0 - cx2) + far * far <= radius * radius);
            CHECK((2 * x1 - cx2) * (2 * x1 - cx2) + far * far <= radius * radius);
            CHECK((2 * (x0 - 1) - cx2) * (2 * (x0 - 1) - cx2) + far * far > radius * radius);
            CHECK((2 * (x1 + 1) - cx2) * (2 * (x1 + 1) - cx2) + far * far > radius * radius);
        }
    for (int x = 0; x < SIDE; x += 3)
        for (int w = 1; x + w <= SIDE; w += 11) {
            int x0 = x, x1 = x + w, y0 = DGX_UI_SHAPE_ASK, y1 = DGX_UI_SHAPE_ASK;
            if (!room(i, &y0, &y1, &x0, &x1)) continue;
            const int far = abs(2 * x - cx2) > abs(2 * (x + w) - cx2) ? abs(2 * x - cx2) : abs(2 * (x + w) - cx2);
            CHECK((2 * y0 - cy2) * (2 * y0 - cy2) + far * far <= radius * radius);
            CHECK((2 * (y0 - 1) - cy2) * (2 * (y0 - 1) - cy2) + far * far > radius * radius);
            CHECK((2 * (y1 + 1) - cy2) * (2 * (y1 + 1) - cy2) + far * far > radius * radius);
        }
}

int main(void)
{
    dgx_ui_textbox_init(&title_box, title_text, 0, 1, &style);
    dgx_ui_textbox_init(&value_box, value_text, 0, 1, &style);
    static const dgx_ui_ring_look_t ring_p    = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 6, .start = -135, .sweep = 270};
    static const dgx_ui_look_t      ring_look = {.draw = dgx_ui_draw_ring, .params = &ring_p, .fill = DGX_UI_PAPER, .shape = &dgx_ui_shape_ring};
    static const dgx_ui_widget_t    ring_w    = {.kind = DGX_UI_OWN, .flags = DGX_UI_COLUMN, .pad = 3, .gap = 2, .look = &ring_look};

    /* the room against the circle */
    exact_room(lay_ring(&ring_w, false, false), ring_p.width);

    /* a rest below: up as far as the rows fit, a pixel higher takes one out; each row inside, as wide as its room */
    for (int way = 0; way < 3; ++way) {
        const bool above = way == 1, below = way == 0;
        const int  i = lay_ring(&ring_w, above, below);
        bool       out_higher = false, out_lower = false;
        for (int c = dgx_ui_node(&ui, i)->child; c >= 0; c = dgx_ui_node(&ui, c)->next) {
            const dgx_ui_node_t *k = dgx_ui_node(&ui, c);
            if (k->widget->flags & DGX_UI_REST) continue;
            CHECK(k->w > 0 && within(i, 3, k->x, k->y, k->w, k->h));
            int y0 = k->y - 3, y1 = k->y + k->h + 3, x0 = DGX_UI_SHAPE_ASK, x1 = DGX_UI_SHAPE_ASK;
            CHECK(room(i, &y0, &y1, &x0, &x1) && k->x == x0 + 3 && k->w == x1 - x0 - 6); /* as wide as the room, the pad kept */
            const dgx_font_context_t font  = {.font = &TerminusTTFMedium12};
            const int                width = dgx_font_bounds(&font, k->widget->text->buf, NULL, NULL); /* its text's */
            out_higher |= !within(i, 3, k->x + (k->w - width) / 2, k->y - 1, width > k->w ? k->w : width, k->h);
            out_lower |= !within(i, 3, k->x + (k->w - width) / 2, k->y + 1, width > k->w ? k->w : width, k->h);
        }
        if (below) CHECK(out_higher);
        if (above) CHECK(out_lower);
    }

    /* a pad no row fits within: laid as a column, as the same look without a shape lays it */
    static const dgx_ui_look_t   plain_look = {.draw = dgx_ui_draw_ring, .params = &ring_p, .fill = DGX_UI_PAPER};
    static const dgx_ui_widget_t wide_w     = {.kind = DGX_UI_OWN, .flags = DGX_UI_COLUMN, .pad = 50, .look = &ring_look};
    static const dgx_ui_widget_t plain_w    = {.kind = DGX_UI_OWN, .flags = DGX_UI_COLUMN, .pad = 50, .look = &plain_look};
    int                          was[NODES][4];
    lay_ring(&plain_w, false, true);
    for (int k = 0; k < ui.count; ++k) was[k][0] = nodes[k].x, was[k][1] = nodes[k].y, was[k][2] = nodes[k].w, was[k][3] = nodes[k].h;
    lay_ring(&wide_w, false, true);
    for (int k = 0; k < ui.count; ++k) CHECK(was[k][0] == nodes[k].x && was[k][1] == nodes[k].y && was[k][2] == nodes[k].w && was[k][3] == nodes[k].h);

    /* the ring of an appearance carries the shape */
    CHECK(dgx_ui_params_ring.shape == &dgx_ui_shape_ring && dgx_ui_params_spinner.shape == &dgx_ui_shape_spinner);
    CHECK(dgx_ui_look_ring.shape == &dgx_ui_shape_ring && dgx_ui_look_spinner.shape == &dgx_ui_shape_spinner);
    CHECK_DONE();
}
