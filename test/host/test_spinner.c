/*
 * The spinner, dgx_ui_draw_spinner. At every time of a run that goes step by step, skips steps, wakes early within a
 * step and passes a turn: the pass asks for the next step and no sooner; no pixel is written twice; the panel is what a
 * fresh paint composes at that time, and that is the ring scale of all the circle from the step's place lit as far as
 * the arc, drawn whole. After the first pass, on a panel drawn straight, only pixels of the ring are written, none of
 * the paper around it or inside it, none of a child inside (through the strips a strip is sent whole). Disabled: the track alone, no time asked; enabled again it turns. Hidden: no time asked.
 * A step writes, and tells by dgx_ui_paint_changes(), only where the arc's ends went.
 * Soft edges: the same against the soft ring scale; over a drawn background on the panel no pixel twice. A spinner of
 * one step, of a turn of fewer ms than steps, an arc out of its range. On a panel behind a bus, 16 bits straight or 18
 * through the strips (PANEL_BITS, by the Makefile).
 */
#include <math.h>
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_ui_paint.h"
#include "dgx_vscreen.h"
#include "panel.h"

static uint32_t       colors[4];
static panel_t       *panel;
static dgx_screen_t  *memory, *reference, *map;
static uint8_t        buffer[PANEL_W * 3 * 16];
static dgx_ui_paint_t paint;
static bool           with_map;

static void draw_map(dgx_ui_paint_t *p, int x, int y, int w, int h, void *ctx)
{
    dgx_vscreen_region_to_screen(p->scr, x - p->ox, y - p->oy, (dgx_screen_t *)ctx, x, y, w, h, 0);
}

static void paint_anew(void)
{
    paint = (dgx_ui_paint_t){.scr = &panel->sbus.scr, .colors = colors, .color_count = 4, .buffer = buffer, .buffer_size = sizeof buffer};
#if PANEL_BITS == 18
    paint.strips = &dgx_ui_strips;
#endif
    if (with_map) dgx_ui_background_set(&paint, draw_map, map);
}

/* a tree composed whole by a fresh paint onto a screen of memory */
static void compose(dgx_ui_t *ui, dgx_screen_t *onto, uint32_t now_ms)
{
    dgx_ui_paint_t fresh = {.scr = onto, .colors = colors, .color_count = 4, .now_ms = now_ms};
    if (with_map) dgx_ui_background_set(&fresh, draw_map, map);
    dgx_fill_rectangle(onto, 0, 0, PANEL_W, PANEL_H, colors[3]);
    dgx_ui_paint_area_to(ui, &fresh, onto, NULL, 0, 0, PANEL_W, PANEL_H);
    dgx_ui_paint_free(&fresh);
}

/* the panel's pixels that differ from a screen of memory */
static int off_from(const dgx_screen_t *screen)
{
    int off = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) off += panel->mem[y][x] != dgx_get_pixel((dgx_screen_t *)screen, x, y);
    return off;
}

static dgx_ui_node_t nodes[4], ring_nodes[4];
static dgx_ui_t      tree, ring_tree;
static int32_t       arc_value;
static const dgx_ui_widget_t free_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};

/* the ring scale the spinner is at a time: all of the circle from the step's place, lit as far as the arc */
static void ring_of(const dgx_ui_spinner_look_t *p, const dgx_ui_widget_t *spinner_w, const dgx_ui_widget_t *child_w, uint32_t now_ms, bool lit)
{
    static dgx_ui_ring_look_t params;
    static dgx_ui_look_t      look;
    static dgx_ui_widget_t    ring_w;
    const uint32_t            steps = p->steps ? p->steps : 1, step_ms = p->turn_ms / steps ? p->turn_ms / steps : 1;
    params = (dgx_ui_ring_look_t){.fill = p->fill, .track = p->track, .paper = p->paper, .width = p->width,
                                  .start = (int16_t)(now_ms / step_ms % steps * 360 / steps), .sweep = 360, .soft = p->soft};
    look   = (dgx_ui_look_t){.draw = dgx_ui_draw_ring, .params = &params, .fill = DGX_UI_PAPER};
    ring_w = *spinner_w;
    ring_w.look = &look, ring_w.value = &arc_value, ring_w.min = 0, ring_w.max = 360;
    arc_value = lit ? (p->arc < 1 ? 1 : p->arc > 359 ? 359 : p->arc) : 0;
    dgx_ui_init(&ring_tree, ring_nodes, 4, 1);
    dgx_ui_add(&ring_tree, -1, &free_w);
    const int i = dgx_ui_add(&ring_tree, 0, &ring_w);
    if (child_w) dgx_ui_add(&ring_tree, i, child_w);
    dgx_ui_paint_t fresh = {.scr = reference, .colors = colors, .color_count = 4};
    dgx_fill_rectangle(reference, 0, 0, PANEL_W, PANEL_H, colors[3]);
    dgx_ui_paint(&ring_tree, &fresh, now_ms); /* laid and drawn whole */
    dgx_ui_paint_free(&fresh), dgx_ui_free(&ring_tree);
}

