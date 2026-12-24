/*
 * A tree at a point of a pixel and a half whose pictures and bitmap fonts of points grow by it too
 * (dgx_ui_pixels_half()): their sizes, (3 n + 1) / 2 for n pixels, and as they were without the call, at another point
 * and at a whole one. Each picture, text and frame of nine against a plain writing of the rule: the drawing of a pixel
 * a pixel made three times as large, every four mixed into one by channels, the pairs counted from the widget's own
 * corner at an odd place and at an even one; over a drawn background as amounts of the ink where the screen is read,
 * and without the pixels three of whose four are empty where it is not. A tree of every look of a text and a picture is
 * the same drawn whole, in strips of any height from any row, by a buffer of any size and by none; on a panel behind a
 * bus every pixel goes once. With no memory, and at 18 bits (test_half18), a picture and a text lie a pixel a pixel in
 * the middle of their places.
 */
#define PANEL_W 320
#define PANEL_H 320
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_image.h"
#include "dgx_ui_dropdown.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"
#include "panel.h"

/* the allocator, made to refuse by the test */
static bool refuse;
void       *__real_malloc(size_t size);
void       *__wrap_malloc(size_t size);
void       *__wrap_malloc(size_t size) { return refuse ? NULL : __real_malloc(size); }

enum { COLORS = 8, NODES = 32 };
static uint32_t colors[COLORS] = {0x0000, 0xffff, 0x2104, 0xf800, 0x07e0, 0x001f, 0xffe0, 0x7bef};
static const dgx_font_t *const font = &TerminusTTFMedium12;

static dgx_ui_node_t nodes[NODES];
static dgx_ui_t      ui;
static uint8_t       buffer[16384];

/* a picture in memory, 16 bits a pixel; -1 a pixel of none */
typedef struct {
    int w, h;
    int at[240 * 120];
} map_t;

static int grown(int n) { return (3 * n + 1) / 2; }

#if PANEL_BITS == 16
/* a channel of a colour of 5, 6 and 5 bits */
static int channel(int color, int c) { return c == 0 ? color >> 11 & 31 : c == 1 ? color >> 5 & 63 : color & 31; }

/* the rule: a pixel of the larger picture is the mean of the four of the one three times as large, halves up, those of
   none left out, and none itself when three of them are */
static int plain(const map_t *m, int x, int y)
{
    int n = 0, sum[3] = {0, 0, 0};
    for (int k = 0; k < 4; ++k) {
        int sx = (2 * x + (k & 1)) / 3, sy = (2 * y + (k >> 1)) / 3;
        if (sx >= m->w) sx = m->w - 1;
        if (sy >= m->h) sy = m->h - 1;
        const int v = m->at[sy * m->w + sx];
        if (v < 0) continue;
        ++n;
        for (int c = 0; c < 3; ++c) sum[c] += channel(v, c);
    }
    if (n < 2) return -1;
    for (int c = 0; c < 3; ++c) sum[c] = (sum[c] + n / 2) / n;
    return sum[0] << 11 | sum[1] << 5 | sum[2];
}
#endif

/* the pictures: an odd and an even size, of 1, 4 and 8 bits, their values a pattern */
static uint8_t     bits1[11 * 2], bits4[11 * 7], bits8[12 * 14];
static uint8_t     map4[15], map8[255];
static dgx_image_t im1 = {.width = 12, .height = 11, .format = DGX_IMAGE_1BPP, .data = bits1};
static dgx_image_t im4 = {.width = 13, .height = 11, .format = DGX_IMAGE_4BPP, .data = bits4};
static dgx_image_t im8 = {.width = 14, .height = 12, .format = DGX_IMAGE_8BPP, .data = bits8};

static int value(const dgx_image_t *im, int x, int y)
{
    const int v = (x * 7 + y * 5 + x * y) % 11;
    return im->format == DGX_IMAGE_1BPP ? v % 3 == 0 : im->format == DGX_IMAGE_4BPP ? v % 6 : v % 7;
}

static void make_pictures(void)
{
    for (int y = 0; y < 11; ++y)
        for (int x = 0; x < 12; ++x)
            if (value(&im1, x, y)) bits1[y * 2 + x / 8] |= (uint8_t)(0x80u >> x % 8);
    for (int y = 0; y < 11; ++y)
        for (int x = 0; x < 13; ++x) bits4[y * 7 + x / 2] |= (uint8_t)(value(&im4, x, y) << (x % 2 ? 0 : 4));
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < 14; ++x) bits8[y * 14 + x] = (uint8_t)value(&im8, x, y);
    for (int v = 1; v < 15; ++v) map4[v - 1] = (uint8_t)(1 + (v * 3) % 7);
    for (int v = 1; v < 255; ++v) map8[v - 1] = (uint8_t)(v % 8); /* a value of the index 0 among them */
}

