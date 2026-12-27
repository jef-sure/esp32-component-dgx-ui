/*
 * The chart, dgx_ui_look_chart (dgx_ui_chart.h): series of the program's values drawn by DGX's charts in a widget's
 * box, with the axes and the legend. Drawn whole; a value pushed by a sweep, only the columns of the field it reaches;
 * a value that moves the scale, the whole box with the marks; a shift, the whole box; two changes between passes, the
 * whole box; values written by the program and told; the scale fixed. Its second users: a second chart of the same values, a composing
 * between passes, the strips of 18 bits. A chart of no values, of no font, of no room; a paint of no buffer, the chart through a band of its own. After each pass on a panel
 * behind a bus (16 bits, the chart through the paint's buffer; 18 through the painter's strips): no pixel written
 * twice, and the panel as a fresh paint composes the tree.
 */
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_ui_chart.h"
#include "dgx_ui_paint.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"
#include "panel.h"

static uint32_t       colors[6];
static panel_t       *panel;
static dgx_screen_t  *memory;
static uint8_t        buffer[PANEL_W * 3 * 16];
static dgx_ui_paint_t paint;
static bool           no_buffer;

static void paint_anew(void)
{
    paint = (dgx_ui_paint_t){.scr = &panel->sbus.scr, .colors = colors, .color_count = 6, .buffer = no_buffer ? NULL : buffer,
                             .buffer_size = no_buffer ? 0 : sizeof buffer};
#if PANEL_BITS == 18
    paint.strips = &dgx_ui_strips;
#endif
}

/* the panel against the tree as a fresh paint composes it; and no pixel twice */
static int twice_or_off(dgx_ui_t *ui, uint32_t now_ms)
{
    dgx_ui_paint_t fresh = {.scr = memory, .colors = colors, .color_count = 6, .now_ms = now_ms};
    dgx_fill_rectangle(memory, 0, 0, PANEL_W, PANEL_H, colors[3]);
    dgx_ui_paint_area_to(ui, &fresh, memory, NULL, 0, 0, PANEL_W, PANEL_H);
    dgx_ui_paint_free(&fresh);
    int off = 0;
    for (int y = 0; y < PANEL_H; ++y)
        for (int x = 0; x < PANEL_W; ++x) off += panel->mem[y][x] != dgx_get_pixel(memory, x, y);
    return panel_twice(panel) + off;
}

static int pass(dgx_ui_t *ui, uint32_t now_ms)
{
    panel_count_from_now(panel);
    dgx_ui_paint(ui, &paint, now_ms);
    return twice_or_off(ui, now_ms);
}

static uint32_t panel_color(int k)
{
    static dgx_screen_t *probe;
    if (!probe) probe = dgx_vscreen_init(1, 1, PANEL_BITS, DgxScreenRGB);
    dgx_set_pixel(probe, 0, 0, colors[k]);
    return dgx_get_pixel(probe, 0, 0);
}

static int count_in(int x0, int y0, int w, int h, uint32_t color)
{
    int count = 0;
    for (int y = y0; y < y0 + h; ++y)
        for (int x = x0; x < x0 + w; ++x) count += y < PANEL_H && x < PANEL_W && panel->mem[y][x] == color;
    return count;
}

/* the program's values: two series of 24 places */
enum { PLACES = 24 };
static int32_t             temperature[PLACES], rain[PLACES];
static dgx_ui_chart_data_t day = DGX_UI_CHART_DATA(PLACES, temperature, rain);
static const dgx_ui_chart_series_t day_series[] = {
    {.name = "Temp", .kind = DGX_CHART_LINE, .flags = DGX_CHART_AREA, .decimals = 1, .unit = "C"},
    {.name = "Rain", .kind = DGX_CHART_BARS, .flags = DGX_CHART_RIGHT},
};
static const dgx_ui_chart_t day_chart = {.series = day_series, .series_count = 2, .data = &day};

/* the look: colours 4 and 5 the series', the font Terminus, the legend at the top, three axes */
static const dgx_ui_chart_look_t look_params = {.paper  = 0, .field = 0, .grid = 3, .axis = 3, .ink = 1, .color1 = 4, .color2 = 5, .color3 = 2,
                                                .color4 = 1, .axes = DGX_UI_CHART_AXIS_LEFT | DGX_UI_CHART_AXIS_RIGHT | DGX_UI_CHART_AXIS_BOTTOM,
                                                .legend = DGX_UI_CHART_LEGEND_TOP, .font = &TerminusTTFMedium12};
