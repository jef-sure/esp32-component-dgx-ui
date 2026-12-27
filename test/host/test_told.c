/*
 * What a control tells by dgx_ui_paint_changes() when only its value moved: a level bar the part between the two values, a
 * slider the places its knob left and took, a list the two rows, a radio button and a checkbox their mark, and not the
 * whole box. At every step of a run what was told, composed again, leaves the picture of the tree drawn whole; the same
 * tree drawn on a panel behind a bus is that picture too, no pixel written twice. A change of the state, a press or the
 * focus, and a list whose window moved tell what they need. On a panel of 16 bits straight or 18 through the strips
 * (PANEL_BITS, by the Makefile).
 */
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"
#include "panel.h"

static uint32_t       colors[4];
static panel_t       *panel;
static dgx_screen_t  *seen, *fresh;
static uint8_t        buffer[PANEL_W * 3 * 16];
static dgx_ui_paint_t paint, telling;
static dgx_ui_node_t  nodes[2][3];
static dgx_ui_t       trees[2]; /* drawn on the panel; told */
static int32_t        value;

static const dgx_ui_font_variant_t fonts[] = {{.font = &TerminusTTFMedium12}};
static const dgx_ui_text_style_t   style   = {.fonts = fonts, .count = 1};
static dgx_ui_textbox_t            texts[2];

static dgx_ui_rect_t told[16];
static int           told_count;
static void          tell(void *ctx, dgx_ui_rect_t rect)
{
    (void)ctx;
    if (told_count < 16) told[told_count] = rect;
    ++told_count;
}

static int32_t up_down(int k, int top) { return k % (2 * top) <= top ? k % (2 * top) : 2 * top - k % (2 * top); }

/* a run of values 0..top of a widget; most: the pixels a step may tell, a step of `window` (a list whose rows moved) aside */
static void run(const char *what, dgx_ui_widget_t w, const char *text, int top, int most)
{
    static const dgx_ui_widget_t root = {.kind = DGX_UI_BOX};
    dgx_ui_widget_t              own[2];
    int                          off = 0, large = 0, twice = 0, i = 0;
    paint   = (dgx_ui_paint_t){.scr = &panel->sbus.scr, .colors = colors, .color_count = 4, .buffer = buffer, .buffer_size = sizeof buffer};
    telling = (dgx_ui_paint_t){.scr = &panel->sbus.scr, .colors = colors, .color_count = 4};
#if PANEL_BITS == 18
    paint.strips = &dgx_ui_strips;
#endif
    value = 0;
    for (int t = 0; t < 2; ++t) {
        texts[t] = (dgx_ui_textbox_t)DGX_UI_TEXT_CONST(text, 1, &style);
        own[t]   = w;
        own[t].value = &value;
        if (text) own[t].text = &texts[t];
        dgx_ui_init(&trees[t], nodes[t], 3, 1);
        dgx_ui_add(&trees[t], -1, &root);
        i = dgx_ui_add(&trees[t], 0, &own[t]);
    }
    dgx_ui_paint(&trees[0], &paint, 0);
    dgx_ui_paint_changes(&trees[1], &telling, 0, NULL, NULL);
    dgx_fill_rectangle(seen, 0, 0, PANEL_W, PANEL_H, colors[0]);
    dgx_ui_paint_area_to(&trees[1], &telling, seen, NULL, 0, 0, PANEL_W, PANEL_H);
    for (int k = 1; k <= 120; ++k) {
        const bool state = k % 10 == 0; /* pressed for ten steps, let go for ten; and the focus at every thirtieth */
        value = k == 60 ? top : k == 61 ? 0 : up_down(k, top); /* a jump over the whole range too */
        for (int t = 0; t < 2 && state; ++t) {
            dgx_ui_set_state(&trees[t], i, DGX_UI_PRESSED, k / 10 % 2);
            if (k % 30 == 0) dgx_ui_set_state(&trees[t], i, DGX_UI_FOCUSED, k / 30 % 2);
        }
        const uint16_t window = texts[1].top;
        told_count = 0;
        panel_count_from_now(panel);
        dgx_ui_paint(&trees[0], &paint, (uint32_t)k);
        twice += panel_twice(panel);
        dgx_ui_paint_changes(&trees[1], &telling, (uint32_t)k, tell, NULL);
        dgx_ui_paint_t onto = {.scr = seen, .colors = colors, .color_count = 4, .now_ms = (uint32_t)k};
        int            area = 0;
        for (int j = 0; j < told_count && j < 16; ++j) {
            area += told[j].w * told[j].h;
            dgx_ui_paint_area(&trees[1], &onto, told[j].x, told[j].y, told[j].w, told[j].h);
        }
        dgx_ui_paint_free(&onto);
        if (!state && (k < 60 || k > 62) && window == texts[1].top) large += area > most;
        dgx_ui_paint_t whole = {.scr = fresh, .colors = colors, .color_count = 4, .now_ms = (uint32_t)k};
        dgx_fill_rectangle(fresh, 0, 0, PANEL_W, PANEL_H, colors[0]);
        dgx_ui_paint_area_to(&trees[1], &whole, fresh, NULL, 0, 0, PANEL_W, PANEL_H);
        dgx_ui_paint_free(&whole);
        for (int y = 0; y < PANEL_H; ++y)
            for (int x = 0; x < PANEL_W; ++x) {
                const uint32_t right = dgx_get_pixel(fresh, x, y);
                off += dgx_get_pixel(seen, x, y) != right;
                off += panel->mem[y][x] != right;
            }
    }
    CHECK(off == 0 && large == 0 && twice == 0);
    if (off || large || twice) fprintf(stderr, "  %s: %d pixels off, %d steps tell too much, %d pixels twice\n", what, off, large, twice);
    for (int t = 0; t < 2; ++t) dgx_ui_free(&trees[t]);
    dgx_ui_paint_free(&paint), dgx_ui_paint_free(&telling);
}