/* the picture as a map of colours: its value 0 `zero`, a pixel of the index 0 none when `holes` */
static void picture_map(const dgx_ui_picture_t *p, int zero, int ink, bool holes, map_t *m)
{
    const dgx_image_t *im = p->image;
    m->w = im->width, m->h = im->height;
    for (int y = 0; y < m->h; ++y)
        for (int x = 0; x < m->w; ++x) {
            const int v     = value(im, x, y);
            const int index = im->format == DGX_IMAGE_1BPP ? (v ? ink : zero) : v ? (p->map ? p->map[v - 1] : v) : p->solid ? p->zero : zero;
            m->at[y * m->w + x] = holes && !index ? -1 : (int)colors[index];
        }
}

/* a line of text a pixel a pixel, in `ink` on `paper`, colours; paper -1: none */
static void text_map(const char *text, int ink, int paper, map_t *m)
{
    const dgx_font_context_t measure = {.font = font};
    m->w = dgx_font_bounds(&measure, text, NULL, NULL), m->h = font->y_bottom_max - font->y_offset_lowest;
    dgx_screen_t            *s   = dgx_vscreen_init(m->w, m->h, 8, DgxScreenRGB);
    const dgx_font_context_t ctx = {.scr = s, .font = font, .color = 255};
    dgx_fill_rectangle(s, 0, 0, m->w, m->h, 0);
    dgx_font_draw(&ctx, 0, -font->y_offset_lowest, text);
    for (int k = 0; k < m->w * m->h; ++k) m->at[k] = dgx_get_pixel(s, k % m->w, k / m->w) ? ink : paper;
    dgx_screen_destroy(&s);
}

/* the program's background: a pattern of its own */
static uint32_t ground(int x, int y) { return (uint32_t)((x * 3 & 31) << 11 | (y * 5 & 63) << 5 | ((x + y) & 31)); }
static void     draw_ground(dgx_ui_paint_t *paint, int x, int y, int w, int h, void *ctx)
{
    (void)ctx;
    for (int k = 0; k < w * h; ++k) dgx_set_pixel(paint->scr, x + k % w - paint->ox, y + k / w - paint->oy, ground(x + k % w, y + k / w));
}

static dgx_ui_paint_t paint_of(dgx_screen_t *scr, size_t room, bool background)
{
    dgx_ui_paint_t p = {.scr = scr, .colors = colors, .color_count = COLORS, .buffer = room ? buffer : NULL, .buffer_size = room};
    if (background) dgx_ui_background_set(&p, draw_ground, NULL);
    return p;
}

/* a root with a pad, and one widget in it, at a point of a pixel and a half; its number */
static dgx_ui_widget_t root_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};
static int             only(const dgx_ui_widget_t *w, int pad)
{
    root_w.pad = (int8_t)pad;
    dgx_ui_init16(&ui, nodes, NODES, 24);
    CHECK(dgx_ui_pixels_half(&ui));
    dgx_ui_add(&ui, -1, &root_w);
    return dgx_ui_add(&ui, 0, w);
}


#if PANEL_BITS == 16
static int get(dgx_screen_t *scr, int x, int y) { return (int)dgx_get_pixel(scr, x, y); }

/* the pixels where the screen is not the larger picture with its corner at x, y, within w x h of it; under: a pixel of
   none is the program's background, else it is not to be there */
static int apart(dgx_screen_t *scr, const map_t *m, int x, int y, bool under)
{
    int bad = 0;
    for (int dy = 0; dy < grown(m->h); ++dy)
        for (int dx = 0; dx < grown(m->w); ++dx) {
            int want = plain(m, dx, dy);
            if (want < 0) want = under ? (int)ground(x + dx, y + dy) : -1;
            if (get(scr, x + dx, y + dy) != want && !bad++)
                fprintf(stderr, "  first apart at %d,%d: %x, not %x\n", dx, dy, get(scr, x + dx, y + dy), want);
        }
    return bad;
}

