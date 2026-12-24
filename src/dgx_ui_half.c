/*
 * dgx_ui_half.c
 *
 *  Pictures and bitmap fonts of points at a point of a pixel and a half (dgx_ui_pixels_half()). Each is drawn a pixel a
 *  pixel into an 8-bit virtual screen, in chunks of even rows, and sent by DGX_VSCREEN_SCALE(1.5), two pixels by two as
 *  three by three. The pairs are counted from the picture's own corner and from the line's, wherever the clip cuts
 *  them: a part drawn alone is the same as in the whole. A text on a colour goes as amounts of its ink through a table
 *  from the paper to the ink, every pixel of its field once; over a drawn background as a mask where the screen is
 *  read, and where it is not without its empty pixels. A program that does not call dgx_ui_pixels_half() carries none
 *  of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <stdlib.h>
#include <string.h>

#include "dgx_draw.h"
#include "dgx_image.h"
#include "dgx_lut.h"
#include "dgx_ui_paint_priv.h"
#include "dgx_ui_text_priv.h"
#include "dgx_vscreen.h"
#include "esp_log.h"
/* DGX built with no virtual screens on a chip: none of their functions to call. The host tests define it to stand for that */
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#if !CONFIG_DGX_ENABLE_VSCREEN && !defined DGX_UI_NO_VSCREEN
#define DGX_UI_NO_VSCREEN 1
#endif
#endif

static const char *TAG = "dgx_ui";

#ifndef DGX_UI_NO_VSCREEN

enum { HALF = 24 }; /* the sixteenths of a pixel and a half */

/* the source of a transfer: paint->indexed over an even number of rows of it, in the free part of the paint's buffer or,
   when that takes no two rows, in memory of its own, `own` */
typedef struct {
    uint8_t *pixels, *own;
    int      width, rows;
} chunk_t;

/* room for the chunks of a source `width` wide and `rows` high at most, and for the table; false: none */
static bool chunk_begin(dgx_ui_paint_t *paint, chunk_t *chunk, int width, int rows)
{
    size_t room;
    *chunk        = (chunk_t){.pixels = dgx_ui_buffer_free(paint, &room), .width = width, .rows = (rows + 1) & ~1};
    if (!paint->lut) paint->lut = malloc(256 * sizeof *paint->lut);
    if (!paint->lut) return false;
    if (!chunk->pixels || room / (size_t)width < 2) {
        while (chunk->rows >= 2 && !(chunk->own = malloc((size_t)width * (size_t)chunk->rows))) chunk->rows = chunk->rows / 2 & ~1;
        chunk->pixels = chunk->own;
        if (!chunk->own) return false;
    } else if (room / (size_t)width < (size_t)chunk->rows) {
        chunk->rows = (int)(room / (size_t)width) & ~1;
    }
    if (!paint->indexed) paint->indexed = dgx_vscreen_from_array(chunk->pixels, width, 1, 8, DgxScreenRGB);
    if (paint->indexed) return true;
    free(chunk->own);
    return false;
}

/* the table from the paper at 0 to the ink at 255, a channel of the screen's 16 bits by itself */
static void amounts(uint16_t *lut, uint32_t paper, uint32_t ink)
{
    dgx_lut_gradient(lut, 0, 256, dgx_ui_rgb888(paper), dgx_ui_rgb888(ink));
}

/* how amounts of an ink go over a paper that lies there already */
static uint32_t over(const dgx_ui_paint_t *paint)
{
    return dgx_screen_is_readable(paint->scr) ? DGX_VSCREEN_MASK : DGX_VSCREEN_TRANSPARENT;
}

/* a rectangle of the paint's screen filled, in pixels of it */
static void fill(dgx_ui_paint_t *paint, int x, int y, int w, int h, uint32_t color)
{
    if (w > 0 && h > 0) dgx_fill_rectangle(paint->scr, x, y, w, h, color);
}

