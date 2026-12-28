/*
 * dgx_ui_bands.c: a tree sent to the display by the bands of DGX.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#include "dgx_ui_bands.h"

#include "dgx_bands.h"
#include "dgx_draw.h"

static void mark(void *ctx, dgx_ui_rect_t rect)
{
    dgx_bands_mark((dgx_screen_t *)ctx, rect.x, rect.y, rect.w, rect.h);
}

bool dgx_ui_paint_bands(dgx_ui_t *ui, dgx_ui_paint_t *paint, uint32_t now_ms)
{
    dgx_screen_t *scr  = paint->scr;
    const bool    busy = dgx_ui_paint_changes(ui, paint, now_ms, mark, scr);
    if (dgx_bands_begin(scr)) {
        dgx_band_t band;
        while (dgx_bands_next(scr, &band)) dgx_ui_paint_area_to(ui, paint, band.scr, NULL, band.x, band.y, band.w, band.h);
    }
    return busy;
}

const dgx_ui_drawing_t dgx_ui_drawing_bands = {.start = dgx_bands_start, .paint = dgx_ui_paint_bands, .stop = dgx_bands_stop};