/* the same of amounts of an ink over the background where the screen is read: 32 steps, as a mask of DGX goes */
static int apart_mask(dgx_screen_t *scr, map_t *m, int ink, int x, int y)
{
    int bad = 0;
    for (int dy = 0; dy < grown(m->h); ++dy)
        for (int dx = 0; dx < grown(m->w); ++dx) {
            int amount = 0;
            for (int k = 0; k < 4; ++k) {
                int sx = (2 * dx + (k & 1)) / 3, sy = (2 * dy + (k >> 1)) / 3;
                if (sx >= m->w) sx = m->w - 1;
                if (sy >= m->h) sy = m->h - 1;
                amount += m->at[sy * m->w + sx] >= 0 ? 255 : 0;
            }
            amount         = (amount + 2) / 4;
            const int part = (amount * 32 + 127) / 255, was = (int)ground(x + dx, y + dy), is = get(scr, x + dx, y + dy);
            for (int c = 0; c < 3; ++c) {
                const int want = (channel(ink, c) * part + channel(was, c) * (32 - part)) / 32;
                if (channel(is, c) != want && !bad++) fprintf(stderr, "  first apart at %d,%d channel %d: %d, not %d\n", dx, dy, c, channel(is, c), want);
            }
        }
    return bad;
}
#endif

/* ---- a tree of every look a picture and a text have ---- */

static const dgx_ui_font_variant_t crisp[]  = {{.font = &TerminusTTFMedium12, .points = true}};
static const dgx_ui_text_style_t   left     = {.fonts = crisp, .count = 1}, center = {.fonts = crisp, .count = 1, .align = DGX_FONT_ALIGN_CENTER},
                                 right      = {.fonts = crisp, .count = 1, .align = DGX_FONT_ALIGN_RIGHT, .flags = DGX_UI_STYLE_MIDDLE};
static dgx_ui_picture_t pic1 = {.image = &im1, .scale = 1}, pic4 = {.image = &im4, .map = map4, .scale = 1}, pic8 = {.image = &im8, .map = map8, .scale = 1},
                        solid8 = {.image = &im8, .map = map8, .scale = 1, .solid = 1, .zero = 6}, twice4 = {.image = &im4, .map = map4, .scale = 2};
static dgx_ui_picture_t         nine_pieces[9];
static const dgx_ui_nine_look_t nine_params = {.pieces = nine_pieces, .fill = 2, .ink = 1};
static const dgx_ui_look_t      nine        = {.draw = dgx_ui_draw_nine, .params = &nine_params, .fill = 2};

static dgx_ui_textbox_t boxes[10];
static char             words[10][80];
static int32_t          one = 1;

static dgx_ui_textbox_t *text_box(int k, const dgx_ui_text_style_t *style, const char *text)
{
    dgx_ui_textbox_init(&boxes[k], words[k], sizeof words[k], 1, style);
    snprintf(words[k], sizeof words[k], "%s", text);
    return &boxes[k];
}

enum { COLUMN1, COLUMN2, W_PIC1, W_PIC4, W_PIC8, W_SOLID, W_TWICE, W_NINE, W_IN_NINE, W_IN_BUTTON, W_LABEL, W_CENTER, W_RIGHT, W_LINES, W_BUTTON, W_INPUT, W_LIST, W_DROP,
       W_CHECK, W_RADIO, WIDGETS };
static dgx_ui_widget_t all_w[WIDGETS];
static int             all_i[WIDGETS];