/* the text a pixel a pixel in the middle rows of its cell, h pixels high from top: no screen of 16 bits, or no memory */
static void text_small(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int top, int h, const char *text, bool drawn)
{
    const int rows = ctx->font->y_bottom_max - ctx->font->y_offset_lowest, above = (h - rows) / 2, at = top + above;
    if (drawn) {
        paint->drawn->lay(paint, x + paint->ox, top + paint->oy, ctx->field, above);
        paint->drawn->lay(paint, x + paint->ox, at + rows + paint->oy, ctx->field, h - rows - above);
        paint->drawn->text(paint, ctx, x, at - ctx->font->y_offset_lowest, text, DGX_UI_PAPER);
    } else {
        fill(paint, x, top, ctx->field, above, ctx->bg);
        fill(paint, x, at + rows, ctx->field, h - rows - above, ctx->bg);
        dgx_font_draw(ctx, x, at - ctx->font->y_offset_lowest, text);
    }
}

/* the letters of a field within its part `in` of the screen, the clip set to it; false: no memory */
static bool text_large(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int top, const int in[4], const char *text, bool drawn)
{
    const int          rows = ctx->font->y_bottom_max - ctx->font->y_offset_lowest, beyond = (rows + 1) & ~1;
    dgx_font_context_t c    = *ctx;
    c.field = 0, c.flags &= ~(uint32_t)(DGX_FONT_FILL | DGX_FONT_BG), c.color = 255, c.bg = 0;
    const int width = dgx_font_bounds(&c, text, NULL, NULL), room = ctx->field - dgx_ui_grown(width, HALF);
    const int start = x + (ctx->align == DGX_FONT_ALIGN_RIGHT ? room : ctx->align == DGX_FONT_ALIGN_CENTER ? room / 2 : 0);
    /* the columns of the text in the part, those a letter may hang over its ends by counted: from an even number of them
       before its start, so that the pairs are the text's own */
    const int left = start - beyond / 2 * 3, right = DGX_MIN(start + dgx_ui_grown((width + 1) & ~1, HALF) + beyond / 2 * 3, in[0] + in[2]);
    const int from_x = DGX_MAX(left, in[0]);
    int       x0 = 0, x1 = 0, y0, y1;
    if (right > from_x) dgx_ui_half_pairs(from_x - left, right - left, ((width + 1) & ~1) + 2 * beyond, &x0, &x1);
    dgx_ui_half_pairs(in[1] - top, in[1] + in[3] - top, rows, &y0, &y1);
    chunk_t chunk;
    if (x1 > x0) {
        if (!chunk_begin(paint, &chunk, x1 - x0, y1 - y0)) return false;
        amounts(paint->lut, ctx->bg, ctx->color);
        const uint32_t flags = DGX_VSCREEN_EXACT | DGX_VSCREEN_SCALE(1.5) | (drawn ? over(paint) : 0u);
        esp_err_t      err   = ESP_OK;
        for (int y = y0; y < y1 && err == ESP_OK; y += chunk.rows) {
            const int h = DGX_MIN(chunk.rows, y1 - y);
            memset(chunk.pixels, 0, (size_t)chunk.width * (size_t)h);
            dgx_vscreen_array_set(paint->indexed, chunk.pixels, chunk.width, h);
            c.scr = paint->indexed;
            dgx_font_draw(&c, beyond - x0, -ctx->font->y_offset_lowest - y, text);
            err = dgx_vscreen8_to_screen16(paint->scr, left + x0 / 2 * 3, top + y / 2 * 3, paint->indexed, paint->lut, flags);
        }
        free(chunk.own);
        if (err != ESP_OK) return false;
    }
    if (drawn) return true;
    /* the field beside the text */
    if (x1 <= x0) {
        fill(paint, in[0], in[1], in[2], in[3], ctx->bg);
    } else {
        const int put = left + x0 / 2 * 3, end = left + x1 / 2 * 3; /* both even */
        fill(paint, in[0], in[1], put - in[0], in[3], ctx->bg);
        fill(paint, end, in[1], in[0] + in[2] - end, in[3], ctx->bg);
    }
    return true;
}

