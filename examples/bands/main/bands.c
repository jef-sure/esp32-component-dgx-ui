#include <math.h>

#include "bands.h"      /* made from bands.json: declares the values, the look waves and way_changed() */
#include "bands_look.h" /* made from bands_look.json: bands_look_color_wave */
#include "dgx_draw.h"
#include "dgx_ui_paint.h"

int32_t turn;         /* of the ring, in tenths of a degree */
int32_t moment;       /* of the waves: that it is another one has them drawn */
int32_t by_bands = 1; /* the switch Bands */

enum { COLUMNS = 24 };
static float height[COLUMNS]; /* of each column of the waves, a part of the whole */

/* Everything that moves put where it is at the time t: the ring there and back in 5 s, two waves along the
   columns */
void bands_move(int64_t t_us)
{
    const float s = (float)(t_us % 60000000) / 1e6f, around = 6.2831853f;
    turn          = (int32_t)(1800 + 1700 * sinf(around * s / 5));
    moment        = (int32_t)(t_us / 1000 % 10000);
    for (int k = 0; k < COLUMNS; ++k)
        height[k] = 0.5f + 0.28f * sinf(around * (s / 2 + (float)k / COLUMNS)) + 0.18f * sinf(around * (s / 1.25f - (float)k * 2 / COLUMNS));
}

/* The look of the waves, drawn the plain way: the paper, then the columns over it. By bands nobody sees the paper alone;
   straight on a display behind a bus it is seen, and the waves flicker, so a look for that writes every pixel once.
   Called for each piece the box reaches into: what lies past the piece is cut off by the clip */
static bool waves_draw(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, i);
    const int            x = n->x - paint->ox, y = n->y - paint->oy, gap = dgx_ui_points(ui, 2);
    dgx_fill_rectangle(paint->scr, x, y, n->w, n->h, dgx_ui_color(paint, paint->paper));
    for (int k = 0; k < COLUMNS; ++k) {
        const int left = n->w * k / COLUMNS, right = n->w * (k + 1) / COLUMNS, high = (int)(height[k] * n->h);
        dgx_fill_rectangle(paint->scr, x + left, y + n->h - high, right - left - gap, high, dgx_ui_color(paint, bands_look_color_wave));
    }
    return false;
}

const dgx_ui_look_t waves = {.draw = waves_draw, .fill = DGX_UI_PAPER};

/* The switch Bands: the page is drawn the other way from now on, all of it anew, as each way knows only what it drew
   itself */
void way_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_CHANGED) dgx_ui_redraw(ui, 0);
}