static void make_all(int pad)
{
    for (int k = 0; k < 9; ++k) nine_pieces[k] = k % 2 ? pic4 : k == 4 ? pic8 : pic1;
    root_w = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_ROW, .pad = (int8_t)pad, .gap = 3};
    const dgx_ui_widget_t init[WIDGETS] = {
        [COLUMN1]     = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .gap = 1, .want_w = 90},
        [COLUMN2]     = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .gap = 1, .want_w = 100},
        [W_PIC1]      = {.kind = DGX_UI_PICTURE, .picture = &pic1, .look = &dgx_ui_look_picture},
        [W_PIC4]      = {.kind = DGX_UI_PICTURE, .picture = &pic4, .look = &dgx_ui_look_indexed},
        [W_PIC8]      = {.kind = DGX_UI_PICTURE, .picture = &pic8, .look = &dgx_ui_look_indexed},
        [W_SOLID]     = {.kind = DGX_UI_PICTURE, .picture = &solid8, .look = &dgx_ui_look_indexed},
        [W_TWICE]     = {.kind = DGX_UI_PICTURE, .picture = &twice4, .look = &dgx_ui_look_indexed},
        [W_NINE]      = {.kind = DGX_UI_FRAME, .flags = DGX_UI_COLUMN, .pad = 5, .gap = 1, .want_h = 49, .look = &nine},
        [W_IN_NINE]   = {.kind = DGX_UI_LABEL, .text = text_box(0, &left, "in a frame"), .want_w = 61, .look = &dgx_ui_look_text},
        [W_IN_BUTTON] = {.kind = DGX_UI_BUTTON, .text = text_box(1, &center, "Yes"), .want_h = 17, .want_w = 33, .look = &dgx_ui_look_button},
        [W_LABEL]     = {.kind = DGX_UI_LABEL, .text = text_box(2, &left, "Label: jgy 0123456789 cut"), .look = &dgx_ui_look_text},
        [W_CENTER]    = {.kind = DGX_UI_LABEL, .text = text_box(3, &center, "center"), .look = &dgx_ui_look_text},
        [W_RIGHT]     = {.kind = DGX_UI_LABEL, .text = text_box(4, &right, "right"), .want_h = 17, .look = &dgx_ui_look_text},
        [W_LINES]     = {.kind = DGX_UI_LABEL, .text = text_box(5, &left, "some words in lines of a font"), .want_h = 39, .look = &dgx_ui_look_lines},
        [W_BUTTON]    = {.kind = DGX_UI_BUTTON, .text = text_box(6, &center, "Press"), .want_h = 18, .look = &dgx_ui_look_button},
        [W_INPUT]     = {.kind = DGX_UI_INPUT, .text = text_box(7, &left, "input"), .want_h = 15, .look = &dgx_ui_look_input},
        [W_LIST]      = {.kind = DGX_UI_LIST, .value = &one, .text = text_box(8, &left, "Apple\nPlum"), .min = 1, .max = 2, .want_h = 30, .look = &dgx_ui_look_list},
        [W_DROP]      = {.kind = DGX_UI_DROPDOWN, .value = &one, .text = &boxes[8], .min = 1, .max = 2, .want_h = 16, .look = &dgx_ui_look_dropdown},
        [W_CHECK]     = {.kind = DGX_UI_SWITCH, .value = &one, .text = text_box(9, &left, "check"), .want_h = 15, .look = &dgx_ui_look_checkbox},
        [W_RADIO]     = {.kind = DGX_UI_RADIO, .value = &one, .min = 1, .text = &boxes[9], .want_h = 15, .look = &dgx_ui_look_radio},
    };
    memcpy(all_w, init, sizeof all_w);
    dgx_ui_init16(&ui, nodes, NODES, 24);
    CHECK(dgx_ui_pixels_half(&ui));
    const int root = dgx_ui_add(&ui, -1, &root_w);
    for (int k = 0; k < WIDGETS; ++k) {
        const int in = k == COLUMN1 || k == COLUMN2 ? root : k == W_IN_NINE || k == W_IN_BUTTON ? all_i[W_NINE] : k <= W_IN_BUTTON ? all_i[COLUMN1] : all_i[COLUMN2];
        all_i[k]     = dgx_ui_add(&ui, in, &all_w[k]);
    }
}

#if PANEL_BITS == 16
static int differ(dgx_screen_t *a, dgx_screen_t *b)
{
    int bad = 0;
    for (int y = 0; y < a->height; ++y)
        for (int x = 0; x < a->width; ++x)
            if (get(a, x, y) != get(b, x, y) && !bad++) fprintf(stderr, "  first apart at %d,%d: %x and %x\n", x, y, get(a, x, y), get(b, x, y));
    return bad;
}

/* how many places in the box of a node hold the line of text in two colours of the table, and the last of them */
static int found(dgx_screen_t *scr, const dgx_ui_node_t *n, const char *text, int *at_x, int *at_y)
{
    static map_t m;
    int          count = 0;
    for (int pair = 0; pair < COLORS * COLORS; ++pair) {
        const int ink = pair % COLORS, paper = pair / COLORS;
        if (ink == paper) continue;
        text_map(text, (int)colors[ink], (int)colors[paper], &m);
        const int w = grown(m.w), h = grown(m.h);
        for (int y = n->y; y + h <= n->y + n->h; ++y)
            for (int x = n->x; x + w <= n->x + n->w; ++x) {
                bool same = true;
                for (int k = 0; same && k < w * h; ++k) same = get(scr, x + k % w, y + k / w) == plain(&m, k % w, k / w);
                if (same) ++count, *at_x = x - n->x, *at_y = y - n->y;
            }
    }
    return count;
}
#endif

