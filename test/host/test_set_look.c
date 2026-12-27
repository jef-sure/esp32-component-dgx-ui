/*
 * dgx_ui_set_look(): a widget of a constant drawn by another look while the program runs, its description copied into the
 * program's memory. After each change the panel is held to a tree made with that look from the start, and what was
 * written lies in the widget's box. The same look again writes nothing; the constant stays as it was; a widget of no
 * number and one of no memory for the copy are refused. A dial changed for one of another colour by its own on_event()
 * stays under the finger; for a look nothing works it loses the finger and the focus. A look of another shape lays the
 * children anew. A list that scrolls and changes its look when a row is picked is told the click after it, and its ticks go on.
 */
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"
#include "panel.h"

static uint32_t colors[4];
static int32_t  value = 60;

static const dgx_ui_ring_look_t warm_p = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 5, .start = -135, .sweep = 270};
static const dgx_ui_ring_look_t cool_p = {.fill = 1, .track = 2, .paper = DGX_UI_PAPER, .width = 5, .start = -135, .sweep = 270};
#define DIAL(p) {.draw = dgx_ui_draw_ring_dial, .params = &p, .fill = DGX_UI_PAPER, .behavior = &dgx_ui_ring_dial_behavior, .shape = &dgx_ui_shape_ring_dial}
static const dgx_ui_look_t warm = DIAL(warm_p), cool = DIAL(cool_p);

static const dgx_ui_look_t *swap_to; /* what on_event() changes the look to; NULL, nothing */
static dgx_ui_widget_t      copy;
static void on_dial(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_CHANGED && swap_to) dgx_ui_set_look(ui, i, swap_to, &copy);
}

static dgx_ui_widget_t     list_copy;
static const dgx_ui_look_t other_list = {.draw = dgx_ui_draw_list, .fill = DGX_UI_PAPER};
static int                 list_clicks, list_ticks;
static void on_list(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_CHANGED) dgx_ui_set_look(ui, i, &other_list, &list_copy);
    list_clicks += what == DGX_UI_EVENT_ACTIVATED;
    list_ticks += what == DGX_UI_EVENT_TICK;
}

static const dgx_ui_widget_t root_w  = {.kind = DGX_UI_BOX, .flags = DGX_UI_ROW, .gap = 4};
static const dgx_ui_widget_t side_w  = {.kind = DGX_UI_FRAME, .want_w = 20, .flags = DGX_UI_STRETCH};
static const dgx_ui_widget_t inner_w = {.kind = DGX_UI_FRAME, .want_h = 8};

typedef struct {
    dgx_ui_t      ui;
    dgx_ui_node_t nodes[4];
    int           dial, inner;
} tree_t;

static void make(tree_t *t, const dgx_ui_widget_t *dial_w)
{
    dgx_ui_init(&t->ui, t->nodes, 4, 1);
    dgx_ui_add(&t->ui, -1, &root_w);
    dgx_ui_add(&t->ui, 0, &side_w);
    t->dial  = dgx_ui_add(&t->ui, 0, dial_w);
    t->inner = dgx_ui_add(&t->ui, t->dial, &inner_w);
}

/* the pixels of the panel other than those of a tree made with the look from the start */
static int unlike(panel_t *panel, const dgx_ui_widget_t *w, const dgx_ui_look_t *look)
{
    dgx_ui_widget_t made = *w;
    static tree_t   other;
    made.look = look;
    make(&other, &made);
    dgx_screen_t  *fresh = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    dgx_ui_paint_t paint = {.scr = fresh, .colors = colors, .color_count = 4};
    dgx_ui_paint(&other.ui, &paint, 0);
    int n = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) n += panel->mem[y][x] != dgx_get_pixel(fresh, x, y);
    dgx_ui_paint_free(&paint);
    dgx_ui_free(&other.ui);
    dgx_screen_destroy(&fresh);
    return n;
}

static void finger(dgx_ui_t *ui, int x, int y, bool pressed, bool released, uint32_t ms)
{
    dgx_ui_pointer(ui, &(dgx_ui_pointer_t){.x = (int16_t)x, .y = (int16_t)y, .down = !released, .pressed = pressed, .released = released, .ms = ms});
}

