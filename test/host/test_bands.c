/*
 * A tree sent by bands (dgx_ui_paint_bands()): two trees alike on two panels, one led by dgx_ui_paint(), the other by
 * bands. After every step the panels hold the same picture, and what the pass returns and its wake are the same: the
 * first pass, a slider moved, a text set, a widget hidden and shown, letters coming, a popup opened and closed. A pass
 * with no change writes nothing. Beside a root smaller than the screen a piece has the paint's background. The way of
 * drawing dgx_ui_drawing_bands starts, paints and stops, and says no on a screen of 1 bit.
 */
#include <string.h>

#include "check.h"
#include "dgx_bands.h"
#include "dgx_draw.h"
#include "dgx_ui_bands.h"
#include "dgx_ui_text.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"
#include "panel.h"

static uint32_t              colors[4] = {0x0841, 0xffff, 0x2104, 0xf800};
static dgx_ui_font_variant_t variant[1];
static dgx_ui_text_style_t   style;

static const dgx_ui_widget_t root_w  = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 1, .gap = 1};
static const dgx_ui_widget_t popup_w = {.kind = DGX_UI_FRAME, .pad = 2};

typedef struct {
    panel_t         *panel;
    dgx_ui_t         ui, popup;
    dgx_ui_node_t    nodes[8], popup_nodes[2];
    char             label_buf[24], lines_buf[24];
    dgx_ui_textbox_t label_box, lines_box;
    dgx_ui_widget_t  label_w, lines_w, slider_w;
    int32_t          place;
    dgx_ui_paint_t   paint;
    int              label, lines, slider;
} side_t;

static side_t sides[2]; /* straight, by bands */

static void make(side_t *s, int w, int h)
{
    memset(s, 0, sizeof *s);
    s->panel = panel_make();
    dgx_ui_textbox_init(&s->label_box, s->label_buf, sizeof s->label_buf, 1, &style);
    dgx_ui_textbox_init(&s->lines_box, s->lines_buf, sizeof s->lines_buf, 1, &style);
    s->label_w  = (dgx_ui_widget_t){.kind = DGX_UI_LABEL, .text = &s->label_box, .want_h = 13};
    s->lines_w  = (dgx_ui_widget_t){.kind = DGX_UI_LABEL, .text = &s->lines_box, .want_h = 13, .look = &dgx_ui_look_lines};
    s->slider_w = (dgx_ui_widget_t){.kind = DGX_UI_SLIDER, .value = &s->place, .max = 100, .want_h = 9, .look = &dgx_ui_look_slider};
    dgx_ui_init(&s->ui, s->nodes, 8, 1);
    dgx_ui_add(&s->ui, -1, &root_w);
    s->label  = dgx_ui_add(&s->ui, 0, &s->label_w);
    s->slider = dgx_ui_add(&s->ui, 0, &s->slider_w);
    s->lines  = dgx_ui_add(&s->ui, 0, &s->lines_w);
    if (w) dgx_ui_set_root(&s->ui, 0, 0, w, h);
    dgx_ui_text_set(&s->ui, s->label, "21.5");
    dgx_ui_text_set(&s->ui, s->lines, "Hello");
    s->paint = (dgx_ui_paint_t){.scr = &s->panel->sbus.scr, .colors = colors, .color_count = 4};
}

/* a pass of both: the pixels unlike inside w by h, and what the passes tell unlike */
static int pass(uint32_t now_ms, int w, int h)
{
    panel_count_from_now(sides[1].panel);
    const bool straight = dgx_ui_paint(&sides[0].ui, &sides[0].paint, now_ms), bands = dgx_ui_paint_bands(&sides[1].ui, &sides[1].paint, now_ms);
    int        faults   = (straight != bands) + (sides[0].paint.wake_ms != sides[1].paint.wake_ms);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) faults += sides[0].panel->mem[y][x] != sides[1].panel->mem[y][x];
    return faults;
}