/* the pixels written that are not the ring's: farther than `edge` pixels from its band, or under a child */
static int written_off_ring(const dgx_ui_node_t *n, const dgx_ui_spinner_look_t *p, const dgx_ui_node_t *child, double edge)
{
    const double side = n->w < n->h ? n->w : n->h, outer = side / 2, inner = outer - p->width;
    int          off  = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) {
            if (!panel->writes[y][x]) continue;
            const double far = hypot(x + 0.5 - (n->x + n->w / 2.0), y + 0.5 - (n->y + n->h / 2.0));
            const bool   in_child = child && x >= child->x && x < child->x + child->w && y >= child->y && y < child->y + child->h;
            off += in_child || far > outer + edge || (inner > 0 && far < inner - edge);
        }
    return off;
}

/* a run of a spinner over times: what each pass asks, writes and leaves on the panel */
static void run(const dgx_ui_spinner_look_t *p, const char *what, bool child)
{
    static const dgx_ui_widget_t inside_w = {.kind = DGX_UI_BOX, .want_w = 9, .want_h = 7, .look = &dgx_ui_look_frame};
    const dgx_ui_look_t          look     = {.draw = dgx_ui_draw_spinner, .params = p, .fill = DGX_UI_PAPER};
    const dgx_ui_widget_t        spin_w   = {.kind = DGX_UI_OWN, .flags = DGX_UI_COLUMN, .pad = 16, .at_x = 20, .at_y = 3, .want_w = 49, .want_h = 49, .look = &look};
    dgx_ui_init(&tree, nodes, 4, 1);
    dgx_ui_add(&tree, -1, &free_w);
    paint_anew();
    const int      i = dgx_ui_add(&tree, 0, &spin_w), c = child ? dgx_ui_add(&tree, i, &inside_w) : -1;
    const uint32_t steps = p->steps ? p->steps : 1, step_ms = p->turn_ms / steps ? p->turn_ms / steps : 1;
    const double   edge  = p->soft ? 1.5 : 0.01;
    static const uint32_t times[] = {0, 30, 99, 100, 250, 251, 1190, 1200, 1201, 5000, 5099, 70000};
    int faults = 0;
    for (size_t k = 0; k < sizeof times / sizeof *times; ++k) {
        const uint32_t now = times[k];
        panel_count_from_now(panel);
        const bool more = dgx_ui_paint(&tree, &paint, now);
        compose(&tree, memory, now);
        const int twice = panel_twice(panel), off = off_from(memory);
        ring_of(p, &spin_w, child ? &inside_w : NULL, now, true);
        const int unlike = with_map ? 0 : off_from(reference);
        const int stray  = k && !paint.strips ? written_off_ring(dgx_ui_node(&tree, i), p, c >= 0 ? dgx_ui_node(&tree, c) : NULL, edge) : 0;
        const bool asked = more && paint.wake_ms == step_ms - now % step_ms;
        const bool held  = twice == 0 && (with_map || off == 0) && unlike == 0 && stray == 0 && asked;
        faults += !held;
        if (!held)
            fprintf(stderr, "  %s at %u ms: %d twice, %d off a fresh paint, %d unlike the ring scale, %d off the ring, wake %u (%s)\n", what, (unsigned)now,
                    twice, off, unlike, stray, (unsigned)paint.wake_ms, more ? "more" : "no more");
    }
    /* disabled: the track alone, no time; enabled again, it turns where the time says */
    dgx_ui_set_state(&tree, i, DGX_UI_DISABLED, true);
    panel_count_from_now(panel);
    bool more = dgx_ui_paint(&tree, &paint, 80000);
    ring_of(p, &spin_w, child ? &inside_w : NULL, 80000, false);
    const bool still = !more && paint.wake_ms == DGX_UI_WAKE_NONE && (with_map || off_from(reference) == 0) && panel_twice(panel) == 0;
    dgx_ui_set_state(&tree, i, DGX_UI_DISABLED, false);
    more = dgx_ui_paint(&tree, &paint, 80123);
    ring_of(p, &spin_w, child ? &inside_w : NULL, 80123, true);
    const bool again = more && paint.wake_ms == step_ms - 80123 % step_ms && (with_map || off_from(reference) == 0);
    /* hidden: nothing drawn, no time asked */
    dgx_ui_show(&tree, i, false);
    more = dgx_ui_paint(&tree, &paint, 90000);
    const bool hidden = !more && paint.wake_ms == DGX_UI_WAKE_NONE;
    CHECK(faults == 0 && still && again && hidden);
    if (!still || !again || !hidden) fprintf(stderr, "  %s: disabled %s, enabled %s, hidden %s\n", what, still ? "held" : "FAILED", again ? "held" : "FAILED", hidden ? "held" : "FAILED");
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);
}

