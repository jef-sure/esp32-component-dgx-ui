/*
 * The choice, dgx_ui_look_choice, at points of 1 and 2: three radios of one place drawn as buttons with their text,
 * side by side, and a switch the same. Every pixel of a radio against a button of the same box, text and style drawn
 * by dgx_ui_look_button: one not chosen as a button of the face and the ink, the one chosen as a button of the face
 * `chosen` and the ink `chosen_ink`; pressed, focused and disabled as a button is. A click on a radio chooses it and
 * draws the two that changed and not the third; a switch on and off the same. After each pass no pixel twice,
 * nothing outside the boxes that changed, the panel a fresh composing; on 16 bits straight and 18 through the strips
 * (PANEL_BITS, by the Makefile).
 */
#define PANEL_W 180
#define PANEL_H 100

#include <stdint.h>
#include <stdio.h>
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
static dgx_screen_t  *memory, *model;
static uint8_t        buffer[PANEL_W * 3 * 8];
static dgx_ui_paint_t paint;

static dgx_ui_font_variant_t variant[1];
static dgx_ui_text_style_t   style = {.fonts = variant, .count = 1, .align = DGX_FONT_ALIGN_CENTER};
static dgx_ui_textbox_t      texts[4] = {DGX_UI_TEXT_CONST("Off", 1, &style), DGX_UI_TEXT_CONST("Auto", 1, &style), DGX_UI_TEXT_CONST("On", 1, &style),
                                         DGX_UI_TEXT_CONST("Sound", 1, &style)};

static int32_t mode = 1, sound;

static const dgx_ui_widget_t column_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 2, .gap = 2};
static const dgx_ui_widget_t row_w    = {.kind = DGX_UI_BOX, .flags = DGX_UI_ROW, .gap = 2, .want_h = 16};
static const dgx_ui_widget_t radio_w[3] = {
    {.kind = DGX_UI_RADIO, .flags = DGX_UI_REST, .value = &mode, .step = 0, .text = &texts[0], .look = &dgx_ui_look_choice},
    {.kind = DGX_UI_RADIO, .flags = DGX_UI_REST, .value = &mode, .step = 1, .text = &texts[1], .look = &dgx_ui_look_choice},
    {.kind = DGX_UI_RADIO, .flags = DGX_UI_REST, .value = &mode, .step = 2, .text = &texts[2], .look = &dgx_ui_look_choice}};
static const dgx_ui_widget_t switch_w = {.kind = DGX_UI_SWITCH, .value = &sound, .text = &texts[3], .want_w = 60, .want_h = 16, .look = &dgx_ui_look_choice};

static dgx_ui_node_t nodes[12];
static dgx_ui_t      ui;

static void paint_anew(void)
{
    dgx_ui_paint_free(&paint);
    paint = (dgx_ui_paint_t){.scr = &panel->sbus.scr, .colors = colors, .color_count = 4, .buffer = buffer, .buffer_size = sizeof buffer};
#if PANEL_BITS == 18
    paint.strips = &dgx_ui_strips;
#endif
}

static dgx_ui_rect_t box_of(int i)
{
    const dgx_ui_node_t *n = dgx_ui_node(&ui, i);
    return dgx_ui_rect(n->x, n->y, n->w, n->h);
}

static bool in_rect(dgx_ui_rect_t r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

/* a pass: no pixel twice, nothing outside the boxes given, the panel a fresh composing */
static int pass_in(uint32_t now_ms, const dgx_ui_rect_t *boxes, int count)
{
    panel_count_from_now(panel);
    dgx_ui_paint(&ui, &paint, now_ms);
    int outside = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) {
            if (!panel->writes[y][x]) continue;
            bool in = false;
            for (int k = 0; k < count; ++k) in |= in_rect(boxes[k], x, y);
            outside += !in;
        }
    dgx_ui_paint_t fresh = {.scr = memory, .colors = colors, .color_count = 4, .now_ms = now_ms};
    dgx_fill_rectangle(memory, 0, 0, PANEL_W, PANEL_H, colors[3]);
    dgx_ui_paint_area_to(&ui, &fresh, memory, NULL, 0, 0, PANEL_W, PANEL_H);
    dgx_ui_paint_free(&fresh);
    int off = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) off += panel->mem[y][x] != dgx_get_pixel(memory, x, y);
    return panel_twice(panel) + outside + off;
}

/* the pixels of the panel off a tree of the same shape whose four widgets are buttons drawn by dgx_ui_look_button, each
   of the face and the ink given and of the state of its own: the choice is that button */