int main(void)
{
    variant[0] = (dgx_ui_font_variant_t){.font = &TerminusTTFMedium12};
    style      = (dgx_ui_text_style_t){.fonts = variant, .count = 1};
    make(&sides[0], 0, 0), make(&sides[1], 0, 0);
    CHECK(dgx_bands_start(sides[1].paint.scr) == ESP_OK);

    CHECK(pass(0, PANEL_W, PANEL_H) == 0 && panel_written(sides[1].panel) > 0);
    CHECK(pass(1, PANEL_W, PANEL_H) == 0 && panel_written(sides[1].panel) == 0);
    int faults = 0;
    for (int step = 1; step <= 20; ++step) {
        for (int k = 0; k < 2; ++k) {
            side_t *s = &sides[k];
            dgx_ui_set_value(&s->ui, s->slider, step * 37 % 101);
            if (step % 3 == 0) dgx_ui_text_printf(&s->ui, s->label, "%d", step * 7);
            if (step % 5 == 0) dgx_ui_show(&s->ui, s->lines, step % 10 == 0);
        }
        faults += pass((uint32_t)step * 20, PANEL_W, PANEL_H);
    }
    CHECK(faults == 0);
    for (int k = 0; k < 2; ++k) dgx_ui_text_appear(&sides[k].ui, sides[k].lines, 100);
    bool came = false;
    for (uint32_t now_ms = 1000; now_ms < 1700; now_ms += 30) faults += pass(now_ms, PANEL_W, PANEL_H), came = came || sides[1].paint.wake_ms;
    CHECK(faults == 0 && came);

    for (int k = 0; k < 2; ++k) {
        side_t *s = &sides[k];
        dgx_ui_init(&s->popup, s->popup_nodes, 2, 1);
        dgx_ui_add(&s->popup, -1, &popup_w);
        CHECK(dgx_ui_popup_open(&s->ui, &s->popup, 20, 10, 40, 30, 0));
    }
    CHECK(pass(2000, PANEL_W, PANEL_H) == 0);
    for (int k = 0; k < 2; ++k) dgx_ui_set_value(&sides[k].ui, sides[k].slider, 5);
    CHECK(pass(2100, PANEL_W, PANEL_H) == 0);
    for (int k = 0; k < 2; ++k) dgx_ui_popup_close(&sides[k].ui);
    CHECK(pass(2200, PANEL_W, PANEL_H) == 0);
    dgx_bands_stop(sides[1].paint.scr);
    for (int k = 0; k < 2; ++k) dgx_ui_free(&sides[k].popup), dgx_ui_free(&sides[k].ui), free(sides[k].panel);

    /* a root smaller than the screen, its lower edge inside a piece; the way of drawing of the loop */
    enum { ROOT_W = 60, ROOT_H = 40 };
    make(&sides[0], ROOT_W, ROOT_H), make(&sides[1], ROOT_W, ROOT_H);
    dgx_screen_t *scr = sides[1].paint.scr;
    sides[0].paint.background = sides[1].paint.background = 3;
    CHECK(dgx_ui_drawing_bands.paint == dgx_ui_paint_bands && dgx_ui_drawing_bands.start(scr) == ESP_OK);
    CHECK(pass(0, ROOT_W, ROOT_H) == 0);
    int beside = 0, filled = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x)
            if (sides[1].panel->writes[y][x] && (x >= ROOT_W || y >= ROOT_H)) ++filled, beside += sides[1].panel->mem[y][x] != colors[3];
    CHECK(filled > 0 && beside == 0);
    dgx_ui_drawing_bands.stop(scr);
    CHECK(!dgx_bands_begin(scr) && dgx_bands_mark(scr, 0, 0, 8, 8) == ESP_ERR_INVALID_STATE);

    dgx_screen_t *bw = dgx_vscreen_init(32, 32, 1, DgxScreenRGB);
    CHECK(bw && dgx_ui_drawing_bands.start(bw) != ESP_OK);
    bw->destroy(&bw);
    for (int k = 0; k < 2; ++k) dgx_ui_free(&sides[k].ui), free(sides[k].panel);
    CHECK_DONE();
}