int main(void)
{
    if (DGX_VSCREEN_SCALE(1.5) == DGX_VSCREEN_SCALE(1)) { /* a DGX of before the scale: the call takes nothing */
        dgx_ui_init16(&ui, nodes, NODES, 24);
        CHECK(!dgx_ui_pixels_half(&ui) && ui.pixel_part == 0);
        printf("test_half.c: this DGX has no scale of 1.5: only that the call says so is checked\n");
        CHECK_DONE();
    }
    make_pictures();
    static map_t m;
    dgx_screen_t *whole = dgx_vscreen_init(PANEL_W, PANEL_H, PANEL_BITS, DgxScreenRGB);

    /* the sizes: of a picture and of a line, with the call and without; false at another point, the tree as it was */
    {
        const dgx_ui_widget_t a = {.kind = DGX_UI_PICTURE, .picture = &pic1, .look = &dgx_ui_look_picture}, b = {.kind = DGX_UI_PICTURE, .picture = &twice4};
        const dgx_ui_widget_t c = {.kind = DGX_UI_LABEL, .text = text_box(0, &left, "text"), .look = &dgx_ui_look_text};
        for (int sixteenths = 16; sixteenths <= 48; ++sixteenths) {
            dgx_ui_init16(&ui, nodes, NODES, sixteenths);
            const bool half = dgx_ui_pixels_half(&ui);
            CHECK(half == (sixteenths == 24) && ui.pixel_part == (half ? 8 : 0) && dgx_ui_unit16(&ui) == sixteenths);
            const int unit = sixteenths / 16;
            CHECK(dgx_ui_picture_span(&ui, &pic1, 12) == (half ? 18 : 12 * unit) && dgx_ui_picture_span(&ui, &pic1, 11) == (half ? 17 : 11 * unit));
            CHECK(dgx_ui_picture_span(&ui, &twice4, 13) == (half ? 39 : 26 * unit) && dgx_ui_picture_scale(&ui, &pic1) == unit);
            root_w = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};
            dgx_ui_add(&ui, -1, &root_w), dgx_ui_add(&ui, 0, &a), dgx_ui_add(&ui, 0, &b), dgx_ui_add(&ui, 0, &c);
            dgx_ui_screen(&ui, PANEL_W, PANEL_H, 0);
            dgx_ui_layout(&ui);
            CHECK(dgx_ui_node(&ui, 1)->h == dgx_ui_picture_span(&ui, &pic1, 11) && dgx_ui_node(&ui, 2)->h == dgx_ui_picture_span(&ui, &twice4, 11));
            CHECK(dgx_ui_node(&ui, 3)->h == boxes[0].lines * (half ? grown(font->y_advance) : font->y_advance * unit));
        }
        /* the call after a layout lays the tree again; dgx_ui_free() keeps it, dgx_ui_init16() does not */
        dgx_ui_init16(&ui, nodes, NODES, 24);
        dgx_ui_add(&ui, -1, &root_w), dgx_ui_add(&ui, 0, &a);
        dgx_ui_screen(&ui, PANEL_W, PANEL_H, 0);
        dgx_ui_layout(&ui);
        CHECK(dgx_ui_node(&ui, 1)->h == 11 && dgx_ui_pixels_half(&ui));
        dgx_ui_layout(&ui);
        CHECK(dgx_ui_node(&ui, 1)->h == 17);
        dgx_ui_free(&ui);
        CHECK(ui.pixel_part == 8);
        dgx_ui_init16(&ui, nodes, NODES, 24);
        CHECK(ui.pixel_part == 0);
    }

    const dgx_ui_widget_t   shown[]   = {{.kind = DGX_UI_PICTURE, .picture = &pic1, .look = &dgx_ui_look_picture},
                                         {.kind = DGX_UI_PICTURE, .picture = &pic1, .look = &dgx_ui_look_indexed},
                                         {.kind = DGX_UI_PICTURE, .picture = &pic4, .look = &dgx_ui_look_indexed},
                                         {.kind = DGX_UI_PICTURE, .picture = &pic8, .look = &dgx_ui_look_indexed},
                                         {.kind = DGX_UI_PICTURE, .picture = &solid8, .look = &dgx_ui_look_indexed}};
    panel_t *panel = panel_make();
