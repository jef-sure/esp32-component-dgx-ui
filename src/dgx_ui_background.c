/*
 * dgx_ui_background.c
 *
 *  The program's drawn background: its picture laid under a clip of a rectangle, the letters of a field over it, and
 *  the picture changed in a rectangle composed there at once where it shows, the widgets on it drawn again over it.
 *  Named by dgx_ui_background_set(): a program with no drawn background does not carry it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include "dgx_draw.h"
#include "dgx_ui_paint_priv.h"

/* the program's picture on a rectangle of the tree's screen, under a clip of it within the painter's, the clip given
   back after */
static void lay(dgx_ui_paint_t *paint, int x, int y, int w, int h)
{
    dgx_screen_t *scr = paint->scr;
    int           c[4], was[4];
    if (!dgx_ui_clip_to(scr, x - paint->ox, y - paint->oy, w, h, c, was)) return;
    paint->background_draw(paint, c[0] + paint->ox, c[1] + paint->oy, c[2], c[3], paint->background_ctx);
    dgx_screen_clip(scr, was[0], was[1], was[2], was[3]);
}

const dgx_ui_drawn_background_t dgx_ui_drawn_background = {.lay = lay, .text = dgx_ui_drawn_text};

void dgx_ui_background_changed(dgx_ui_t *ui, dgx_ui_paint_t *paint, int x, int y, int w, int h)
{
    if (paint->drawn) dgx_ui_compose(ui, paint, dgx_ui_rect(x, y, w, h), true);
}
