#pragma once
/*
 * dgx_ui_bands.h
 *
 *  A tree drawn in memory and sent to the display by bands, dgx_bands.h of DGX: a pass that takes the place of
 *  dgx_ui_paint(), and the way of drawing by it for the loop of dgx_ui_run.h. For DGX with its virtual screens,
 *  CONFIG_DGX_ENABLE_VSCREEN. In a file of its own: a program that names none of it carries none.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <stdbool.h>
#include <stdint.h>

#include "dgx_ui_paint.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief dgx_ui_paint() by bands: what changed is marked, and the pieces of it DGX asks for are drawn and sent.
 *
 * After dgx_bands_start(paint->scr), once; without it nothing is drawn. The tree is led by this call or by
 * dgx_ui_paint(), not by both: a program that goes from one to the other marks the whole tree, dgx_ui_redraw() of its
 * root. A piece may be larger than what changed; what of it lies beside a root smaller than the screen is filled with
 * the paint's background. paint's cover is left empty: a piece under it would be sent with nothing drawn there.
 *
 * @return What dgx_ui_paint() would: a look asks for time; paint's wake_ms is filled the same.
 */
bool dgx_ui_paint_bands(dgx_ui_t *ui, dgx_ui_paint_t *paint, uint32_t now_ms);

/** @brief A way for the loop of dgx_ui_run() to draw its tree, its field drawing. */
typedef struct dgx_ui_drawing_t {
    esp_err_t (*start)(dgx_screen_t *scr);                                   ///< before the page is added; not ESP_OK: the loop does not run
    bool (*paint)(dgx_ui_t *ui, dgx_ui_paint_t *paint, uint32_t now_ms);     ///< a pass, in the place of dgx_ui_paint()
    void (*stop)(dgx_screen_t *scr);                                         ///< when the loop has ended
} dgx_ui_drawing_t;

/** @brief By bands: dgx_bands_start(), dgx_ui_paint_bands(), dgx_bands_stop(). */
extern const dgx_ui_drawing_t dgx_ui_drawing_bands;

#ifdef __cplusplus
}
#endif