int main(void)
{
    panel = panel_make();
    seen  = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    fresh = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    colors[0] = dgx_screen_rgb(&panel->sbus.scr, 16, 20, 28), colors[1] = dgx_screen_rgb(&panel->sbus.scr, 232, 232, 222);
    colors[2] = dgx_screen_rgb(&panel->sbus.scr, 44, 60, 86), colors[3] = dgx_screen_rgb(&panel->sbus.scr, 240, 160, 60);

    enum { W = 70, H = 40 };
    static const dgx_ui_band_t bands[] = {{.below = 30, .color = 1}, {.below = 70, .color = 2}};
    for (int from = 0; from < 4; ++from) {
        const dgx_ui_level_look_t level = {.fill = 3, .track = 2, .from = (uint8_t)from, .bands = bands, .band_count = 2, .bands_by = DGX_UI_BANDS_BY_PLACE};
        const dgx_ui_look_t       look  = {.draw = dgx_ui_draw_level, .params = &level, .fill = DGX_UI_PAPER};
        run("a level bar", (dgx_ui_widget_t){.kind = DGX_UI_OWN, .max = 100, .at_x = 5, .at_y = 4, .want_w = W, .want_h = H, .look = &look}, NULL, 100, 2 * W);
    }
    run("a slider", (dgx_ui_widget_t){.kind = DGX_UI_SLIDER, .max = 50, .at_x = 5, .at_y = 4, .want_w = W, .want_h = H, .look = &dgx_ui_look_slider}, NULL, 50, 14 * H);
    run("a list", (dgx_ui_widget_t){.kind = DGX_UI_LIST, .max = 2, .at_x = 5, .at_y = 4, .want_w = W, .want_h = 48, .look = &dgx_ui_look_list}, "Apple\nBanana\nCherry", 2, 2 * 16 * W);
    run("a list that scrolls", (dgx_ui_widget_t){.kind = DGX_UI_LIST, .max = 6, .at_x = 5, .at_y = 4, .want_w = W, .want_h = 48, .look = &dgx_ui_look_list},
        "Apple\nBanana\nCherry\nDamson\nElder\nFig\nGrape", 6, 2 * 17 * W);
    run("a radio button", (dgx_ui_widget_t){.kind = DGX_UI_RADIO, .max = 1, .step = 1, .at_x = 5, .at_y = 4, .want_w = W, .want_h = 24, .look = &dgx_ui_look_radio}, "One", 1, 16 * 16);
    run("a checkbox", (dgx_ui_widget_t){.kind = DGX_UI_SWITCH, .max = 1, .at_x = 5, .at_y = 4, .want_w = W, .want_h = 24, .look = &dgx_ui_look_checkbox}, "One", 1, 16 * 16);
    CHECK_DONE();
}