static int off_buttons(const int (*pairs)[2])
{
    const dgx_ui_choice_look_t *p = dgx_ui_look_choice.params;
    dgx_ui_button_look_t        as[4];
    dgx_ui_look_t               looks[4];
    dgx_ui_widget_t             w[4];
    dgx_ui_node_t               alone[12];
    dgx_ui_t                    other;
    for (int k = 0; k < 4; ++k) {
        as[k]    = (dgx_ui_button_look_t){.face = (uint8_t)pairs[k][0], .pressed = p->pressed, .focused = p->focused, .disabled = p->disabled,
                                          .ink = (uint8_t)pairs[k][1], .ink_disabled = p->ink_disabled, .shadow = p->shadow, .depth = p->depth};
        looks[k] = (dgx_ui_look_t){.draw = dgx_ui_draw_button, .params = &as[k], .fill = DGX_UI_PAPER};
        w[k]     = k < 3 ? radio_w[k] : switch_w;
        w[k].kind = DGX_UI_BUTTON, w[k].look = &looks[k], w[k].value = NULL;
    }
    dgx_ui_init(&other, alone, 12, ui.unit);
    dgx_ui_add(&other, -1, &column_w);
    const int row = dgx_ui_add(&other, 0, &row_w);
    int       mirror[4];
    for (int k = 0; k < 3; ++k) mirror[k] = dgx_ui_add(&other, row, &w[k]);
    mirror[3] = dgx_ui_add(&other, 0, &w[3]);
    const int mine[4] = {2, 3, 4, 5}; /* the radios and the switch of ui, added in that order */
    for (int k = 0; k < 4; ++k) {
        const unsigned bits = dgx_ui_node(&ui, mine[k])->state.bits & (DGX_UI_PRESSED | DGX_UI_DISABLED);
        if (bits) dgx_ui_set_state(&other, mirror[k], bits, true);
        if (ui.focus == mine[k]) dgx_ui_focus(&other, mirror[k]);
    }
    /* laid and drawn whole by a pass of its own: a tree is laid by its first pass */
    static uint8_t mirror_buffer[PANEL_W * 3 * 8];
    dgx_ui_paint_t fresh = {.scr = model, .colors = colors, .color_count = 4, .buffer = mirror_buffer, .buffer_size = sizeof mirror_buffer};
    dgx_fill_rectangle(model, 0, 0, PANEL_W, PANEL_H, colors[3]);
    dgx_ui_paint(&other, &fresh, 1);
    dgx_ui_paint_free(&fresh);
    int off = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x)
            off += panel->mem[y][x] != dgx_get_pixel(model, x, y);
    return off;
}

static void click(int i, uint32_t ms)
{
    const dgx_ui_rect_t r = box_of(i);
    const int           x = r.x + r.w / 2, y = r.y + r.h / 2;
    dgx_ui_pointer(&ui, &(dgx_ui_pointer_t){.x = (int16_t)x, .y = (int16_t)y, .down = true, .pressed = true, .ms = ms});
    dgx_ui_pointer(&ui, &(dgx_ui_pointer_t){.x = (int16_t)x, .y = (int16_t)y, .released = true, .ms = ms + 30});
}

static bool pass_any_ok(uint32_t now_ms)
{
    return pass_in(now_ms, &(dgx_ui_rect_t){0, 0, PANEL_W, PANEL_H}, 1) == 0;
}

static void at_point(int unit)
{
    uint32_t now = 0;
    dgx_ui_init(&ui, nodes, 12, unit);
    dgx_ui_add(&ui, -1, &column_w);
    const int row = dgx_ui_add(&ui, 0, &row_w);
    int       radio[3];
    for (int k = 0; k < 3; ++k) radio[k] = dgx_ui_add(&ui, row, &radio_w[k]);
    const int sw = dgx_ui_add(&ui, 0, &switch_w);
    mode = 1, sound = 0;
    paint_anew();
    CHECK(pass_in(now += 10, &(dgx_ui_rect_t){0, 0, PANEL_W, PANEL_H}, 1) == 0);
    const dgx_ui_choice_look_t *p = dgx_ui_look_choice.params;

    /* the one chosen of the chosen colours, the others a plain button, side by side as wide */
    CHECK(box_of(radio[0]).w == box_of(radio[1]).w || box_of(radio[1]).w == box_of(radio[2]).w);
    CHECK(off_buttons((const int[4][2]){{p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}, {p->face, p->ink}}) == 0);

    /* a click on another: the two that changed drawn, not the third */
    click(radio[2], now += 10);
    const dgx_ui_rect_t changed[2] = {box_of(radio[1]), box_of(radio[2])};
    CHECK(mode == 2 && pass_in(now += 50, changed, 2) == 0);
    CHECK(off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}}) == 0);

    /* pressed, focused and disabled as a button is */
    dgx_ui_set_state(&ui, radio[0], DGX_UI_PRESSED, true);
    CHECK(pass_any_ok(now += 10) && off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}}) == 0);
    dgx_ui_set_state(&ui, radio[0], DGX_UI_PRESSED, false);
    dgx_ui_focus(&ui, radio[2]);
    CHECK(pass_any_ok(now += 10) && off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}}) == 0);
    dgx_ui_set_state(&ui, radio[0], DGX_UI_DISABLED, true);
    CHECK(pass_any_ok(now += 10) && off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}}) == 0);
    dgx_ui_set_state(&ui, radio[0], DGX_UI_DISABLED, false);

    /* the switch on and off */
    click(sw, now += 10);
    CHECK(sound != 0 && pass_in(now += 50, &(dgx_ui_rect_t){0, 0, PANEL_W, PANEL_H}, 1) == 0 && off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->chosen, p->chosen_ink}}) == 0);
    click(sw, now += 10);
    CHECK(sound == 0 && pass_in(now += 50, &(dgx_ui_rect_t){0, 0, PANEL_W, PANEL_H}, 1) == 0 && off_buttons((const int[4][2]){{p->face, p->ink}, {p->face, p->ink}, {p->chosen, p->chosen_ink}, {p->face, p->ink}}) == 0);
}

int main(void)
{
    panel  = panel_make();
    memory = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    model  = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    colors[0] = dgx_screen_rgb(&panel->sbus.scr, 16, 20, 28), colors[1] = dgx_screen_rgb(&panel->sbus.scr, 232, 232, 222);
    colors[2] = dgx_screen_rgb(&panel->sbus.scr, 44, 60, 86), colors[3] = dgx_screen_rgb(&panel->sbus.scr, 240, 160, 60);
    variant[0] = (dgx_ui_font_variant_t){.font = &TerminusTTFMedium12};
    for (int unit = 1; unit <= 2; ++unit) at_point(unit);
    dgx_ui_paint_free(&paint);
    CHECK_DONE();
}
