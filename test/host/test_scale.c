/*
 * A tree whose point is a fraction of pixels, dgx_ui_init16(): so many points are their sixteenths rounded half away
 * from zero, every count at every fraction from 1 to 5 pixels; sizes, places from either edge, pads and gaps in points
 * grow by the fraction, each rounded; a picture and a bitmap font of points by the whole part, handwriting by the
 * fraction; dgx_ui_init()'s unit is sixteen times its sixteenths; the bounds of both. Each against a plain writing of
 * the rule.
 */
#include <math.h>
#include <string.h>
#include "check.h"
#include "dgx_ui.h"
#include "dgx_ui_text.h"

enum { NODES = 16 };
static dgx_ui_node_t nodes[NODES];
static dgx_ui_t      ui;

/* the pixels of so many points, as the rule says it */
static int plain_points(int points, int sixteenths)
{
    return (int)round(points * sixteenths / 16.0);
}

/* a root and its children laid on a screen of width x height, a point so many sixteenths of a pixel */
static void lay_out(const dgx_ui_widget_t *root, const dgx_ui_widget_t *const *children, int count, int width, int height, int sixteenths)
{
    dgx_ui_init16(&ui, nodes, NODES, sixteenths);
    dgx_ui_screen(&ui, width, height, 0);
    const int at = dgx_ui_add(&ui, -1, root);
    for (int k = 0; k < count; ++k) dgx_ui_add(&ui, at, children[k]);
    dgx_ui_layout(&ui);
}

static const dgx_ui_node_t *node(int i)
{
    return dgx_ui_node(&ui, i);
}

int main(void)
{
    /* every count of points at every fraction from 1 to 5 pixels a point */
    for (int sixteenths = 16; sixteenths <= 80; ++sixteenths) {
        dgx_ui_init16(&ui, nodes, NODES, sixteenths);
        CHECK(dgx_ui_unit16(&ui) == sixteenths && ui.unit == sixteenths / 16);
        for (int points = -300; points <= 300; ++points)
            if (dgx_ui_points(&ui, points) != plain_points(points, sixteenths)) {
                fprintf(stderr, "  %d points at %d sixteenths: %d\n", points, sixteenths, dgx_ui_points(&ui, points));
                CHECK(false);
            }
    }
    CHECK(dgx_ui_points(NULL, 7) == 7 && dgx_ui_points(NULL, -7) == -7 && dgx_ui_unit16(NULL) == 16);

    /* the bounds: below a pixel a pixel, at most 255 pixels; dgx_ui_init()'s unit, sixteen times */
    dgx_ui_init16(&ui, nodes, NODES, 0);
    CHECK(dgx_ui_unit16(&ui) == 16 && ui.unit == 1);
    dgx_ui_init16(&ui, nodes, NODES, 5000);
    CHECK(dgx_ui_unit16(&ui) == 4080 && ui.unit == 255);
    for (int unit = -1; unit <= 300; ++unit) {
        dgx_ui_init(&ui, nodes, NODES, unit);
        const int whole = unit < 1 ? 1 : unit > 255 ? 255 : unit;
        CHECK(ui.unit == whole && dgx_ui_unit16(&ui) == 16 * whole);
    }

    /* a column of points at 1.3125 pixels a point: the pad, the gap, each height and width, the places */
    {
        const dgx_ui_widget_t  column = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 4, .gap = 2};
        const dgx_ui_widget_t  tall   = {.kind = DGX_UI_BOX, .want_h = 40};
        const dgx_ui_widget_t  narrow = {.kind = DGX_UI_BOX, .want_w = 80, .want_h = 24};
        const dgx_ui_widget_t *two[]  = {&tall, &narrow};
        lay_out(&column, two, 2, 420, 315, 21);
        const int pad = plain_points(4, 21), gap = plain_points(2, 21);
        CHECK(pad == 5 && gap == 3 && plain_points(40, 21) == 53 && plain_points(24, 21) == 32 && plain_points(80, 21) == 105);
        CHECK(node(1)->x == pad && node(1)->y == pad && node(1)->w == 420 - 2 * pad && node(1)->h == 53);
        CHECK(node(2)->x == pad && node(2)->y == pad + 53 + gap && node(2)->w == 105 && node(2)->h == 32);
    }

    /* places in a box of neither: from the near edge and, negative, from the far edge, at 2.5 pixels a point */
    {
        const dgx_ui_widget_t  box     = {.kind = DGX_UI_BOX};
        const dgx_ui_widget_t  near    = {.kind = DGX_UI_BOX, .at_x = 3, .at_y = 5, .want_w = 10, .want_h = 10};
        const dgx_ui_widget_t  far     = {.kind = DGX_UI_BOX, .at_x = -3, .at_y = -5, .want_w = 9, .want_h = 7};
        const dgx_ui_widget_t *both[]  = {&near, &far};
        lay_out(&box, both, 2, 800, 480, 40);
        CHECK(node(1)->x == 8 && node(1)->y == 13 && node(1)->w == 25 && node(1)->h == 25);
        const int w = plain_points(9, 40), h = plain_points(7, 40);
        CHECK(w == 23 && h == 18 && node(2)->w == w && node(2)->h == h);
        CHECK(node(2)->x == 800 - w - 8 && node(2)->y == 480 - h - 13);
    }

    /* a picture of points grows by the whole part of a point; one of pixels stays */
    {
        dgx_ui_picture_t picture = {.width = 4, .height = 4, .scale = 1};
        dgx_ui_init16(&ui, nodes, NODES, 40);
        CHECK(dgx_ui_picture_scale(&ui, &picture) == 2);
        picture.scale = 3;
        CHECK(dgx_ui_picture_scale(&ui, &picture) == 6);
        picture.scale = 0;
        CHECK(dgx_ui_picture_scale(&ui, &picture) == 1);
        dgx_ui_init16(&ui, nodes, NODES, 21);
        picture.scale = 1;
        CHECK(dgx_ui_picture_scale(&ui, &picture) == 1);
    }

    /* a line: a bitmap font of points by the whole part, one of pixels its own, handwriting by the fraction */
    {
        const dgx_font_t            bitmap = {.f_type = DGX_FONT_BITMAP_LINES, .y_advance = 12};
        const dgx_font_t            hand   = {.f_type = DGX_FONT_HW};
        const dgx_ui_font_variant_t points = {.font = &bitmap, .points = true}, pixels = {.font = &bitmap};
        const dgx_ui_font_variant_t written = {.font = &hand, .height = 10};
        dgx_ui_init16(&ui, nodes, NODES, 40);
        CHECK(dgx_ui_variant_line(&ui, &points) == 24 && dgx_ui_variant_line(&ui, &pixels) == 12 && dgx_ui_variant_line(&ui, &written) == 25);
        dgx_ui_init16(&ui, nodes, NODES, 21);
        CHECK(dgx_ui_variant_line(&ui, &points) == 12 && dgx_ui_variant_line(&ui, &pixels) == 12 && dgx_ui_variant_line(&ui, &written) == 13);
    }
    CHECK_DONE();
}