/* only the time moved: what a step writes, or tells by dgx_ui_paint_changes(), is where the arc's two ends went, not the
   ring; within a step nothing; and what was told, composed again, is the tree drawn whole. A band over a part of the
   ring comes and goes meanwhile */
static dgx_ui_rect_t told[8];
static int           told_count;
static void          tell(void *ctx, dgx_ui_rect_t rect)
{
    (void)ctx;
    if (told_count < 8) told[told_count] = rect;
    ++told_count;
}

static void steps(const dgx_ui_spinner_look_t *p, const char *what, bool telling)
{
    const dgx_ui_look_t   look    = {.draw = dgx_ui_draw_spinner, .params = p, .fill = DGX_UI_PAPER};
    const dgx_ui_widget_t spin_w  = {.kind = DGX_UI_OWN, .at_x = 10, .at_y = 3, .want_w = 58, .want_h = 58, .look = &look};
    const uint32_t        step_ms = p->turn_ms / p->steps;
    dgx_screen_t         *seen    = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    dgx_ui_init(&tree, nodes, 4, 1);
    dgx_ui_add(&tree, -1, &free_w);
    paint_anew();
    dgx_ui_add(&tree, 0, &spin_w);
    if (telling) {
        dgx_ui_paint_changes(&tree, &paint, 0, NULL, NULL);
        compose(&tree, seen, 0);
    } else dgx_ui_paint(&tree, &paint, 0);
    int off = 0, large = 0, idle = 0;
    for (uint32_t k = 1; k <= 3u * p->steps; ++k) {
        const bool banded = k % 11 < 4, band_moved = k % 11 == 0 || k % 11 == 4;
        for (int within = 0; within < 2; ++within) { /* the step's first moment, and one more within it */
            const uint32_t now = k * step_ms + (within ? step_ms / 2 : 0);
            paint.cover        = banded ? dgx_ui_rect(0, 30, PANEL_W, 12) : dgx_ui_rect(0, 0, 0, 0);
            told_count = 0;
            panel_count_from_now(panel);
            int area = 0;
            if (telling) {
                dgx_ui_paint_changes(&tree, &paint, now, tell, NULL);
                dgx_ui_paint_t onto = {.scr = seen, .colors = colors, .color_count = 4, .now_ms = now};
                for (int j = 0; j < told_count && j < 8; ++j) {
                    area += told[j].w * told[j].h;
                    dgx_ui_paint_area(&tree, &onto, told[j].x, told[j].y, told[j].w, told[j].h);
                }
                dgx_ui_paint_free(&onto);
            } else {
                dgx_ui_paint(&tree, &paint, now);
                area = panel_written(panel);
                off += panel_twice(panel);
            }
            const bool sparing = telling || !paint.strips; /* the painter's strips are sent whole */
            if (within) idle += sparing && area != 0;
            else if (sparing && !band_moved) large += area * 4 > 58 * 58 || told_count > 4;
            compose(&tree, memory, now);
            for (int y = 0; y < PANEL_H; ++y)
                for (int x = 0; x < PANEL_W; ++x)
                    off += !(banded && y >= 30 && y < 42) && dgx_get_pixel(memory, x, y) != (telling ? dgx_get_pixel(seen, x, y) : panel->mem[y][x]);
        }
    }
    CHECK(off == 0 && large == 0 && idle == 0);
    if (off || large || idle)
        fprintf(stderr, "  steps, %s%s: %d pixels off, %d steps of a large area, %d writes within a step\n", what, telling ? ", told" : "", off, large, idle);
    paint.cover = dgx_ui_rect(0, 0, 0, 0);
    dgx_screen_destroy(&seen);
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);
}