static void half_text(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int y, const char *text, bool drawn)
{
    const int top = y + dgx_ui_grown(ctx->font->y_offset_lowest, HALF);
    const int h   = dgx_ui_grown(ctx->font->y_bottom_max - ctx->font->y_offset_lowest, HALF);
    int       in[4], was[4];
    if (ctx->field <= 0 || !dgx_ui_clip_to(paint->scr, x, top, ctx->field, h, in, was)) return;
    bool put = false;
    if (paint->scr->color_bits == 16) {
        if (drawn) paint->drawn->lay(paint, x + paint->ox, top + paint->oy, ctx->field, h);
        put = text_large(paint, ctx, x, top, in, text, drawn);
    }
    dgx_screen_clip(paint->scr, was[0], was[1], was[2], was[3]);
    if (!put) text_small(paint, ctx, x, top, h, text, drawn);
}

static bool half_picture(dgx_ui_paint_t *paint, const dgx_ui_picture_t *picture, uint32_t ink, uint32_t paper, bool drawn, int x, int y)
{
    const dgx_image_t *im  = picture->image;
    const bool         bit = im->format == DGX_IMAGE_1BPP;
    int                in[4], was[4];
    if (paint->scr->color_bits != 16) return false;
    x -= paint->ox, y -= paint->oy;
    if (!dgx_ui_clip_to(paint->scr, x, y, dgx_ui_grown(im->width, HALF), dgx_ui_grown(im->height, HALF), in, was)) return true; /* none of it to be seen */
    int x0, x1, y0, y1;
    dgx_ui_half_pairs(in[0] - x, in[0] + in[2] - x, im->width, &x0, &x1);
    dgx_ui_half_pairs(in[1] - y, in[1] + in[3] - y, im->height, &y0, &y1);
    chunk_t   chunk;
    esp_err_t err = ESP_ERR_NO_MEM;
    if (chunk_begin(paint, &chunk, x1 - x0, y1 - y0)) {
        err = ESP_OK;
        if (bit) amounts(paint->lut, paper, ink);
        else
            for (int k = 0; k < 256; ++k) paint->lut[k] = (uint16_t)dgx_ui_color(paint, k);
        const uint32_t         flags = DGX_VSCREEN_EXACT | DGX_VSCREEN_SCALE(1.5) | (!drawn ? 0u : bit ? over(paint) : DGX_VSCREEN_TRANSPARENT);
        const dgx_image_blit_t how   = {.flags = !bit && picture->solid ? DGX_IMAGE_OPAQUE : 0u, .map = bit ? NULL : picture->map, .color = 255, .bg = picture->zero};
        for (int row = y0; row < y1 && err == ESP_OK; row += chunk.rows) {
            const int h = DGX_MIN(chunk.rows, y1 - row);
            memset(chunk.pixels, bit || drawn ? 0 : (int)paper, (size_t)chunk.width * (size_t)h);
            dgx_vscreen_array_set(paint->indexed, chunk.pixels, chunk.width, h);
            dgx_image_blit(paint->indexed, im->origin_x - x0, im->origin_y - row, im, &how);
            err = dgx_vscreen8_to_screen16(paint->scr, x + x0 / 2 * 3, y + row / 2 * 3, paint->indexed, paint->lut, flags);
        }
        free(chunk.own);
    }
    dgx_screen_clip(paint->scr, was[0], was[1], was[2], was[3]);
    return err == ESP_OK;
}

static const dgx_ui_half_t half = {.text = half_text, .picture = half_picture};
#endif

bool dgx_ui_pixels_half(dgx_ui_t *ui)
{
#ifndef DGX_UI_NO_VSCREEN
    /* a DGX of before the scale takes 1.5 for 1 */
    if (dgx_ui_unit16(ui) == HALF && DGX_VSCREEN_SCALE(1.5) != DGX_VSCREEN_SCALE(1)) {
        DGX_UI_HOOK_NAME(dgx_ui_half, &half);
        if (!ui->pixel_part) ui->pixel_part = 8, ui->needs_layout = true, ui->turned = true; /* the sizes and all the pixels new */
        return true;
    }
#endif
    static atomic_bool told; /* once for the program, every tree and task */
    if (DGX_UI_FIRST(told)) ESP_LOGW(TAG, "dgx_ui_pixels_half() needs a point of 24 sixteenths, CONFIG_DGX_ENABLE_VSCREEN and a DGX that has DGX_VSCREEN_SCALE(1.5): nothing changed");
    return false;
}