#if PANEL_BITS == 16
    /* each picture on a colour and on a drawn background, at an even place and at odd ones, on a screen that is read and
       on a panel that is not */
    for (int k = 0; k < (int)(sizeof shown / sizeof shown[0]); ++k)
        for (int pad = 0; pad < 5; ++pad)
            for (int way = 0; way < 4; ++way) {
                const bool on_ground = way & 1, on_panel = way & 2, bit = shown[k].picture == &pic1;
                const int  i = only(&shown[k], pad);
                dgx_ui_paint_t p = paint_of(on_panel ? &panel->sbus.scr : whole, pad % 2 ? sizeof buffer : 0, on_ground);
                panel_count_from_now(panel);
                dgx_ui_paint(&ui, &p, 0);
                dgx_ui_paint_free(&p);
                const dgx_ui_node_t *n = dgx_ui_node(&ui, i);
                const dgx_image_t   *im = shown[k].picture->image;
                const int            x = n->x + (n->w - grown(im->width)) / 2, y = n->y;
                CHECK(n->h == grown(im->height));
                if (on_panel) {
                    CHECK(on_ground || panel_twice(panel) == 0);
                    for (int at = 0; at < PANEL_W * PANEL_H; ++at) dgx_set_pixel(whole, at % PANEL_W, at / PANEL_W, panel->mem[at / PANEL_W][at % PANEL_W]);
                }
                picture_map(shown[k].picture, 0, 1, on_ground, &m);
                const int bad = on_ground && bit && !on_panel ? apart_mask(whole, &m, (int)colors[1], x, y) : apart(whole, &m, x, y, on_ground);
                if (bad) fprintf(stderr, "picture %d, pad %d, way %d: %d pixels apart\n", k, pad, way, bad);
                CHECK(bad == 0);
            }

    /* a line of text the same ways, at each edge of its field */
    for (int pad = 0; pad < 5; ++pad)
        for (int way = 0; way < 4; ++way)
            for (int side = 0; side < 3; ++side) {
                const bool                 on_ground = way & 1, on_panel = way & 2;
                const dgx_ui_text_style_t  style = {.fonts = crisp, .count = 1, .align = (dgx_font_align_t)side};
                const char *const          text  = "jW0:";
                const dgx_ui_widget_t      w     = {.kind = DGX_UI_LABEL, .text = text_box(0, &style, text), .want_w = 60 + pad, .look = &dgx_ui_look_text};
                const int                  i     = only(&w, pad);
                dgx_ui_paint_t             p     = paint_of(on_panel ? &panel->sbus.scr : whole, pad % 2 ? sizeof buffer : 0, on_ground);
                panel_count_from_now(panel);
                dgx_ui_paint(&ui, &p, 0);
                dgx_ui_paint_free(&p);
                if (on_panel) {
                    CHECK(on_ground || panel_twice(panel) == 0);
                    for (int at = 0; at < PANEL_W * PANEL_H; ++at) dgx_set_pixel(whole, at % PANEL_W, at / PANEL_W, panel->mem[at / PANEL_W][at % PANEL_W]);
                }
                const dgx_ui_node_t *n = dgx_ui_node(&ui, i);
                text_map(text, (int)colors[1], on_ground ? -1 : (int)colors[0], &m);
                const int room = n->w - grown(m.w), x = n->x + (side == DGX_FONT_ALIGN_RIGHT ? room : side == DGX_FONT_ALIGN_CENTER ? room / 2 : 0);
                const int bad = on_ground && !on_panel ? apart_mask(whole, &m, (int)colors[1], x, n->y) : apart(whole, &m, x, n->y, on_ground);
                if (bad) fprintf(stderr, "text, pad %d, way %d, side %d: %d pixels apart\n", pad, way, side, bad);
                CHECK(bad == 0);
                /* beside the letters the field's paper */
                for (int k = 0; k < n->w * grown(m.h); ++k) {
                    const int px = n->x + k % n->w, py = n->y + k / n->w;
                    if (px >= x && px < x + grown(m.w)) continue;
                    CHECK(get(whole, px, py) == (on_ground ? (int)ground(px, py) : (int)colors[0]));
                    if (check_failures) break;
                }
            }

    /* a frame of nine against the same frame at a pixel a point made larger by the rule, the widget in it left out */
    for (int pad = 0; pad < 4; ++pad)
        for (int size = 0; size < 7; ++size) {
            for (int k = 0; k < 9; ++k) nine_pieces[k] = k % 2 ? pic4 : k == 4 ? pic8 : pic1;
            nine_pieces[5] = twice4; /* a piece of two points a pixel */
            /* the last as wide as the screen leaves it, 3 n + 1 pixels at a pad of 1: a width no number of points makes */
            const bool            wide = size == 6;
            dgx_ui_widget_t f = {.kind = DGX_UI_FRAME, .flags = DGX_UI_COLUMN, .pad = 8, .want_w = 60 + size, .want_h = 53 - size, .look = &nine};
            if (wide) f.want_w = (int16_t)((2 * (PANEL_W - 2 * grown(pad)) + 1) / 3);
            const dgx_ui_widget_t inside = {.kind = DGX_UI_BOX, .want_w = 9, .want_h = 7, .look = &dgx_ui_look_frame};
            root_w = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};
            dgx_ui_init(&ui, nodes, NODES, 1);
            dgx_ui_add(&ui, -1, &root_w), dgx_ui_add(&ui, 0, &f);
            dgx_ui_paint_t p = paint_of(whole, sizeof buffer, false);
            dgx_ui_paint(&ui, &p, 0);
            const dgx_ui_node_t *n = dgx_ui_node(&ui, 1);
            m.w = n->w, m.h = n->h;
            CHECK(m.w == f.want_w && m.h == 53 - size);
            for (int k = 0; k < m.w * m.h; ++k) m.at[k] = get(whole, n->x + k % m.w, n->y + k / m.w);
            dgx_ui_paint_free(&p);
            if (wide) f.want_w = 0;
            const int i = only(&f, pad);
            dgx_ui_add(&ui, i, &inside);
            p = paint_of(&panel->sbus.scr, size % 2 || wide ? sizeof buffer : 3 * 64, false);
            panel_count_from_now(panel);
            dgx_ui_paint(&ui, &p, 0);
            dgx_ui_paint_free(&p);
            CHECK(panel_twice(panel) == 0 && panel_written(panel) == PANEL_W * PANEL_H);
            n                      = dgx_ui_node(&ui, i);
            const dgx_ui_node_t *c = dgx_ui_node(&ui, i + 1);
            CHECK(n->w == (wide ? PANEL_W - 2 * grown(pad) : grown(m.w)) && n->h == grown(m.h) && c->w == grown(9));
            int bad = 0;
            for (int y = 0; y < n->h; ++y)
                for (int x = 0; x < n->w; ++x) {
                    const int px = n->x + x, py = n->y + y;
                    if (px >= c->x && py >= c->y && px < c->x + c->w && py < c->y + c->h) continue;
                    if ((int)panel->mem[py][px] != plain(&m, x, y) && !bad++) fprintf(stderr, "  first apart at %d,%d: %x, not %x\n", x, y, panel->mem[py][px], plain(&m, x, y));
                }
            if (bad) fprintf(stderr, "nine, pad %d, size %d: %d pixels apart\n", pad, size, bad);
            CHECK(bad == 0);
        }

    /* the tree of every look: the letters of each where the look puts them, the same whole and in strips from any row, by
       any buffer; on a colour every pixel once */
    dgx_screen_t *strips = dgx_vscreen_init(PANEL_W, PANEL_H, 16, DgxScreenRGB);
    for (int pad = 1; pad < 4; ++pad)
        for (int background = 0; background < 2; ++background) {
            make_all(pad);
            dgx_ui_paint_t p = paint_of(whole, sizeof buffer, background);
            dgx_ui_paint(&ui, &p, 0);
            dgx_ui_paint_free(&p);
            if (!background) {
                static const struct {
                    int         w;
                    const char *text;
                    int         middle; /* its rows in the middle of the widget's */
                } letters[] = {{W_IN_NINE, "in a frame", 0}, {W_IN_BUTTON, "Yes", 0}, {W_CENTER, "center", 0}, {W_RIGHT, "right", 1}, {W_LINES, "some words", 0},
                               {W_BUTTON, "Press", 0}, {W_INPUT, "input", 0}, {W_LIST, "Plum", 0}, {W_DROP, "Apple", 1}, {W_CHECK, "check", 1}, {W_RADIO, "check", 1}};
                for (int k = 0; k < (int)(sizeof letters / sizeof letters[0]); ++k) {
                    const dgx_ui_node_t *n = dgx_ui_node(&ui, all_i[letters[k].w]);
                    int                  x = 0, y = 0;
                    const int            count = found(whole, n, letters[k].text, &x, &y);
                    if (count != 1) fprintf(stderr, "'%s' of widget %d in %dx%d: %d places\n", letters[k].text, letters[k].w, n->w, n->h, count);
                    CHECK(count == 1);
                    if (letters[k].middle) CHECK(y == (n->h - grown(font->y_bottom_max - font->y_offset_lowest)) / 2);
                }
            }
            for (int rows = 1; rows <= 40; rows += rows < 8 ? 1 : 9)
                for (int first = 0; first < 3; ++first) {
                    static const size_t rooms[] = {0, 40, 700, sizeof buffer};
                    p = paint_of(whole, rooms[(rows + first) % 4 ? (rows + first) % 4 : (rows > 3 ? 3 : 0)], background);
                    if (p.buffer_size == 40 || p.buffer_size == 0) p.buffer = p.buffer_size ? buffer : NULL;
                    dgx_screen_t *band = dgx_vscreen_init(PANEL_W, rows, 16, DgxScreenRGB);
                    dgx_fill_rectangle(strips, 0, 0, PANEL_W, PANEL_H, 0);
                    for (int y = -first; y < PANEL_H; y += rows) {
                        dgx_fill_rectangle(band, 0, 0, PANEL_W, rows, 0x5a5a);
                        dgx_ui_paint_area_to(&ui, &p, band, NULL, 0, y, PANEL_W, rows);
                        dgx_vscreen_to_screen(strips, 0, y, band, 0);
                    }
                    dgx_screen_destroy(&band);
                    const bool frame = p.buffer_size >= 700; /* the frame of nine takes a buffer: without one it is its fill */
                    dgx_ui_paint_free(&p);
                    if (!frame) { /* the frame's own pixels put aside */
                        const dgx_ui_node_t *n = dgx_ui_node(&ui, all_i[W_NINE]);
                        for (int k = 0; k < n->w * n->h; ++k) {
                            const int x = n->x + k % n->w, y = n->y + k / n->w;
                            bool      child = false;
                            for (int c = W_IN_NINE; c <= W_IN_BUTTON; ++c) {
                                const dgx_ui_node_t *q = dgx_ui_node(&ui, all_i[c]);
                                child |= x >= q->x && y >= q->y && x < q->x + q->w && y < q->y + q->h;
                            }
                            if (!child) dgx_set_pixel(strips, x, y, (uint32_t)get(whole, x, y));
                        }
                    }
                    const int bad = differ(whole, strips);
                    if (bad) fprintf(stderr, "pad %d, background %d, strips of %d from %d: %d pixels apart\n", pad, background, rows, first, bad);
                    CHECK(bad == 0);
                }
            if (!background) {
                for (int k = 0; k < NODES && dgx_ui_node(&ui, k); ++k) dgx_ui_redraw(&ui, k);
                p = paint_of(&panel->sbus.scr, sizeof buffer, false);
                panel_count_from_now(panel);
                dgx_ui_paint(&ui, &p, 0);
                dgx_ui_paint_free(&p);
                CHECK(panel_twice(panel) == 0 && panel_written(panel) == PANEL_W * PANEL_H);
                int bad = 0;
                for (int k = 0; k < PANEL_W * PANEL_H; ++k) bad += (int)panel->mem[k / PANEL_W][k % PANEL_W] != get(whole, k % PANEL_W, k / PANEL_W);
                CHECK(bad == 0);
            }
        }
    dgx_screen_destroy(&strips);
