/*
 * dgx_ui_under.c
 *
 *  What lies under the children of a widget whose look draws under them, a ring scale or a spinner: a box of no look
 *  among them shows that look, the paper it lays being that look drawn again under a clip of its rectangle, as on a
 *  drawn background it is the program's picture; any other child lays its own paper. Letters of a field over a drawn
 *  paper too. The painter reaches it through paint->under_kit, which the ring names when it draws.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#include "dgx_ui_paint_priv.h"

/* the look of the widget under the children drawn whole under a clip of a rectangle of the tree's screen, with what
   lay under that widget when it was drawn, all of its box there as a look draws it (every pixel once): the paint as it
   was given back after */
static void lay(dgx_ui_paint_t *paint, int x, int y, int w, int h)
{
    const dgx_ui_under_t *under = (const dgx_ui_under_t *)paint->under;
    int                   c[4], was[4];
    if (!dgx_ui_clip_to(paint->scr, x - paint->ox, y - paint->oy, w, h, c, was)) return;
    const dgx_ui_drawn_background_t *drawn = paint->drawn;
    const uint8_t                    paper = paint->paper, part = paint->part, parts = paint->parts;
    const bool on_background = paint->on_background, whole = paint->whole, named = paint->wake_named, all = paint->under_all;
    const uint32_t                   wake = paint->wake_ms;
    paint->under = under->around, paint->drawn = under->drawn;
    paint->paper = under->paper, paint->on_background = under->on_background, paint->whole = true;
    paint->part = 0, paint->parts = 1, paint->under_all = true;
    under->look->draw(under->look, paint, under->ui, under->i, paint->now_ms);
    paint->under = under, paint->drawn = drawn;
    paint->paper = paper, paint->on_background = on_background, paint->whole = whole;
    paint->part = part, paint->parts = parts, paint->wake_named = named, paint->wake_ms = wake, paint->under_all = all;
    dgx_screen_clip(paint->scr, was[0], was[1], was[2], was[3]);
}

void dgx_ui_drawn_text(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int y, const char *s, uint8_t paper)
{
    const dgx_font_t *f     = ctx->font;
    const int         scale = ctx->scale > 1 ? ctx->scale : 1; /* a variant of points */
    const int         top = y + f->y_offset_lowest * scale, h = (f->y_bottom_max - f->y_offset_lowest) * scale;
    paint->drawn->lay(paint, x + paint->ox, top + paint->oy, ctx->field, h);
    dgx_font_context_t c = *ctx;
    c.field = 0, c.flags &= ~(uint32_t)(DGX_FONT_FILL | DGX_FONT_BG);
    /* soft edges mixed with what lies under them; on a display that cannot be read, with the paper's colour */
    if (!dgx_screen_is_readable(paint->scr)) c.flags |= DGX_FONT_BG;
    const int room  = ctx->field - dgx_font_bounds(&c, s, NULL, NULL);
    const int start = ctx->align == DGX_FONT_ALIGN_RIGHT ? room : ctx->align == DGX_FONT_ALIGN_CENTER ? room / 2 : 0;
    int       in[4], was[4];
    if (!dgx_ui_clip_to(paint->scr, x, top, ctx->field, h, in, was)) return;
    dgx_font_draw(&c, x + start, y, s);
    dgx_screen_clip(paint->scr, was[0], was[1], was[2], was[3]);
}

static const dgx_ui_drawn_background_t drawn_under = {.lay = lay, .text = dgx_ui_drawn_text};

/* a box of no look: on a look that draws under its children it shows that look, as it draws nothing of its own */
static bool plain_box(const dgx_ui_t *ui, int i)
{
    const dgx_ui_widget_t *w = dgx_ui_at(ui, i)->widget;
    return w->kind == DGX_UI_BOX && !w->look;
}

static const dgx_ui_under_t *begin(dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, const dgx_ui_look_t *look, uint8_t paper, bool on_bg,
                                   bool drew_whole, dgx_ui_under_t *under)
{
    const dgx_ui_node_t *n = dgx_ui_at(ui, i);
    under->around = paint->under, under->drawn = paint->drawn; /* kept for end() */
    /* the looks that draw under their children and leave only those that draw themselves: a ring scale, a spinner */
    if (look && n->child >= 0 && (look->draw == dgx_ui_draw_ring || look->draw == dgx_ui_draw_ring_dial || look->draw == dgx_ui_draw_spinner)) {
        *under       = (dgx_ui_under_t){.around = paint->under, .ui = ui, .i = i, .look = look, .drawn = paint->drawn, .paper = paper,
                                        .on_background = on_bg, .drew_whole = drew_whole};
        paint->under = under, paint->drawn = &drawn_under;
        return under;
    }
    return plain_box(ui, i) && paint->drawn == &drawn_under ? (const dgx_ui_under_t *)paint->under : NULL;
}

static bool child(dgx_ui_paint_t *paint, const dgx_ui_t *ui, int c, const dgx_ui_under_t *on, bool on_bg)
{
    if (plain_box(ui, c)) return paint->under = on, paint->drawn = &drawn_under, true;
    paint->under = on->around, paint->drawn = on->drawn;
    return on->on_background;
}

static bool through(const dgx_ui_paint_t *paint, const dgx_ui_t *ui, int i)
{
    return paint->drawn == &drawn_under && ((const dgx_ui_under_t *)paint->under)->drew_whole && plain_box(ui, i);
}

static void end(dgx_ui_paint_t *paint, const dgx_ui_under_t *under)
{
    paint->under = under->around, paint->drawn = under->drawn;
}

const dgx_ui_under_kit_t dgx_ui_under_kit = {.begin = begin, .child = child, .through = through, .end = end};