static const dgx_ui_look_t       look = {.draw = dgx_ui_draw_chart, .params = &look_params, .fill = DGX_UI_PAPER};
static const dgx_ui_chart_look_t plain_params = {.paper = 0, .field = 2, .grid = DGX_UI_PAPER, .axis = 3, .ink = 1, .color1 = 4, .color2 = 5, .color3 = 2, .color4 = 1};
static const dgx_ui_look_t       plain = {.draw = dgx_ui_draw_chart, .params = &plain_params, .fill = DGX_UI_PAPER};

static const dgx_ui_widget_t column_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 2, .gap = 2};
static const dgx_ui_widget_t chart_w  = {.kind = DGX_UI_OWN, .flags = DGX_UI_REST, .look = &look, .step = 6, .value = &day.version, .own = (void *)&day_chart};
static const dgx_ui_widget_t plain_w  = {.kind = DGX_UI_OWN, .want_h = 16, .look = &plain, .value = &day.version, .own = (void *)&day_chart};
static const dgx_ui_chart_t  empty_chart = {.series = day_series, .series_count = 2, .data = NULL};
static const dgx_ui_widget_t empty_w     = {.kind = DGX_UI_OWN, .want_h = 6, .look = &dgx_ui_look_chart, .own = (void *)&empty_chart};

static dgx_ui_node_t nodes[6];
static dgx_ui_t      tree;


static void fill_values(int base)
{
    for (int k = 0; k < PLACES; ++k) temperature[k] = base + (k % 7) * 10, rain[k] = k % 3;
    day.first = day.next = 0, day.shifted = 0;
    dgx_ui_chart_changed(&day, 0, PLACES);
}

/* the last pass wrote only some columns of the field: on 16 bits, where the chart goes through the paint's buffer itself;
   through the painter's strips of 18 bits a widget is drawn whole, so there it is not asked */
static int  whole;
static bool little(void)
{
    return PANEL_BITS != 16 || (panel_written(panel) > 0 && panel_written(panel) < whole / 3);
}

/* and only the field, by the same: more than the columns of a value or two, and
   without the legend and the labels, the most of this small box */
static bool field_alone(const dgx_ui_node_t *n)
{
    return PANEL_BITS != 16 || (panel_written(panel) > n->w * n->h / 10 && panel_written(panel) < n->w * n->h / 3);
}