/* a spinner scrolled out of its box, back more than a turn later at any step, then turned on: what a fresh paint draws */
static void scrolled(bool telling)
{
    static int32_t               offset;
    static const dgx_ui_widget_t box_w  = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN | DGX_UI_SCROLL, .value = &offset, .want_w = 60, .want_h = 44, .look = &dgx_ui_look_scroll};
    static const dgx_ui_widget_t spin_w = {.kind = DGX_UI_OWN, .want_w = 40, .want_h = 40, .look = &dgx_ui_look_spinner};
    static const dgx_ui_widget_t tall_w = {.kind = DGX_UI_BOX, .want_h = 90, .look = &dgx_ui_look_frame};
    dgx_screen_t                *seen   = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    int                          off = 0;
    for (uint32_t late = 0; late < 24; ++late) {
        offset = 0;
        dgx_ui_init(&tree, nodes, 4, 1);
        dgx_ui_add(&tree, -1, &free_w);
        paint_anew();
        const int box = dgx_ui_add(&tree, 0, &box_w);
        dgx_ui_add(&tree, box, &spin_w), dgx_ui_add(&tree, box, &tall_w);
        dgx_fill_rectangle(seen, 0, 0, PANEL_W, PANEL_H, colors[3]);
        static const int offsets[] = {0, 0, 60, 60, 0, 0, 0, 20, 20, 5, 5};
        uint32_t         now = 0;
        for (size_t k = 0; k < sizeof offsets / sizeof *offsets; ++k) {
            offset = offsets[k];
            now += k == 4 ? 1200 + late * 50 : 50;
            told_count = 0;
            if (telling) {
                dgx_ui_paint_changes(&tree, &paint, now, tell, NULL);
                dgx_ui_paint_t onto = {.scr = seen, .colors = colors, .color_count = 4, .now_ms = now};
                for (int j = 0; j < told_count && j < 8; ++j) dgx_ui_paint_area(&tree, &onto, told[j].x, told[j].y, told[j].w, told[j].h);
                dgx_ui_paint_free(&onto);
            } else dgx_ui_paint(&tree, &paint, now);
            compose(&tree, memory, now);
            int wrong = 0;
            for (int y = 0; y < PANEL_H; ++y)
                for (int x = 0; x < PANEL_W; ++x) wrong += dgx_get_pixel(memory, x, y) != (telling ? dgx_get_pixel(seen, x, y) : panel->mem[y][x]);
            if (wrong && !off) fprintf(stderr, "  scrolled%s: %d pixels off at pass %d, back %u steps late\n", telling ? ", told" : "", wrong, (int)k, (unsigned)late);
            off += wrong;
        }
        dgx_ui_paint_free(&paint), dgx_ui_free(&tree);
    }
    CHECK(off == 0);
    dgx_screen_destroy(&seen);
}

int main(void)
{
    panel     = panel_make();
    memory    = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    reference = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    map       = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    colors[0] = dgx_screen_rgb(&panel->sbus.scr, 16, 20, 28), colors[1] = dgx_screen_rgb(&panel->sbus.scr, 232, 232, 222);
    colors[2] = dgx_screen_rgb(&panel->sbus.scr, 44, 60, 86), colors[3] = dgx_screen_rgb(&panel->sbus.scr, 240, 160, 60);
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) dgx_set_pixel(map, x, y, (x / 4 + y / 4) % 2 ? colors[2] : colors[0]);

    static const dgx_ui_spinner_look_t hard = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 5, .arc = 100, .steps = 12, .turn_ms = 1200};
    static const dgx_ui_spinner_look_t soft = {.fill = 3, .track = 1, .paper = 0, .width = 6, .arc = 270, .steps = 36, .turn_ms = 1000, .soft = &dgx_ui_ring_soft};
    static const dgx_ui_spinner_look_t one  = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 30, .arc = 400, .steps = 1, .turn_ms = 500};
    static const dgx_ui_spinner_look_t fast = {.fill = 1, .track = 2, .paper = DGX_UI_PAPER, .width = 3, .arc = 0, .steps = 360, .turn_ms = 100};
    run(&hard, "hard", false);
    run(&hard, "hard, a child inside", true);
    run(&soft, "soft", false);
    run(&soft, "soft, a child inside", true);
    run(&one, "one step, a disc, an arc past 359", false);
    run(&fast, "a step under a ms, an arc of 0", false);
    run(dgx_ui_look_spinner.params, "the default look", false);
    static const dgx_ui_spinner_look_t near = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 6, .arc = 8, .steps = 24, .turn_ms = 1200, .soft = &dgx_ui_ring_soft};
    static const dgx_ui_spinner_look_t most = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 6, .arc = 355, .steps = 24, .turn_ms = 1200};
    for (int telling = 0; telling < 2; ++telling) {
        steps(&soft, "soft", telling);
        steps(dgx_ui_look_spinner.params, "the default look", telling);
        steps(&near, "a short arc, its ends side by side", telling);
        steps(&most, "an arc of almost all the ring", telling);
    }
    scrolled(false), scrolled(true);
    with_map = true;
    run(&hard, "hard over a drawn background", false);
    run(&soft, "soft over a drawn background", true);
    CHECK_DONE();
}