int main(void)
{
    static const dgx_ui_widget_t dial_w = {.kind = DGX_UI_OWN, .flags = DGX_UI_COLUMN | DGX_UI_REST | DGX_UI_STRETCH, .max = 100, .value = &value, .look = &warm, .on_event = on_dial};
    static tree_t                t;
    static panel_t              *panel;
    panel = panel_make();
    dgx_screen_t                *scr   = &panel->sbus.scr;
    static const uint8_t         rgb[4][3] = {{0, 0, 0}, {80, 180, 240}, {40, 60, 90}, {240, 160, 60}};
    for (int k = 0; k < 4; ++k) colors[k] = dgx_screen_rgb(scr, rgb[k][0], rgb[k][1], rgb[k][2]);
    dgx_ui_paint_t paint = {.scr = scr, .colors = colors, .color_count = 4};
    make(&t, &dial_w);
    dgx_ui_paint(&t.ui, &paint, 0);
    CHECK(unlike(panel, &dial_w, &warm) == 0);
    const dgx_ui_node_t *n = dgx_ui_node(&t.ui, t.dial);

    /* refused: no such widget, no memory for a constant's copy; nothing changed */
    panel_count_from_now(panel);
    CHECK(!dgx_ui_set_look(&t.ui, 9, &cool, &copy) && !dgx_ui_set_look(&t.ui, -1, &cool, &copy) && !dgx_ui_set_look(&t.ui, t.dial, &cool, NULL));
    dgx_ui_paint(&t.ui, &paint, 1);
    CHECK(panel_written(panel) == 0 && n->widget == &dial_w);

    /* another colour: the picture of a tree made so, the constant as it was */
    CHECK(unlike(panel, &dial_w, &cool) > 0);
    CHECK(dgx_ui_set_look(&t.ui, t.dial, &cool, &copy) && n->widget == &copy && copy.look == &cool && dial_w.look == &warm);
    dgx_ui_paint(&t.ui, &paint, 2);
    CHECK(unlike(panel, &dial_w, &cool) == 0 && panel_written(panel) > 0 && panel_written(panel) <= n->w * n->h * 2);

    /* the same look: nothing written; and back */
    panel_count_from_now(panel);
    CHECK(dgx_ui_set_look(&t.ui, t.dial, &cool, &copy));
    dgx_ui_paint(&t.ui, &paint, 3);
    CHECK(panel_written(panel) == 0);
    CHECK(dgx_ui_set_look(&t.ui, t.dial, &warm, &copy));
    dgx_ui_paint(&t.ui, &paint, 4);
    CHECK(unlike(panel, &dial_w, &warm) == 0);

    /* changed by its own on_event() under the finger: still held, the value goes on with the finger */
    const int cx = n->x + n->w / 2, cy = n->y + n->h / 2, r = (n->w < n->h ? n->w : n->h) / 2 - 3;
    swap_to = &cool;
    finger(&t.ui, cx - r, cy, true, false, 100);
    const int32_t left = value;
    CHECK(left < 50 && copy.look == &cool && (n->state.bits & DGX_UI_PRESSED));
    finger(&t.ui, cx, cy - r, false, false, 120);
    CHECK(value > left && (n->state.bits & DGX_UI_PRESSED));
    dgx_ui_paint(&t.ui, &paint, 120);

    /* for a look nothing works, the finger still down: let go of, the focus gone; its children laid as a column's */
    const int laid = dgx_ui_node(&t.ui, t.inner)->y;
    swap_to        = NULL;
    CHECK(t.ui.focus == t.dial);
    CHECK(dgx_ui_set_look(&t.ui, t.dial, &dgx_ui_look_level, &copy) && !(n->state.bits & (DGX_UI_PRESSED | DGX_UI_FOCUSED)) && t.ui.focus < 0);
    const int32_t held = value;
    finger(&t.ui, cx + r, cy, false, false, 140);
    finger(&t.ui, cx + r, cy, false, true, 160);
    CHECK(value == held);
    dgx_ui_paint(&t.ui, &paint, 160);
    CHECK(unlike(panel, &dial_w, &dgx_ui_look_level) == 0 && dgx_ui_node(&t.ui, t.inner)->y != laid);

    dgx_ui_free(&t.ui);

    /* a list that scrolls and changes its look when a row is picked: the click is told after it, and its ticks go on */
    {
        static int32_t               row;
        static char                  rows[] = "One\nTwo\nThree";
        static const dgx_ui_font_variant_t font[] = {{.font = &TerminusTTFMedium12}};
        static const dgx_ui_text_style_t   style  = {.fonts = font, .count = 1};
        static dgx_ui_textbox_t      box;
        static dgx_ui_node_t         nodes[2];
        static dgx_ui_tick_t         tick;
        static dgx_ui_t              ui;
        static const dgx_ui_widget_t list_w = {.kind = DGX_UI_LIST, .value = &row, .max = 2, .text = &box, .flags = DGX_UI_REST, .look = &dgx_ui_look_list, .want_h = 26, .on_event = on_list};
        dgx_ui_textbox_init(&box, rows, sizeof rows, 3, &style);
        dgx_ui_init(&ui, nodes, 2, 1);
        dgx_ui_add(&ui, -1, &root_w);
        const int l = dgx_ui_add(&ui, 0, &list_w);
        CHECK(dgx_ui_tick(&ui, l, &tick, 100));
        dgx_ui_screen(&ui, PANEL_W, PANEL_H, 0);
        dgx_ui_layout(&ui);
        dgx_ui_time(&ui, 0);
        CHECK(list_ticks == 1);
        const dgx_ui_node_t *ln = dgx_ui_node(&ui, l);
        finger(&ui, ln->x + 5, ln->y + 18, true, false, 10);
        finger(&ui, ln->x + 5, ln->y + 18, false, true, 30);
        CHECK(row == 1 && ln->widget == &list_copy && list_clicks == 1);
        dgx_ui_time(&ui, 100);
        CHECK(list_ticks == 2);
        dgx_ui_free(&ui);
    }
    dgx_ui_paint_free(&paint);
    CHECK_DONE();
}