int main(void)
{
    panel  = panel_make();
    memory = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);
    dgx_screen_t *scr = &panel->sbus.scr;
    colors[0] = dgx_screen_rgb(scr, 0, 0, 0), colors[1] = dgx_screen_rgb(scr, 230, 230, 230), colors[2] = dgx_screen_rgb(scr, 40, 60, 90);
    colors[3] = dgx_screen_rgb(scr, 90, 90, 90), colors[4] = dgx_screen_rgb(scr, 240, 160, 60), colors[5] = dgx_screen_rgb(scr, 60, 140, 240);

    /* drawn whole: the legend's marks in the series' colours, the axes, the field */
    fill_values(200);
    dgx_ui_init(&tree, nodes, 6, 1);
    dgx_ui_add(&tree, -1, &column_w);
    const int chart = dgx_ui_add(&tree, 0, &chart_w);
    paint_anew();
    uint32_t now = 0;
    CHECK(pass(&tree, now += 10) == 0);
    const dgx_ui_node_t *n = dgx_ui_node(&tree, chart);
    CHECK(count_in(n->x, n->y, n->w, 14, panel_color(4)) > 0); /* the legend's mark of Temp, and its line under it */
    CHECK(count_in(n->x, n->y, n->w, 14, panel_color(5)) > 0);
    CHECK(count_in(n->x, n->y + 14, n->w, n->h - 14, panel_color(5)) > 0); /* the bars of Rain */
    whole = panel_written(panel);
    CHECK(whole >= n->w * n->h);

    /* a sweep: a value in the place of the oldest, the next one emptied: only the columns about them */
    day.mode = DGX_CHART_SWEEP;
    fill_values(200);
    CHECK(pass(&tree, now += 10) == 0);
    dgx_ui_chart_push(&day, (const int32_t[]){230, 1});
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(little());
    dgx_ui_chart_push(&day, (const int32_t[]){210, 2});
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(little());
    /* round the end: the last place and the first */
    for (int k = 2; k < PLACES; ++k) dgx_ui_chart_push(&day, (const int32_t[]){200 + (k % 7) * 10, k % 3}); /* the same values: the scale stays */
    CHECK(day.next == 0 && temperature[0] == DGX_CHART_GAP);
    CHECK(pass(&tree, now += 10) == 0);
    dgx_ui_chart_push(&day, (const int32_t[]){225, 1});
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(little());

    /* a value past the scale: the scale moves, the whole box with its marks */
    dgx_ui_chart_push(&day, (const int32_t[]){900, 1});
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(panel_written(panel) >= n->w * n->h);

    /* two changes between passes: the field, the axes and the legend left as they are */
    dgx_ui_chart_push(&day, (const int32_t[]){880, 1});
    dgx_ui_chart_push(&day, (const int32_t[]){870, 2});
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(field_alone(n));
    /* all of the values at once, the scale as it was: the field */
    for (int k = 0; k < PLACES; ++k) rain[k] = 2 - rain[k] % 3;
    dgx_ui_chart_changed(&day, 0, PLACES);
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(field_alone(n));

    /* a shift: everything moves left, the whole box */
    day.mode = DGX_CHART_SHIFT;
    fill_values(200);
    CHECK(pass(&tree, now += 10) == 0);
    dgx_ui_chart_push(&day, (const int32_t[]){240, 0});
    CHECK(day.first == 1 && day.shifted == 1 && temperature[0] == 240);
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(panel_written(panel) >= n->w * n->h - n->w * 14);

    /* values the program wrote itself, told: drawn at the next pass */
    day.mode = DGX_CHART_SWEEP;
    fill_values(200);
    CHECK(pass(&tree, now += 10) == 0);
    temperature[10] = 230;
    dgx_ui_chart_changed(&day, 10, 1);
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(little());
    /* a composing between passes changes nothing the chart remembers */
    dgx_ui_paint_area(&tree, &paint, 0, 0, PANEL_W, PANEL_H);
    temperature[11] = 220;
    dgx_ui_chart_changed(&day, 11, 1);
    CHECK(pass(&tree, now += 10) == 0);
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);

    /* a second chart of the same values: each right at every pass, though they draw it in turn */
    fill_values(200);
    dgx_ui_init(&tree, nodes, 6, 1);
    dgx_ui_add(&tree, -1, &column_w);
    dgx_ui_add(&tree, 0, &chart_w);
    dgx_ui_add(&tree, 0, &plain_w);
    paint_anew();
    CHECK(pass(&tree, now += 10) == 0);
    for (int k = 0; k < 5; ++k) {
        dgx_ui_chart_push(&day, (const int32_t[]){200 + 7 * k, k % 3});
        CHECK(pass(&tree, now += 10) == 0);
    }
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);

    /* the scale fixed by min and max: its value counts the changes, whatever they are, below the scale and past it */
    static const dgx_ui_widget_t fixed_w = {.kind = DGX_UI_OWN, .flags = DGX_UI_REST, .look = &look, .step = 6, .min = 150, .max = 300,
                                            .value = &day.version, .own = (void *)&day_chart};
    static const int32_t counts[] = {0, 149, 299, 1000};
    fill_values(200);
    dgx_ui_init(&tree, nodes, 6, 1);
    dgx_ui_add(&tree, -1, &column_w);
    const int fixed = dgx_ui_add(&tree, 0, &fixed_w);
    paint_anew();
    for (size_t k = 0; k < sizeof counts / sizeof *counts; ++k) {
        day.version = counts[k];
        CHECK(pass(&tree, now += 10) == 0);
        for (int change = 0; change < 3; ++change) {
            dgx_ui_chart_push(&day, (const int32_t[]){160 + 40 * change + 5 * (int)k, change});
            CHECK(dgx_ui_value(&tree, fixed) == day.version);
            CHECK(pass(&tree, now += 10) == 0);
            CHECK(little());
        }
    }
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);

    /* a chart of no values: its box is paper; the panel straight with no buffer: drawn, its paper first */
    dgx_ui_init(&tree, nodes, 6, 1);
    dgx_ui_add(&tree, -1, &column_w);
    const int empty = dgx_ui_add(&tree, 0, &empty_w);
    paint_anew();
    CHECK(pass(&tree, now += 10) == 0);
    CHECK(count_in(dgx_ui_node(&tree, empty)->x, dgx_ui_node(&tree, empty)->y, dgx_ui_node(&tree, empty)->w, dgx_ui_node(&tree, empty)->h, panel_color(0)) > 0);
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);

    no_buffer = true;
    fill_values(200);
    dgx_ui_init(&tree, nodes, 6, 1);
    dgx_ui_add(&tree, -1, &column_w);
    const int straight = dgx_ui_add(&tree, 0, &chart_w);
    paint_anew();
    CHECK(pass(&tree, now += 10) == 0); /* no buffer: a band of the heap of its own, every pixel once all the same */
    n = dgx_ui_node(&tree, straight);
    CHECK(panel_written(panel) >= n->w * n->h);
    dgx_ui_chart_push(&day, (const int32_t[]){215, 1});
    CHECK(pass(&tree, now += 10) == 0);
    dgx_ui_paint_free(&paint), dgx_ui_free(&tree);

    dgx_screen_destroy(&memory);
    free(panel);
    CHECK_DONE();
}