#endif

    /* no memory at all, or a screen of 18 bits: a picture and a text a pixel a pixel in the middle of their places */
    for (int k = 0; k <= (int)(sizeof shown / sizeof shown[0]); ++k) {
        const bool            text = k == (int)(sizeof shown / sizeof shown[0]);
        const dgx_ui_widget_t w = {.kind = DGX_UI_LABEL, .text = text_box(0, &left, "jW0:"), .want_w = 60, .look = &dgx_ui_look_text};
        if (!text && shown[k].picture->image == &im8) continue; /* its table of 256 colours needs memory too */
        const int      i = only(text ? &w : &shown[k], 1);
        dgx_ui_paint_t p = paint_of(&panel->sbus.scr, 0, false);
        memset(panel->mem, 0, sizeof panel->mem);
        panel_count_from_now(panel);
        refuse = PANEL_BITS == 16;
        dgx_ui_paint(&ui, &p, 0);
        refuse = false;
        dgx_ui_paint_free(&p);
        const dgx_ui_node_t *n = dgx_ui_node(&ui, i);
        if (text) text_map("jW0:", (int)colors[1], (int)colors[0], &m);
        else picture_map(shown[k].picture, 0, 1, false, &m);
        const int x0 = text ? n->x : n->x + (n->w - m.w) / 2, y0 = n->y + ((text ? grown(m.h) : n->h) - m.h) / 2;
        int       bad = 0;
        for (int y = n->y; y < n->y + n->h; ++y)
            for (int x = n->x; x < n->x + n->w; ++x) {
                const bool in   = x >= x0 && y >= y0 && x < x0 + m.w && y < y0 + m.h;
                const int  want = in ? m.at[(y - y0) * m.w + x - x0] : (int)colors[0];
                bad += (int)panel->mem[y][x] != want;
            }
        if (bad) fprintf(stderr, "no memory, %d: %d pixels apart\n", k, bad);
        /* letters at 18 bits are drawn over their field, as DGX draws them there; a picture goes once */
        CHECK(bad == 0 && (PANEL_BITS == 16 || text || panel_twice(panel) == 0));
    }

    /* the tree of every look at 18 bits, or with no memory: drawn, and nothing left as it was */
    make_all(1);
    dgx_ui_paint_t p = paint_of(&panel->sbus.scr, 0, false);
    panel_count_from_now(panel);
    refuse = PANEL_BITS == 16;
    dgx_ui_paint(&ui, &p, 0);
    refuse = false;
    dgx_ui_paint_free(&p);
    CHECK(panel_written(panel) == PANEL_W * PANEL_H);

    dgx_ui_free(&ui);
    dgx_screen_destroy(&whole);
    free(panel);
    CHECK_DONE();
}
