/*
 * dgx_ui_ring_look.c
 *
 *  The look of a ring scale: the value of the widget's place as an arc of a ring in the middle of its box. The box is
 *  written row by row in runs of one colour, each run cut by the widget's children on that row, so that every pixel of
 *  the box is written once by the ring or by a child. A pixel is classed by its centre less the ring's middle, in
 *  halves of a pixel of the tree's screen and in integers alone: its square distance against the two circles, and in
 *  the ring its turn from the start against the rays of the value and of the bands, compared without division. So a
 *  part under any clip and a strip moved by any whole pixels give the same pixels, and a value reached by steps is the
 *  same picture as that value drawn whole. The rays come from a table of a quarter of a sine, the same on every target.
 *  Along a row on one side of the middle column the turn only grows or only shrinks, so the ring's part of a row is
 *  not classed pixel by pixel: a piece whose first and last pixels lie on the same side of every ray and in the same
 *  band is one class, and any other is halved.
 *  When only the value moved, only the pixels of the arc whose colour changed are written, within the box that holds
 *  the arc between the two values. A mark, the widget's second value, is a dot in a square of its own, cut out of the
 *  rows and drawn after them, the ring's pixels around the dot with it; moved, the square it left with the one it came
 *  to, each pixel of the two once. A program that names it not carries none of it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "dgx_draw.h"
#include "dgx_ui_paint_priv.h"

/* a quarter of a sine, a degree a step, of 32767 */
static const int16_t quarter_sine[91] = {
    0,     572,   1144,  1715,  2286,  2856,  3425,  3993,  4560,  5126,  5690,  6252,  6813,  7371,  7927,  8481,  9032,  9580,  10126,
    10668, 11207, 11743, 12275, 12803, 13328, 13848, 14364, 14876, 15383, 15886, 16383, 16876, 17364, 17846, 18323, 18794, 19260, 19720,
    20173, 20621, 21062, 21497, 21925, 22347, 22762, 23170, 23571, 23964, 24351, 24730, 25101, 25465, 25821, 26169, 26509, 26841, 27165,
    27481, 27788, 28087, 28377, 28659, 28932, 29196, 29451, 29697, 29934, 30162, 30381, 30591, 30791, 30982, 31163, 31335, 31498, 31650,
    31794, 31927, 32051, 32165, 32269, 32364, 32448, 32523, 32587, 32642, 32687, 32722, 32747, 32762, 32767};

enum { DEGREE = 64, QUARTER = 90 * DEGREE, TURN = 360 * DEGREE }; /* angles in 64ths of a degree */
enum { AROUND = 0x100 };                                           /* the class of the paper; the others are colours */
enum { BANDS_READ = 16 };                                          /* bands by place whose rays are made once a call; the rest
                                                                      each time a pixel asks */

/* the sine of an angle in 64ths of a degree, of 32767: a line between two degrees of the table */
static int32_t sine_of(int32_t angle)
{
    angle %= TURN;
    if (angle < 0) angle += TURN;
    const int quarter = angle / QUARTER;
    int32_t   in      = angle % QUARTER;
    if (quarter & 1) in = QUARTER - in; /* the second and the fourth quarters run back */
    const int     degree = in / DEGREE, part = in % DEGREE;
    const int32_t s      = degree >= 90 ? 32767 : quarter_sine[degree] + (quarter_sine[degree + 1] - quarter_sine[degree]) * part / DEGREE;
    return quarter >= 2 ? -s : s;
}

/* a direction's turn clockwise from the top: its quarter, and in it along / of, which grows with the angle and is
   compared by cross multiplication; x right, y up */
typedef struct turn_t {
    int8_t  quarter;
    int32_t along, of;
} turn_t;

static turn_t turn_of(int32_t x, int32_t y)
{
    if (x >= 0 && y > 0) return (turn_t){0, x, x + y};
    if (x > 0 && y <= 0) return (turn_t){1, -y, x - y};
    if (x <= 0 && y < 0) return (turn_t){2, -x, -x - y};
    return (turn_t){3, y, y - x};
}

static bool before(const turn_t *a, const turn_t *b)
{
    return a->quarter != b->quarter ? a->quarter < b->quarter : a->along * b->of < b->along * a->of;
}

/* a turn within the turn clockwise from the start up to a ray, the start's ray in it and the other not: given whether
   it lies at the start's ray or past it, whether before the other, and whether the turn up to the other passes the top */
static bool within_past(bool past_start, bool wraps, bool before_ray)
{
    return wraps ? past_start || before_ray : past_start && before_ray;
}

/* the turn of the ray at an angle, clockwise from the top */
static turn_t ray_at(int32_t angle)
{
    return turn_of(sine_of(angle), sine_of(angle + QUARTER));
}

/* how far a value lights the arc: none, up to a ray, all of the sweep */
enum { NONE, UP_TO, ALL };
typedef struct lit_t {
    uint8_t how;
    bool    wraps; /* the turn from the start to `to` passes the top */
    turn_t  to;
    int32_t angle; /* the ray's, from the start, in 64ths of a degree */
    int     color; /* the arc's colour, by the value shown; by place, -1 */
} lit_t;

typedef struct ring_t {
    dgx_ui_paint_t            *paint;
    dgx_ui_t                  *ui;
    const dgx_ui_node_t       *n;
    const dgx_ui_ring_look_t  *p;
    int                        cx2, cy2;       /* the middle, in halves of a pixel of the tree's screen */
    int32_t                    outer2, inner2; /* the squares of the radii, in halves */
    int32_t                    outer, inner;
    bool                       disc;           /* no inner circle */
    bool                       mirrored;       /* counter-clockwise: the pixels mirrored across the middle */
    bool                       full;           /* a sweep of all the circle */
    int32_t                    start, sweep;   /* in 64ths of a degree, clockwise */
    turn_t                     from, to;       /* the sweep's rays */
    bool                       wraps;          /* the sweep passes the top */
    int                        bands;          /* bands by place read */
    lit_t                      band[BANDS_READ];
    bool                       ring_only;      /* the pixels of the ring alone, the paper left as it is: a spinner turned */
    int                        buttons;        /* 2 with its buttons - and + in the gap of the sweep, else 0 */
    int32_t                    bx2[2], by2[2], br2; /* their middles and their radius, in halves of a pixel */
    int16_t                    bbox[2][4];     /* their squares, x0, y0 and x1, y1 past them, in pixels */
    int                        pressed;        /* the button drawn held, -1 none */
    int16_t                    square[2][4];   /* the mark's, as the buttons': where it is, and where it was when that is
                                                  another place; all 0 none */
    bool                       cut;            /* the rows leave the mark's squares */
    int32_t                    mx2, my2, mr2;  /* the dot's middle and radius, in halves of a pixel; radius 0: no dot */
} ring_t;

/* the value's lighting: within min..max, none at min, all at max */
static lit_t lit_of(const ring_t *r, int32_t value)
{
    const dgx_ui_widget_t *w   = r->n->widget;
    lit_t                  lit = {.how = NONE, .color = -1};
    if (w->max <= w->min || value <= w->min) lit.how = NONE;
    else if (value >= w->max) lit.how = ALL, lit.angle = r->sweep;
    else {
        lit.how   = UP_TO;
        lit.angle = (int32_t)((uint32_t)r->sweep * (uint32_t)(value - w->min) / (uint32_t)(w->max - w->min));
        lit.to    = ray_at(r->start + lit.angle);
        lit.wraps = before(&lit.to, &r->from);
    }
    if (r->p->bands_by != DGX_UI_BANDS_BY_PLACE || !r->p->band_count) {
        lit.color = r->p->fill;
        for (int k = 0; k < r->p->band_count; ++k)
            if (value < r->p->bands[k].below) {
                lit.color = r->p->bands[k].color;
                break;
            }
    }
    return lit;
}

/* the key of a pixel of the ring, its centre dx, dy halves of a pixel from the middle, y down: on which side of each
   ray it lies, and the first band by place that holds it; its class is the key's. Along a piece of a row on one side
   of the middle column the turn only grows or only shrinks, so each side changes once at most, and the band, while
   the side of the start's ray stays: two pixels of a piece of one key hold that class between them. `drawn` is the
   lighting drawn, or in a pass drawn whole `now` again */
enum { PAST_START = 1, BEFORE_END = 2, PAST_END = 4, BEFORE_NOW = 8, BEFORE_DRAWN = 16, BAND_SHIFT = 5 };
static uint32_t key_of(const ring_t *r, int32_t dx, int32_t dy, const lit_t *now, const lit_t *drawn)
{
    const turn_t t          = dx == 0 && dy == 0 ? r->from : turn_of(r->mirrored ? -dx : dx, -dy); /* the middle at the start */
    const bool   past_start = !before(&t, &r->from);
    uint32_t     key        = (past_start ? PAST_START : 0) | (before(&t, &r->to) ? BEFORE_END : 0) | (before(&r->to, &t) ? PAST_END : 0);
    if (now->how == UP_TO && before(&t, &now->to)) key |= BEFORE_NOW;
    if (drawn->how == UP_TO && before(&t, &drawn->to)) key |= BEFORE_DRAWN;
    int k = 0;
    if (now->color < 0)
        for (; k < r->p->band_count; ++k) {
            lit_t        read;
            const lit_t *band = k < r->bands ? &r->band[k] : (read = lit_of(r, r->p->bands[k].below), &read);
            if (band->how == ALL || (band->how == UP_TO && within_past(past_start, band->wraps, before(&t, &band->to)))) break;
        }
    return key | (uint32_t)k << BAND_SHIFT;
}

/* the class of a key, by a lighting whose ray's side is the key's bit `before_lit`: AROUND, or a colour */
static int class_of(const ring_t *r, uint32_t key, const lit_t *lit, uint32_t before_lit)
{
    const bool past_start = key & PAST_START;
    if (!r->sweep) return AROUND; /* no scale */
    if (!r->full && !within_past(past_start, r->wraps, key & BEFORE_END) && (key & (BEFORE_END | PAST_END)))
        return AROUND; /* outside the sweep, and not on its end ray */
    const bool on = lit->how == ALL || (lit->how == UP_TO && within_past(past_start, lit->wraps, key & before_lit));
    if (!on) return r->p->track;
    if (lit->color >= 0) return lit->color;
    const int band = (int)(key >> BAND_SHIFT);
    return band < r->p->band_count ? r->p->bands[band].color : r->p->fill;
}

/* the runs of a row being made: from `start` to `end`, of a class, -1 none or unchanged */
typedef struct run_t {
    int start, end, cls;
} run_t;

static void emit(const ring_t *r, int y, int x0, int x1, int cls);

/* pixels from a to b of one class added to the run, which is laid when the next ones differ; at the row's end a class
   of -1 lays the last */
static void add_run(const ring_t *r, int y, run_t *run, int a, int b, int cls)
{
    if (cls == run->cls && a == run->end) {
        run->end = b;
        return;
    }
    if (run->cls >= 0 && run->end > run->start) emit(r, y, run->start, run->end, run->cls);
    *run = (run_t){a, b, cls};
}

/* the pixels from a to b of a piece of a row on one side of the middle column, of the keys first_key and last_key at its
   ends: of one key, a run of its class, or with `drawn`, of its class where the class changed; else its two halves */
static void piece(const ring_t *r, int y, run_t *run, int32_t dy, int a, int b, uint32_t first_key, uint32_t last_key, const lit_t *now, const lit_t *drawn)
{
    if (first_key == last_key) {
        int cls = class_of(r, first_key, now, BEFORE_NOW);
        if (drawn && class_of(r, first_key, drawn, BEFORE_DRAWN) == cls) cls = -1;
        add_run(r, y, run, a, b, cls);
        return;
    }
    const lit_t   *second    = drawn ? drawn : now;
    const int      half      = a + (b - a) / 2;
    const uint32_t left_end  = half - 1 == a ? first_key : key_of(r, 2 * (half - 1) + 1 - r->cx2, dy, now, second);
    const uint32_t right_end = half == b - 1 ? last_key : key_of(r, 2 * half + 1 - r->cx2, dy, now, second);
    piece(r, y, run, dy, a, half, first_key, left_end, now, drawn);
    piece(r, y, run, dy, half, b, right_end, last_key, now, drawn);
}

/* a run of a row laid: the paper or a colour */
static void lay(const ring_t *r, int y, int x0, int x1, int cls)
{
    dgx_ui_lay_paper(r->paint, cls == AROUND ? r->p->paper : (uint8_t)cls, x0, y, x1 - x0, 1);
}

/* a box of no look: the ring lies under it, and only its children draw themselves */
static bool plain_box(const dgx_ui_node_t *k)
{
    return k->widget->kind == DGX_UI_BOX && !k->widget->look;
}

/* a pixel within a square of a button or of the mark */
static bool within(const int16_t box[4], int x, int y)
{
    return x >= box[0] && x < box[2] && y >= box[1] && y < box[3];
}

enum { COVERS = 12 }; /* the children on one row a run is cut by: past them, the ring draws under them too */

/* the spans on row y, between x0 and x1, of the children from `child` on that draw themselves, a plain box's children in
   its place; count: those found before */
static int covers_of(const ring_t *r, int y, int x0, int x1, int child, int cover[][2], int count)
{
    for (; child >= 0 && count < COVERS; child = dgx_ui_at(r->ui, child)->next) {
        const dgx_ui_node_t *k = dgx_ui_at(r->ui, child);
        if ((k->state.bits & DGX_UI_HIDDEN) || !dgx_ui_look_of(k->widget)) continue; /* covers nothing */
        if (y < k->y || y >= k->y + k->h || k->x >= x1 || k->x + k->w <= x0) continue;
        if (plain_box(k)) count = covers_of(r, y, x0, x1, k->child, cover, count);
        else cover[count][0] = k->x, cover[count][1] = k->x + k->w, ++count;
    }
    return count;
}

/* a run of a row less the children on that row that draw themselves: what lies under such a child is the child's;
   under a box of no look it is the ring's. All of it when the ring is drawn again as its children's paper */
static void emit(const ring_t *r, int y, int x0, int x1, int cls)
{
    int cover[COVERS + 4][2];
    int count = r->paint->under_all ? 0 : covers_of(r, y, x0, x1, r->n->child, cover, 0);
    for (int k = 0; k < r->buttons; ++k) /* the buttons draw their own squares */
        if (y >= r->bbox[k][1] && y < r->bbox[k][3] && r->bbox[k][0] < x1 && r->bbox[k][2] > x0)
            cover[count][0] = r->bbox[k][0], cover[count][1] = r->bbox[k][2], ++count;
    for (int k = 0; r->cut && k < 2; ++k) /* and the mark its */
        if (y >= r->square[k][1] && y < r->square[k][3] && r->square[k][0] < x1 && r->square[k][2] > x0)
            cover[count][0] = r->square[k][0], cover[count][1] = r->square[k][2], ++count;
    for (int a = 1; a < count; ++a) /* from the left */
        for (int b = a; b > 0 && cover[b][0] < cover[b - 1][0]; --b) {
            const int x = cover[b][0], e = cover[b][1];
            cover[b][0] = cover[b - 1][0], cover[b][1] = cover[b - 1][1], cover[b - 1][0] = x, cover[b - 1][1] = e;
        }
    for (int k = 0; k < count && x0 < x1; ++k) {
        if (cover[k][0] > x0) lay(r, y, x0, cover[k][0] < x1 ? cover[k][0] : x1, cls);
        if (cover[k][1] > x0) x0 = cover[k][1];
    }
    if (x0 < x1) lay(r, y, x0, x1, cls);
}

/* the least x whose centre lies within `reach` halves of the middle, and the last; reach < 0: none */
static void span(const ring_t *r, int32_t reach, int *x0, int *x1)
{
    /* |2x + 1 - cx2| <= reach: x from ceil((cx2 - 1 - reach) / 2) to floor((cx2 - 1 + reach) / 2) */
    const int32_t lo = r->cx2 - 1 - reach, hi = r->cx2 - 1 + reach;
    *x0 = lo >= 0 ? (lo + 1) / 2 : -((-lo) / 2);
    *x1 = hi >= 0 ? hi / 2 : -((-hi + 1) / 2);
}

/* the integer square root: the largest m with m * m <= v; v < 0: -1 */
static int32_t root_of(int32_t v)
{
    if (v < 0) return -1;
    uint32_t m = 0;
    for (uint32_t bit = 1u << 15; bit; bit >>= 1)
        if ((m + bit) * (m + bit) <= (uint32_t)v) m += bit;
    return (int32_t)m;
}

/* a row of the box from x0 to x1 (the clip's): its runs, of the classes `now` gives, or, `drawn` given, only the pixels
   of the ring whose class changed. The row is cut into the paper outside the outer circle, the ring, the paper inside
   the inner one, the ring, the paper outside again: the paper's runs laid whole, the ring's parts cut where the middle
   column is, each piece into runs of one class (piece()) */
static void row(const ring_t *r, int y, int x0, int x1, const lit_t *now, const lit_t *drawn)
{
    const int32_t dy    = 2 * y + 1 - r->cy2;
    const int32_t outer = dy > r->outer || dy < -r->outer ? -1 : root_of(r->outer2 - dy * dy);
    const int32_t inner = r->disc || outer < 0 ? -1 : root_of(r->inner2 - dy * dy);
    int           cut[6], kind[5], parts = 0; /* the parts: from cut[k] to cut[k + 1], of kind[k], 1 the ring */
    cut[0] = x0;
    if (outer >= 0) {
        int ox0, ox1;
        span(r, outer, &ox0, &ox1);
        cut[++parts] = ox0, kind[parts - 1] = 0;
        if (inner >= 0) {
            int ix0, ix1;
            span(r, inner, &ix0, &ix1);
            cut[++parts] = ix0, kind[parts - 1] = 1;
            cut[++parts] = ix1 + 1, kind[parts - 1] = 0;
        }
        cut[++parts] = ox1 + 1, kind[parts - 1] = 1;
    }
    cut[++parts] = x1, kind[parts - 1] = 0;
    for (int k = 0; k < parts; ++k) {
        const int a = cut[k] < x0 ? x0 : cut[k] > x1 ? x1 : cut[k], b = cut[k + 1] < x0 ? x0 : cut[k + 1] > x1 ? x1 : cut[k + 1];
        if (b <= a) continue;
        if (!kind[k]) {
            if (!drawn && !r->ring_only) emit(r, y, a, b, AROUND); /* the paper never changes with the value */
            continue;
        }
        /* the part cut where the middle column is: left of it, on it, right of it */
        const lit_t *second    = drawn ? drawn : now;
        run_t        run       = {a, a, -1};
        const int    middle    = r->cx2 >= 1 ? r->cx2 / 2 : -((1 - r->cx2) / 2); /* the least x of dx >= 0 */
        const int    on_middle = r->cx2 & 1;                                       /* a column of dx == 0 */
        const int    ends[4]   = {a, middle < a ? a : middle > b ? b : middle,
                                  middle + on_middle < a ? a : middle + on_middle > b ? b : middle + on_middle, b};
        for (int e = 0; e < 3; ++e)
            if (ends[e + 1] > ends[e])
                piece(r, y, &run, dy, ends[e], ends[e + 1], key_of(r, 2 * ends[e] + 1 - r->cx2, dy, now, second),
                      key_of(r, 2 * (ends[e + 1] - 1) + 1 - r->cx2, dy, now, second), now, drawn);
        add_run(r, y, &run, b, b, -1);
    }
}

/* the rows and columns that hold the arc between two angles from the start, in pixels of the tree's screen */
static void arc_box(const ring_t *r, int32_t a0, int32_t a1, int *x0, int *y0, int *x1, int *y1)
{
    int32_t lo = a0 < a1 ? a0 : a1, hi = a0 < a1 ? a1 : a0;
    int32_t xs[12], ys[12];
    int     count = 0;
    /* the rays' ends on the two circles, and the outer circle's farthest points the arc passes */
    const int32_t radii[2] = {r->outer, r->disc ? 0 : r->inner};
    const int32_t ends[2]  = {lo, hi};
    for (int e = 0; e < 2; ++e)
        for (int k = 0; k < 2; ++k) {
            const int32_t angle = r->start + ends[e];
            xs[count] = radii[k] * sine_of(angle) / 32767, ys[count] = radii[k] * sine_of(angle + QUARTER) / 32767, ++count;
        }
    for (int32_t q = ((r->start + lo) / QUARTER - 1) * QUARTER; q <= r->start + hi && count < 12; q += QUARTER)
        if (q >= r->start + lo) xs[count] = r->outer * sine_of(q) / 32767, ys[count] = r->outer * sine_of(q + QUARTER) / 32767, ++count;
    int32_t minx = xs[0], maxx = xs[0], miny = ys[0], maxy = ys[0];
    for (int k = 1; k < count; ++k) {
        minx = xs[k] < minx ? xs[k] : minx, maxx = xs[k] > maxx ? xs[k] : maxx;
        miny = ys[k] < miny ? ys[k] : miny, maxy = ys[k] > maxy ? ys[k] : maxy;
    }
    if (r->mirrored) {
        const int32_t m = minx;
        minx = -maxx, maxx = -m;
    }
    /* halves of a pixel from the middle, y up, to pixels; a pixel more on each side for the table's error */
    *x0 = (r->cx2 + minx) / 2 - 2, *x1 = (r->cx2 + maxx) / 2 + 3;
    *y0 = (r->cy2 - maxy) / 2 - 2, *y1 = (r->cy2 - miny) / 2 + 3;
}

/* soft edges (dgx_ui_ring_soft): a pixel whose corners and centre are of one class is that class's, laid in runs as
   above, the same pixel as the hard ring's; any other is sampled SUB x SUB times at points of a finer grid and is the
   mean of their colours, channel by channel in the screen's format. A screen whose pixel is not of channels (1 bit,
   a palette) takes the class most samples are of. What lies around the ring, DGX_UI_PAPER over a drawn background, is
   laid under the pixel and read back where the screen can be read; where it cannot, a pixel most of whose samples are
   around is laid as the background, the others mixed of the ring's colours alone. The class at a point dx, dy of
   1 / (2 * scale) of a pixel from the middle, y down: outside the outer circle or inside the inner, the paper. */
enum { SUB = 4 };
struct dgx_ui_ring_soft_t {
    void (*row)(const ring_t *r, int y, int x0, int x1, const lit_t *now, const lit_t *drawn);
    void (*mixed)(const ring_t *r, int x, int y, const int16_t *classes); /* a pixel of an edge, a button's too */
};

static int class_at(const ring_t *r, int32_t dx, int32_t dy, int32_t outer2, int32_t inner2, const lit_t *lit)
{
    const int32_t d2 = dx * dx + dy * dy;
    if (d2 > outer2 || (!r->disc && d2 <= inner2)) return AROUND;
    return class_of(r, key_of(r, dx, dy, lit, lit), lit, BEFORE_NOW);
}

/* the classes of a pixel's samples, its centre cx, cy halves of a pixel from the middle */
static void samples_of(const ring_t *r, int32_t cx, int32_t cy, const lit_t *lit, int16_t *classes)
{
    const int32_t outer = r->outer * SUB, inner = r->disc ? 0 : r->inner * SUB;
    for (int j = 0, k = 0; j < SUB; ++j)
        for (int i = 0; i < SUB; ++i, ++k)
            classes[k] = (int16_t)class_at(r, cx * SUB + 2 * i + 1 - SUB, cy * SUB + 2 * j + 1 - SUB, outer * outer, inner * inner, lit);
}

/* whether a pixel of the tree's screen lies under a child from `child` on that draws itself, a plain box's children in
   its place */
static bool covered(const ring_t *r, int child, int x, int y)
{
    for (; child >= 0; child = dgx_ui_at(r->ui, child)->next) {
        const dgx_ui_node_t *k = dgx_ui_at(r->ui, child);
        if ((k->state.bits & DGX_UI_HIDDEN) || !dgx_ui_look_of(k->widget) || x < k->x || x >= k->x + k->w || y < k->y || y >= k->y + k->h) continue;
        if (!plain_box(k) || covered(r, k->child, x, y)) return true;
    }
    return false;
}

/* whether a pixel of the tree's screen lies under a child of the ring, which draws it; none when the ring is drawn
   again as its children's paper */
static bool under_child(const ring_t *r, int x, int y)
{
    for (int k = 0; k < r->buttons; ++k) /* a button's square is the button's */
        if (within(r->bbox[k], x, y)) return true;
    for (int k = 0; r->cut && k < 2; ++k)
        if (within(r->square[k], x, y)) return true;
    return !r->paint->under_all && covered(r, r->n->child, x, y);
}

/* a colour's channels in the screen's format; false when its pixel is not of channels */
static bool channels_of(uint8_t bits, uint32_t c, uint32_t ch[3])
{
    if (bits == 16) ch[0] = c >> 11 & 31, ch[1] = c >> 5 & 63, ch[2] = c & 31;
    else if (bits == 18 || bits == 24 || bits == 32) ch[0] = c >> 16 & 255, ch[1] = c >> 8 & 255, ch[2] = c & 255;
    else return false;
    return true;
}

/* a pixel of an edge: the mean of its samples' colours, wherever it lies */
static void mixed_at(const ring_t *r, int x, int y, const int16_t *classes)
{
    dgx_ui_paint_t *paint = r->paint;
    dgx_screen_t   *scr   = paint->scr;
    const uint8_t   bits  = scr->color_bits, paper = r->p->paper;
    int             around = 0;
    for (int k = 0; k < SUB * SUB; ++k) around += classes[k] == AROUND;
    uint32_t   ch[3], sum[3] = {0, 0, 0};
    const bool mixes = channels_of(bits, 0, ch);
    uint32_t   around_c = 0;
    bool       with_around = around > 0;
    if (dgx_ui_paper_drawn(paint, paper) && around) {
        if (mixes && dgx_screen_is_readable(scr)) {
            dgx_ui_lay_paper(paint, paper, x, y, 1, 1); /* the background under it, read back and mixed over */
            around_c = dgx_get_pixel(scr, x - paint->ox, y - paint->oy);
        } else if (mixes) {
            if (around * 2 >= SUB * SUB) {
                dgx_ui_lay_paper(paint, paper, x, y, 1, 1); /* the background's, hard */
                return;
            }
            with_around = false; /* the ring's colours alone */
        }
    } else if (around) around_c = dgx_ui_color(paint, paper == DGX_UI_PAPER ? paint->paper : paper);
    if (!mixes) {
        int count[SUB * SUB] = {0}, most = 0; /* the class most samples are of */
        for (int k = 0; k < SUB * SUB; ++k)
            for (int m = 0; m <= k; ++m)
                if (classes[m] == classes[k]) {
                    if (++count[m] > count[most]) most = m;
                    break;
                }
        const int cls = classes[most];
        if (cls == AROUND) dgx_ui_lay_paper(paint, paper, x, y, 1, 1);
#if DGX_UI_HATCHES
        else dgx_ui_fill(paint, x, y, 1, 1, dgx_ui_color(paint, cls)); /* a hatch by the pixel's parity */
#else
        else dgx_set_pixel(scr, x - paint->ox, y - paint->oy, dgx_ui_color(paint, cls));
#endif
        return;
    }
    int n = 0, last = -1; /* the class ch is of: most samples are of the one before */
    for (int k = 0; k < SUB * SUB; ++k) {
        if (classes[k] == AROUND && !with_around) continue;
        if (classes[k] != last) last = classes[k], channels_of(bits, last == AROUND ? around_c : dgx_ui_color(paint, last), ch);
        sum[0] += ch[0], sum[1] += ch[1], sum[2] += ch[2], ++n;
    }
    for (int c = 0; c < 3; ++c) ch[c] = (sum[c] + (uint32_t)n / 2) / (uint32_t)n;
    const uint32_t color = bits == 16 ? ch[0] << 11 | ch[1] << 5 | ch[2]
                         : bits == 18 ? (ch[0] & 0xfcu) << 16 | (ch[1] & 0xfcu) << 8 | (ch[2] & 0xfcu)
                                      : ch[0] << 16 | ch[1] << 8 | ch[2];
    dgx_set_pixel(scr, x - paint->ox, y - paint->oy, color);
}

/* a pixel of an edge of the ring: the mean of its samples' colours, but under a child or a button */
static void put_mixed(const ring_t *r, int x, int y, const int16_t *classes)
{
    if (!under_child(r, x, y)) mixed_at(r, x, y, classes);
}

/* a row being drawn soft: what its pieces share */
typedef struct soft_row_t {
    const ring_t *r;
    const lit_t  *now, *drawn;
    int           y;
    int32_t       dy;
    int           in0, in1;         /* the pixels from in0 to in1 lie within the outer circle whole, */
    int           hollow0, hollow1; /* and all but those from hollow0 to hollow1 outside the inner one */
    run_t         run;
} soft_row_t;

/* a pixel by its own corners and centre: one by the middle column, or one a ray passes */
static void soft_pixel(soft_row_t *s, int x)
{
    const ring_t *r       = s->r;
    const int32_t cx      = 2 * x + 1 - r->cx2;
    const lit_t  *lits[2] = {s->now, s->drawn};
    int           cls[2]  = {-1, -1};
    int16_t       classes[2][SUB * SUB];
    for (int l = 0; l < (s->drawn ? 2 : 1); ++l) {
        const int c = class_at(r, cx, s->dy, r->outer2, r->inner2, lits[l]);
        bool      pure = true;
        for (int corner = 0; corner < 4 && pure; ++corner)
            pure = class_at(r, cx + (corner & 1 ? 1 : -1), s->dy + (corner & 2 ? 1 : -1), r->outer2, r->inner2, lits[l]) == c;
        if (pure) cls[l] = c;
        else samples_of(r, cx, s->dy, lits[l], classes[l]);
    }
    if (cls[0] >= 0) {
        add_run(r, s->y, &s->run, x, x + 1, s->drawn && cls[1] == cls[0] ? -1 : cls[0]);
        return;
    }
    add_run(r, s->y, &s->run, x, x + 1, -1);
    if (!s->drawn || cls[1] >= 0 || memcmp(classes[0], classes[1], sizeof classes[0])) put_mixed(r, x, s->y, classes[0]); /* else unchanged */
}

/* a point of a pixel of the ring's width, between the circles: as class_at() has them */
static bool between(const ring_t *r, int32_t dx, int32_t dy, int32_t outer2, int32_t inner2)
{
    const int32_t d2 = dx * dx + dy * dy;
    return d2 <= outer2 && (r->disc || d2 > inner2);
}

/* the pixels from a to b that no ray passes: between the circles all of one class, so a pixel asks the circles alone,
   and one well between them nothing */
static void soft_one(soft_row_t *s, int a, int b, uint32_t key)
{
    const ring_t *r   = s->r;
    const int     cls = class_of(r, key, s->now, BEFORE_NOW);
    if (s->drawn && class_of(r, key, s->drawn, BEFORE_DRAWN) == cls) {
        add_run(r, s->y, &s->run, a, b, -1);
        return;
    }
    if (cls == AROUND) {
        add_run(r, s->y, &s->run, a, b, AROUND);
        return;
    }
    const int32_t dy = s->dy, outer = r->outer * SUB, inner = r->disc ? 0 : r->inner * SUB;
    for (int x = a; x < b; ++x) {
        if (x >= s->in0 && x <= s->in1 && (x < s->hollow0 || x > s->hollow1)) {
            int end = s->in1 + 1; /* as far as the ring goes on whole */
            if (x < s->hollow0 && s->hollow0 < end) end = s->hollow0;
            if (end > b) end = b;
            add_run(r, s->y, &s->run, x, end, cls);
            x = end - 1;
            continue;
        }
        const int32_t dx = 2 * x + 1 - r->cx2;
        int           in = between(r, dx, dy, r->outer2, r->inner2);
        for (int corner = 0; corner < 4; ++corner) in += between(r, dx + (corner & 1 ? 1 : -1), dy + (corner & 2 ? 1 : -1), r->outer2, r->inner2);
        if (in == 0 || in == 5) {
            add_run(r, s->y, &s->run, x, x + 1, in ? cls : s->drawn ? -1 : AROUND);
            continue;
        }
        int16_t classes[SUB * SUB];
        bool    any = !s->drawn; /* a sample of the ring: without one the value changed nothing here */
        for (int j = 0, k = 0; j < SUB; ++j)
            for (int i = 0; i < SUB; ++i, ++k) {
                const bool ring = between(r, dx * SUB + 2 * i + 1 - SUB, dy * SUB + 2 * j + 1 - SUB, outer * outer, inner * inner);
                classes[k] = (int16_t)(ring ? cls : AROUND), any |= ring;
            }
        add_run(r, s->y, &s->run, x, x + 1, -1);
        if (any) put_mixed(r, x, s->y, classes);
    }
}

/* the keys of the two corners of the row at the left edge of pixel x */
typedef struct edge_t {
    uint32_t above, below;
} edge_t;
static edge_t edge_of(const soft_row_t *s, int x)
{
    const lit_t  *second = s->drawn ? s->drawn : s->now;
    const int32_t dx     = 2 * x - s->r->cx2;
    return (edge_t){key_of(s->r, dx, s->dy - 1, s->now, second), key_of(s->r, dx, s->dy + 1, s->now, second)};
}

/* the pixels from a to b on one side of the middle column, by the keys at its two edges: on one side of it what lies
   between two rays is a wedge, so a rectangle whose four corners are of one key is of that key everywhere; any other
   is halved, down to a pixel */
static void soft_piece(soft_row_t *s, int a, int b, edge_t left, edge_t right)
{
    if (left.above == left.below && left.above == right.above && left.above == right.below) soft_one(s, a, b, left.above);
    else if (b - a == 1) soft_pixel(s, a);
    else {
        const int    half   = a + (b - a) / 2;
        const edge_t middle = edge_of(s, half);
        soft_piece(s, a, half, left, middle);
        soft_piece(s, half, b, middle, right);
    }
}

/* the pixels from a to b of the ring's width: left of the middle column, by it, right of it */
static void soft_part(soft_row_t *s, int a, int b)
{
    int m0, m1;
    span(s->r, 1, &m0, &m1);
    const int left = DGX_MIN(b, m0), right = DGX_MAX(a, m1 + 1);
    if (a < left) soft_piece(s, a, left, edge_of(s, a), edge_of(s, left));
    for (int x = DGX_MAX(a, m0); x < b && x <= m1; ++x) soft_pixel(s, x);
    if (right < b) soft_piece(s, right, b, edge_of(s, right), edge_of(s, b));
}

/* a row of the box from x0 to x1, soft: the paper well outside the outer circle and well inside the inner laid in
   runs, what lies between by pieces */
static void soft_row(const ring_t *r, int y, int x0, int x1, const lit_t *now, const lit_t *drawn)
{
    const int32_t dy    = 2 * y + 1 - r->cy2, far = (dy < 0 ? -dy : dy) + 1, near = far > 2 ? far - 2 : 0;
    const int32_t reach = r->outer + 3, hollow = r->disc ? -1 : r->inner - 3; /* a pixel and a half past the circles */
    const int     paper = drawn || r->ring_only ? -1 : AROUND;                /* the paper never changes with the value */
    int           ax0 = x1, ax1 = x1 - 1, ix0 = x1, ix1 = x1 - 1;
    if (dy <= reach && dy >= -reach) span(r, root_of(reach * reach - dy * dy), &ax0, &ax1);
    if (hollow > 0 && dy <= hollow && dy >= -hollow) span(r, root_of(hollow * hollow - dy * dy), &ix0, &ix1);
    soft_row_t s = {.r = r, .now = now, .drawn = drawn, .y = y, .dy = dy, .run = {x0, x0, -1}};
    span(r, root_of(r->outer2 - far * far) - 1, &s.in0, &s.in1);                          /* by a pixel's farthest corner */
    span(r, r->disc ? -1 : root_of(r->inner2 - near * near) + 1, &s.hollow0, &s.hollow1); /* and by its nearest */
    if (ix0 > ax1) ix0 = ax1 + 1, ix1 = ax1; /* no paper inside on this row */
    const int cut[6] = {x0, ax0, ix0, ix1 + 1, ax1 + 1, x1}; /* the paper, the ring, the paper, the ring, the paper */
    for (int k = 0, a = x0; k < 5; ++k) {
        const int b = DGX_MIN(DGX_MAX(cut[k + 1], a), x1);
        if (a < b && k & 1) soft_part(&s, a, b);
        else if (a < b) add_run(r, y, &s.run, a, b, paper);
        a = b;
    }
    add_run(r, y, &s.run, x1, x1, -1);
}

const dgx_ui_ring_soft_t dgx_ui_ring_soft = {.row = soft_row, .mixed = mixed_at};

/* the ring of the box laid: in its middle, as large as its lesser side, `width` points wide, its sweep from `start`
   over `sweep` degrees clockwise, a counter-clockwise one mirrored; in halves of a pixel. This and rows_of() are put
   into each of the two draws: a program of one of them carries no call */
__attribute__((always_inline)) static inline void ring_laid(ring_t *r, int width, int32_t start, int32_t sweep)
{
    const dgx_ui_node_t *n    = r->n;
    const int            side = n->w < n->h ? n->w : n->h;
    r->cx2 = 2 * n->x + n->w, r->cy2 = 2 * n->y + n->h;
    r->outer = side, r->inner = side - dgx_ui_points(r->ui, 2 * width);
    r->disc  = r->inner <= 0;
    r->outer2 = r->outer * r->outer, r->inner2 = r->disc ? 0 : r->inner * r->inner;
    if (sweep < 0) r->mirrored = true, start = -start, sweep = -sweep;
    if (sweep > 360) sweep = 360;
    r->start = start * DEGREE, r->sweep = sweep * DEGREE, r->full = sweep == 360;
    r->from = ray_at(r->start), r->to = ray_at(r->start + r->sweep), r->wraps = before(&r->to, &r->from);
}

/* a length in halves of a pixel to pixels: the first pixel whose edge is at or after it, the first wholly past it */
static int pixel_from(int32_t halves)
{
    return halves >= 0 ? halves / 2 : -((1 - halves) / 2);
}
static int pixel_past(int32_t halves)
{
    return halves >= 0 ? (halves + 1) / 2 : -((-halves) / 2);
}

/* its buttons - and + in the gap of the sweep, by the start and by the end: round, within the outer circle, as large
   as the gap lets them be and at most a fifth of the circle's width; none for a gap under 40 degrees */
static void buttons_laid(ring_t *r)
{
    const dgx_ui_ring_look_t *p     = r->p;
    const int32_t             sweep = p->sweep < -360 ? -360 : p->sweep > 360 ? 360 : p->sweep;
    const int32_t             gap   = 360 - (sweep < 0 ? -sweep : sweep), turn = sweep < 0 ? -1 : 1;
    if (!p->buttons || gap < 40) return;
    int32_t radius = r->outer / 5, middle = r->outer - radius - 2; /* their radius, the circle of their middles */
    const int32_t fits = (int32_t)((int64_t)middle * sine_of((gap / 4 - 3) * DEGREE) / 32767); /* clear of the ends */
    if (radius > fits) radius = fits, middle = r->outer - radius - 2;
    if (radius < 6) return;
    const int32_t angles[2] = {p->start - turn * gap / 4, p->start + sweep + turn * gap / 4};
    for (int k = 0; k < 2; ++k) {
        const int32_t a = angles[k] * DEGREE;
        r->bx2[k] = r->cx2 + (int32_t)((int64_t)middle * sine_of(a) / 32767);
        r->by2[k] = r->cy2 - (int32_t)((int64_t)middle * sine_of(a + QUARTER) / 32767);
        r->bbox[k][0] = (int16_t)pixel_from(r->bx2[k] - radius - 1), r->bbox[k][1] = (int16_t)pixel_from(r->by2[k] - radius - 1);
        r->bbox[k][2] = (int16_t)pixel_past(r->bx2[k] + radius + 1), r->bbox[k][3] = (int16_t)pixel_past(r->by2[k] + radius + 1);
    }
    r->br2 = radius, r->buttons = 2;
}

/* the class of a point of button k, x and y from its middle in halves of a pixel times SUB: its sign, its face, or
   the paper around it */
static int button_class(const ring_t *r, int k, int32_t x, int32_t y, int face, int sign)
{
    const int32_t radius = r->br2 * SUB, length = radius * 11 / 20, thick = radius / 9 > SUB ? radius / 9 : SUB;
    if (x * x + y * y > radius * radius) return AROUND;
    const int32_t ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    return (ay <= thick && ax <= length) || (k == 1 && ax <= thick && ay <= length) ? sign : face;
}

/* the classes of the samples of a pixel of button k: the face `track` and the sign `fill`, the other way round on the
   one the finger holds; hard edges, its centre's. Whether they are one */
static bool button_samples(const ring_t *r, int k, int x, int y, int16_t *classes)
{
    const int     face = k == r->pressed ? r->p->fill : r->p->track, sign = k == r->pressed ? r->p->track : r->p->fill;
    const int32_t dx = (2 * x + 1 - r->bx2[k]) * SUB, dy = (2 * y + 1 - r->by2[k]) * SUB;
    bool          one = true;
    for (int j = 0, s = 0; j < SUB; ++j)
        for (int i = 0; i < SUB; ++i, ++s) {
            classes[s] = r->p->soft ? (int16_t)button_class(r, k, dx + 2 * i + 1 - SUB, dy + 2 * j + 1 - SUB, face, sign)
                                    : (int16_t)button_class(r, k, dx, dy, face, sign);
            one = one && classes[s] == classes[0];
        }
    return one;
}

/* the class of a pixel of button k that no edge of it comes near; -1: its samples tell. A coordinate's least and
   greatest distance from the middle, over the samples and a little more */
static int button_plain(const ring_t *r, int k, int x, int y)
{
    const int32_t radius = r->br2 * SUB, length = radius * 11 / 20, thick = radius / 9 > SUB ? radius / 9 : SUB;
    const int32_t dx = (2 * x + 1 - r->bx2[k]) * SUB, dy = (2 * y + 1 - r->by2[k]) * SUB;
    const int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    const int32_t x_far = ax + SUB, y_far = ay + SUB, x_near = ax > SUB ? ax - SUB : 0, y_near = ay > SUB ? ay - SUB : 0;
    if (x_near * x_near + y_near * y_near > radius * radius) return AROUND;
    if (x_far * x_far + y_far * y_far > radius * radius) return -1;
    if ((y_near > thick || x_near > length) && (k == 0 || x_near > thick || y_near > length)) return k == r->pressed ? r->p->fill : r->p->track;
    if ((y_far <= thick && x_far <= length) || (k == 1 && x_far <= thick && y_far <= length)) return k == r->pressed ? r->p->track : r->p->fill;
    return -1;
}

/* the pixels from x0 to x1 of a row of button k's square, less those in the square `but`; NULL: all */
static void button_row(const ring_t *r, int k, int y, int x0, int x1, const int16_t *but)
{
    int16_t classes[SUB * SUB];
    int     from = x0, cls = -1; /* a run waits from `from`, of cls */
    for (int x = x0; x < x1; ++x) {
        const bool left = but && within(but, x, y);
        int        c    = left ? -1 : button_plain(r, k, x, y);
        const bool edge = !left && c < 0 && !button_samples(r, k, x, y, classes);
        if (!left && c < 0 && !edge) c = classes[0];
        if (c != cls) {
            if (cls >= 0) lay(r, y, from, x, cls);
            from = x, cls = c;
        }
        if (edge) r->p->soft->mixed(r, x, y, classes);
    }
    if (cls >= 0 && from < x1) lay(r, y, from, x1, cls);
}

/* a square within the clip and the box: its columns and rows, x0, y0 and x1, y1 past them */
static void seen_of(const ring_t *r, const int16_t square[4], int seen[4])
{
    const dgx_ui_node_t *n = r->n;
    int                  cx, cy, cw, ch;
    dgx_screen_clip_get(r->paint->scr, &cx, &cy, &cw, &ch);
    cx += r->paint->ox, cy += r->paint->oy;
    seen[0] = DGX_MAX(DGX_MAX(square[0], cx), n->x), seen[2] = DGX_MIN(DGX_MIN(square[2], cx + cw), n->x + n->w);
    seen[1] = DGX_MAX(DGX_MAX(square[1], cy), n->y), seen[3] = DGX_MIN(DGX_MIN(square[3], cy + ch), n->y + n->h);
}

/* the buttons, each its square within the clip and the box, every pixel once, less the mark's square */
static void buttons_drawn(const ring_t *r)
{
    for (int k = 0; k < r->buttons; ++k) {
        int seen[4];
        seen_of(r, r->bbox[k], seen);
        for (int y = seen[1]; y < seen[3]; ++y)
            button_row(r, k, y, seen[0], seen[2], r->square[0]);
    }
}

/* ---- the dot of a mark, reached by dgx_ui_ring_mark alone ---- */

/* the mark at a place of its range (dgx_ui_mark_of()): its dot in the middle of the ring's width, one wider than the
   ring with its edge on the outer circle; its square given. A place of 0: no dot, and the square left empty */
static void dot_laid(ring_t *r, int place, int16_t square[4])
{
    r->mr2 = 0;
    if (!place) return;
    const int32_t inner = r->disc ? 0 : r->inner, half = (r->outer - inner) / 4, least = dgx_ui_points(r->ui, 4);
    int32_t       radius = r->p->mark_size ? dgx_ui_points(r->ui, r->p->mark_size) : half > least ? half : least; /* in halves, as many as its width in pixels */
    if (radius > r->outer) radius = r->outer;
    const int32_t middle = DGX_MIN((r->outer + inner) / 2, r->outer - radius);
    const int32_t angle  = r->start + (int32_t)((int64_t)r->sweep * (place - 1) / (DGX_UI_MARK_END - 1));
    const int32_t x = (int32_t)((int64_t)middle * sine_of(angle) / 32767), y = (int32_t)((int64_t)middle * sine_of(angle + QUARTER) / 32767);
    r->mx2 = r->cx2 + (r->mirrored ? -x : x), r->my2 = r->cy2 - y, r->mr2 = radius;
    square[0] = (int16_t)pixel_from(r->mx2 - radius), square[1] = (int16_t)pixel_from(r->my2 - radius);
    square[2] = (int16_t)pixel_past(r->mx2 + radius), square[3] = (int16_t)pixel_past(r->my2 + radius);
}

/* the ring's own pixels from x0 to x1 of row y of a square of the mark: the rows', and the buttons' */
static void around_mark(const ring_t *r, int y, int x0, int x1, const lit_t *now)
{
    if (x0 >= x1) return;
    if (r->p->soft) r->p->soft->row(r, y, x0, x1, now, NULL);
    else row(r, y, x0, x1, now, NULL);
    for (int k = 0; k < r->buttons; ++k)
        if (y >= r->bbox[k][1] && y < r->bbox[k][3]) button_row(r, k, y, DGX_MAX(x0, r->bbox[k][0]), DGX_MIN(x1, r->bbox[k][2]), NULL);
}

/* a pixel the dot covers a part of: the ring's samples, and a button's, with the dot's over them */
static void mark_edge(const ring_t *r, int x, int y, const lit_t *now)
{
    int16_t       classes[SUB * SUB], button[SUB * SUB];
    const int32_t dx = (2 * x + 1 - r->mx2) * SUB, dy = (2 * y + 1 - r->my2) * SUB, radius = r->mr2 * SUB;
    samples_of(r, 2 * x + 1 - r->cx2, 2 * y + 1 - r->cy2, now, classes);
    for (int k = 0; k < r->buttons; ++k)
        if (within(r->bbox[k], x, y)) {
            button_samples(r, k, x, y, button);
            for (int s = 0; s < SUB * SUB; ++s)
                if (button[s] != AROUND) classes[s] = button[s];
        }
    for (int j = 0, s = 0; j < SUB; ++j)
        for (int i = 0; i < SUB; ++i, ++s) {
            const int32_t sx = dx + 2 * i + 1 - SUB, sy = dy + 2 * j + 1 - SUB;
            if (sx * sx + sy * sy <= radius * radius) classes[s] = r->p->mark;
        }
    r->p->soft->mixed(r, x, y, classes);
}

/* the mark's squares within the clip and the box, every pixel of the two once: the dot, and the ring around it */
static void mark_drawn(const ring_t *r, const lit_t *now)
{
    const int32_t full = r->mr2 > 2 ? (r->mr2 - 2) * (r->mr2 - 2) : -1, none = (r->mr2 + 2) * (r->mr2 + 2); /* a pixel's corner is not two halves away */
    for (int k = 0; k < 2; ++k) {
        int seen[4];
        seen_of(r, r->square[k], seen);
        for (int y = seen[1]; y < seen[3]; ++y) {
            int from = seen[0]; /* the ring's pixels wait from here on */
            for (int x = seen[0]; x < seen[2]; ++x) {
                const bool    drawn = k && within(r->square[0], x, y); /* with the first square */
                const int32_t dx = 2 * x + 1 - r->mx2, dy = 2 * y + 1 - r->my2, far = dx * dx + dy * dy;
                const bool    dot = r->mr2 && (r->p->soft ? far < none : far <= r->mr2 * r->mr2);
                if (!drawn && !dot) continue;
                around_mark(r, y, from, x, now), from = x + 1;
                if (drawn || (!r->paint->under_all && covered(r, r->n->child, x, y))) continue; /* a button does not cover it */
                if (!r->p->soft || far <= full) lay(r, y, x, x + 1, r->p->mark);
                else mark_edge(r, x, y, now);
            }
            around_mark(r, y, from, seen[2], now);
        }
    }
}

/* the squares of the mark where it is, and where it was drawn when that is another place */
static void mark_laid(ring_t *r, int mark, int marked)
{
    if (marked != mark) dot_laid(r, marked, r->square[1]);
    dot_laid(r, mark, r->square[0]);
    r->cut = true;
}

struct dgx_ui_ring_dot_t {
    void (*laid)(ring_t *r, int mark, int marked);
    void (*drawn)(const ring_t *r, const lit_t *now);
};
static const struct dgx_ui_ring_dot_t ring_dot = {.laid = mark_laid, .drawn = mark_drawn};
const dgx_ui_mark_look_t dgx_ui_ring_mark = {.of = dgx_ui_mark_of, .dot = &ring_dot};

/* the button a point of the tree's screen lies on, the finger's slop around it; -1 none */
static int button_at(const ring_t *r, int x, int y, int32_t slop)
{
    for (int k = 0; k < r->buttons; ++k) {
        const int32_t dx = 2 * x + 1 - r->bx2[k], dy = 2 * y + 1 - r->by2[k], reach = r->br2 + slop;
        if (dx * dx + dy * dy <= reach * reach) return k;
    }
    return -1;
}

/* the rows from y0 to y1 of the columns x0 to x1, each within the clip and the box: soft or hard */
__attribute__((always_inline)) static inline void rows_of(const ring_t *r, int x0, int y0, int x1, int y1, const lit_t *now, const lit_t *drawn)
{
    const dgx_ui_node_t *n = r->n;
    int                  cx, cy, cw, ch;
    dgx_screen_clip_get(r->paint->scr, &cx, &cy, &cw, &ch);
    cx += r->paint->ox, cy += r->paint->oy;
    x0 = x0 > cx ? x0 : cx, y0 = y0 > cy ? y0 : cy, x1 = x1 < cx + cw ? x1 : cx + cw, y1 = y1 < cy + ch ? y1 : cy + ch;
    x0 = x0 > n->x ? x0 : n->x, y0 = y0 > n->y ? y0 : n->y;
    x1 = x1 < n->x + n->w ? x1 : n->x + n->w, y1 = y1 < n->y + n->h ? y1 : n->y + n->h;
    for (int y = y0; y < y1 && x0 < x1; ++y) {
        if (r->p->soft) r->p->soft->row(r, y, x0, x1, now, drawn);
        else row(r, y, x0, x1, now, drawn);
    }
}

bool dgx_ui_draw_ring(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    const dgx_ui_node_t      *n = dgx_ui_node(ui, i);
    const dgx_ui_ring_look_t *p = look->params;
    static atomic_bool        told; /* once for the program, every tree and task */
    dgx_ui_tell_no_place(i, n->widget, "a ring scale", &told);
    if (n->w <= 0 || n->h <= 0) return false;
    paint->under_kit = &dgx_ui_under_kit; /* its children: a box of no look shows the ring */
    ring_t r = {.paint = paint, .ui = ui, .n = n, .p = p};
    ring_laid(&r, p->width, p->start, p->sweep);
    if (p->bands_by == DGX_UI_BANDS_BY_PLACE)
        for (; r.bands < p->band_count && r.bands < BANDS_READ; ++r.bands) r.band[r.bands] = lit_of(&r, p->bands[r.bands].below);
    const lit_t now = lit_of(&r, dgx_ui_value_of(n));
    /* the rows and columns to go through: the clip's, and when only the value moved, the arc's between the two */
    int        x0 = n->x, y0 = n->y, x1 = n->x + n->w, y1 = n->y + n->h;
    const int  bits = dgx_ui_bits_shown(ui, n), marked = n->state_drawn.mark;
    const bool moved = !paint->whole && bits == n->state_drawn.bits;
    lit_t      drawn = now;
    if (moved) {
        drawn = lit_of(&r, n->state_drawn.value);
        if (drawn.color == now.color)
            arc_box(&r, drawn.how == NONE ? 0 : drawn.angle, now.how == NONE ? 0 : now.angle, &x0, &y0, &x1, &y1);
    }
    buttons_laid(&r);
    r.pressed = bits & DGX_UI_PRESSED ? button_at(&r, ui->press_x, ui->press_y, 0) : -1; /* the one the finger went down on */
    const dgx_ui_mark_t            *own  = n->widget->flags & DGX_UI_MARKED ? n->widget->own : NULL;
    const struct dgx_ui_ring_dot_t *dot  = own && own->look ? own->look->dot : NULL;
    const int                       mark = dot ? dgx_ui_mark_now(n) : 0;
    if (dot) dot->laid(&r, mark, moved ? marked : mark);
    if (moved && paint->strips && paint->strips->only && !paint->composing) { /* told, not drawn: the arc's, the mark's */
        paint->strips->only(paint, dgx_ui_rect(x0, y0, x1 - x0, y1 - y0));
        for (int k = 0; dot && marked != mark && k < 2; ++k)
            paint->strips->only(paint, dgx_ui_rect(r.square[k][0], r.square[k][1], r.square[k][2] - r.square[k][0], r.square[k][3] - r.square[k][1]));
        return false;
    }
    rows_of(&r, x0, y0, x1, y1, &now, moved ? &drawn : NULL);
    if (!moved) buttons_drawn(&r);
    if (!dot) return false;
    r.cut = false;
    /* the mark, unless it stands where it stood and the arc did not move under it */
    if (!moved || marked != mark || (x0 < r.square[0][2] && x1 > r.square[0][0] && y0 < r.square[0][3] && y1 > r.square[0][1]))
        dot->drawn(&r, &now);
    return false;
}

static const dgx_ui_ring_look_t ring_default = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 3, .start = -135, .sweep = 270,
                                                .bands_by = DGX_UI_BANDS_BY_PLACE, .mark = 1};
/* ---- the shape of a ring: the room inside its inner circle, the whole disc of a disc ---- */

/* the half of the circle's chord across the farthest of two lines from its middle, a and b in halves of a pixel from
   it; -1 when that line does not cross it */
static int32_t half_chord(int32_t radius, int32_t a, int32_t b)
{
    const int32_t far = (a < 0 ? -a : a) > (b < 0 ? -b : b) ? (a < 0 ? -a : a) : (b < 0 ? -b : b);
    return far >= radius ? -1 : root_of(radius * radius - far * far);
}

/* a pixel's edge in halves to a pixel: the first within the span from lo, the first past it from hi */
static int first_within(int32_t lo2)
{
    return lo2 >= 0 ? (lo2 + 1) / 2 : -((-lo2) / 2);
}
static int first_past(int32_t hi2)
{
    return hi2 >= 0 ? hi2 / 2 : -((1 - hi2) / 2);
}

/* the room of a ring `width` points wide in the box of node i, as dgx_ui_shape_t::box answers, above the row `floor` */
static bool circle_room(const dgx_ui_t *ui, int i, int width, int floor, int *y0, int *y1, int *x0, int *x1)
{
    const dgx_ui_node_t *n    = dgx_ui_node(ui, i);
    const int32_t        side = n->w < n->h ? n->w : n->h, inner = side - dgx_ui_points(ui, 2 * width);
    const int32_t        radius = inner > 0 ? inner : side, cx2 = 2 * n->x + n->w, cy2 = 2 * n->y + n->h; /* in halves */
    if (radius <= 0) return false;
    const bool ask_y = *y0 == DGX_UI_SHAPE_ASK, ask_x = *x0 == DGX_UI_SHAPE_ASK;
    if (ask_y && ask_x) {
        *x0 = first_within(cx2 - radius), *x1 = first_past(cx2 + radius), *y0 = first_within(cy2 - radius), *y1 = first_past(cy2 + radius);
        if (*y1 > floor) *y1 = floor;
        return *y1 > *y0;
    }
    if (!ask_y) { /* across the rows: where the room begins and ends, or whether the columns given lie within it */
        if (*y1 > floor) return false;
        const int32_t half = half_chord(radius, 2 * *y0 - cy2, 2 * *y1 - cy2);
        if (half < 0) return false;
        const int from = first_within(cx2 - half), to = first_past(cx2 + half);
        if (!ask_x) return *x0 >= from && *x1 <= to;
        *x0 = from, *x1 = to;
        return to > from;
    }
    const int32_t half = half_chord(radius, 2 * *x0 - cx2, 2 * *x1 - cx2); /* down the columns: the rows they lie within */
    if (half < 0) return false;
    *y0 = first_within(cy2 - half), *y1 = first_past(cy2 + half);
    if (*y1 > floor) *y1 = floor;
    return *y1 > *y0;
}

static bool ring_room(const dgx_ui_look_t *look, const dgx_ui_t *ui, int i, int *y0, int *y1, int *x0, int *x1)
{
    const dgx_ui_ring_look_t *p = look->params;
    ring_t                    r = {.ui = (dgx_ui_t *)ui, .n = dgx_ui_node(ui, i), .p = p};
    int                       floor = INT16_MAX; /* above its buttons */
    if (p->buttons) {
        ring_laid(&r, p->width, p->start, p->sweep);
        buttons_laid(&r);
        for (int k = 0; k < r.buttons; ++k)
            if (r.bbox[k][1] < floor) floor = r.bbox[k][1];
    }
    return circle_room(ui, i, p->width, floor, y0, y1, x0, x1);
}

const dgx_ui_shape_t dgx_ui_shape_ring = {.box = ring_room, .lay = dgx_ui_shape_lay};
const dgx_ui_shape_t dgx_ui_shape_ring_dial = {.box = ring_room, .lay = dgx_ui_shape_lay};

/* ---- a dial: a ring scale the finger and the keys work ---- */

bool dgx_ui_draw_ring_dial(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    return dgx_ui_draw_ring(look, paint, ui, i, now_ms);
}

/* the dial laid as it is drawn, its buttons too */
static void dial_laid(const dgx_ui_t *ui, int i, ring_t *r)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, i);
    *r                     = (ring_t){.ui = (dgx_ui_t *)ui, .n = n, .p = n->widget->look->params};
    ring_laid(r, r->p->width, r->p->start, r->p->sweep);
    buttons_laid(r);
}

/* the turn of a point of the tree's screen round the dial's middle, in degrees from the start of the sweep the way the
   sweep goes, 0 to 360; *span: the sweep's degrees */
static float dial_turned(const dgx_ui_t *ui, int i, int x, int y, float *span)
{
    const dgx_ui_node_t      *n     = dgx_ui_node(ui, i);
    const dgx_ui_ring_look_t *p     = n->widget->look->params;
    const float               dx    = (float)(2 * (x - n->x) + 1 - n->w), dy = (float)(2 * (y - n->y) + 1 - n->h);
    const float               angle = atan2f(dx, -dy) * 57.2957795f; /* clockwise from the top */
    const int                 sweep = p->sweep < -360 ? -360 : p->sweep > 360 ? 360 : p->sweep;
    *span                           = (float)(sweep < 0 ? -sweep : sweep);
    float turned                    = fmodf(sweep < 0 ? (float)p->start - angle : angle - (float)p->start, 360.0f);
    return turned < 0 ? turned + 360.0f : turned;
}

/* where a point of the tree's screen lies on the dial, a finger's slop around in millimetres: 0 its -, 1 its + (2 mm
   around), 2 its ring (3 mm inside it and all of the box outside it, along the sweep and 3 mm past its ends); -1 its
   middle, or the gap of the sweep, where nothing is set */
static int dial_zone(const dgx_ui_t *ui, int i, int x, int y)
{
    ring_t r;
    dial_laid(ui, i, &r);
    const int button = button_at(&r, x, y, 2 * dgx_ui_mm(ui, 2));
    if (button >= 0) return button;
    const int32_t slop = 2 * dgx_ui_mm(ui, 3), dx = 2 * x + 1 - r.cx2, dy = 2 * y + 1 - r.cy2, near = r.disc ? 0 : r.inner - slop;
    if (near > 0 && dx * dx + dy * dy < near * near) return -1;
    float       span;
    const float turned = dial_turned(ui, i, x, y, &span);
    const float past   = (float)slop * 57.2957795f / (float)(r.outer + r.inner > 0 ? (r.outer + r.inner) / 2 : 1); /* 3 mm on the ring's middle */
    return turned <= span + past || turned >= 360.0f - past ? 2 : -1;
}

/* the value at the angle of a point of the tree's screen: within the sweep by the angle, in the gap the nearer end;
   on the widget's step from min */
static int dial_value(const dgx_ui_t *ui, int i, int x, int y)
{
    const dgx_ui_widget_t *w = dgx_ui_node(ui, i)->widget;
    float                  span;
    float                  turned = dial_turned(ui, i, x, y, &span);
    if (span <= 0 || w->max <= w->min) return w->min;
    if (turned > span) turned = turned - span < 360.0f - turned ? span : 0.0f;
    int value = w->min + (int)lroundf(turned / span * (float)(w->max - w->min));
    if (w->step > 1) value = w->min + (value - w->min + w->step / 2) / w->step * w->step;
    return value;
}

/* a step of the value: by the widget's step, 1 when it has none */
static void dial_step(dgx_ui_t *ui, int i, int way)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, i);
    dgx_ui_set_value_as_user(ui, i, dgx_ui_value_of(n) + way * (n->widget->step > 0 ? n->widget->step : 1));
}

static void dial_down(dgx_ui_t *ui, int i, int x, int y)
{
    const dgx_ui_node_t *n    = dgx_ui_node(ui, i);
    const int            zone = dial_zone(ui, i, n->x + x, n->y + y);
    if (zone == 2) dgx_ui_set_value_as_user(ui, i, dial_value(ui, i, n->x + x, n->y + y));
    else if (zone >= 0) dial_step(ui, i, zone ? 1 : -1);
}

/* a finger that went down on the ring drags the value, and so does one that went down in the middle once it comes to
   the ring; one on a button keeps its click */
static bool dial_move(dgx_ui_t *ui, int i, int x, int y)
{
    const dgx_ui_node_t *n     = dgx_ui_node(ui, i);
    const int            began = dial_zone(ui, i, ui->press_x, ui->press_y);
    if (began == 0 || began == 1) return false;
    if (began < 0 && !dgx_ui_dragging(ui) && dial_zone(ui, i, n->x + x, n->y + y) != 2) return false;
    dgx_ui_set_value_as_user(ui, i, dial_value(ui, i, n->x + x, n->y + y));
    return true;
}

/* held: a button steps again; the ring, or the middle, does not */
static bool dial_held(dgx_ui_t *ui, int i)
{
    const int zone = dial_zone(ui, i, ui->press_x, ui->press_y);
    if (zone != 0 && zone != 1) return false;
    dial_step(ui, i, zone ? 1 : -1);
    return true;
}

static bool dial_key(dgx_ui_t *ui, int i, int key)
{
    if (key != DGX_UI_KEY_MORE && key != DGX_UI_KEY_LESS) return false;
    dial_step(ui, i, key == DGX_UI_KEY_MORE ? 1 : -1);
    return true;
}

const dgx_ui_behavior_t dgx_ui_ring_dial_behavior = {.flags = DGX_UI_BEHAVIOR_FOCUS, .down = dial_down, .move = dial_move, .key = dial_key, .held = dial_held};

static const dgx_ui_ring_look_t dial_default = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 8, .start = -135, .sweep = 270,
                                                .bands_by = DGX_UI_BANDS_BY_PLACE, .buttons = true, .mark = 1};
const dgx_ui_look_t             dgx_ui_look_ring_dial = {.draw = dgx_ui_draw_ring_dial, .params = &dial_default, .fill = DGX_UI_PAPER,
                                                    .behavior = &dgx_ui_ring_dial_behavior, .shape = &dgx_ui_shape_ring_dial};


const dgx_ui_look_t             dgx_ui_look_ring = {.draw = dgx_ui_draw_ring, .params = &ring_default, .fill = DGX_UI_PAPER, .shape = &dgx_ui_shape_ring};

/* ---- a spinner: an arc of the ring that turns by itself ---- */

/* where the pixels of an arc that turned on by `turned` changed: the rectangle its tail went over and the one its head
   did, or one that holds both when they meet, so that no pixel is in two; their count */
static int ends_of(const ring_t *r, int32_t turned, int32_t arc, dgx_ui_rect_t at[2])
{
    int x0[2], y0[2], x1[2], y1[2];
    arc_box(r, -turned, 0, &x0[0], &y0[0], &x1[0], &y1[0]);
    arc_box(r, arc - turned, arc, &x0[1], &y0[1], &x1[1], &y1[1]);
    const bool meet = x0[0] < x1[1] && x0[1] < x1[0] && y0[0] < y1[1] && y0[1] < y1[0];
    if (meet) {
        x0[0] = DGX_MIN(x0[0], x0[1]), y0[0] = DGX_MIN(y0[0], y0[1]);
        x1[0] = DGX_MAX(x1[0], x1[1]), y1[0] = DGX_MAX(y1[0], y1[1]);
    }
    for (int k = 0; k < 2; ++k) at[k] = dgx_ui_rect(x0[k], y0[k], x1[k] - x0[k], y1[k] - y0[k]);
    return meet ? 1 : 2;
}

bool dgx_ui_draw_spinner(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    const dgx_ui_node_t         *n = dgx_ui_node(ui, i);
    const dgx_ui_spinner_look_t *p = look->params;
    if (n->w <= 0 || n->h <= 0) return false;
    paint->under_kit = &dgx_ui_under_kit;
    /* the place of the arc: a step of the turn by the time, the same in every part and every tree drawn at that time */
    const uint32_t steps   = p->steps ? p->steps : 1;
    const uint32_t step_ms = p->turn_ms / steps ? p->turn_ms / steps : 1;
    const uint32_t step    = now_ms / step_ms % steps;
    const bool     turning = !(dgx_ui_bits_shown(ui, n) & DGX_UI_DISABLED);
    /* the ring as a ring scale sees it: all of the circle from the arc's start, lit as far as the arc */
    const dgx_ui_ring_look_t as_ring = {.fill = p->fill, .track = p->track, .paper = p->paper, .width = p->width, .sweep = 360, .soft = p->soft};
    ring_t                   r       = {.paint = paint, .ui = ui, .n = n, .p = &as_ring};
    ring_laid(&r, p->width, (int32_t)(step * 360 / steps), 360);
    const int32_t arc = p->arc < 1 ? 1 : p->arc > 359 ? 359 : p->arc;
    lit_t         now = {.how = turning ? UP_TO : NONE, .color = p->fill};
    if (turning) now.angle = arc * DEGREE, now.to = ray_at(r.start + now.angle), now.wraps = before(&now.to, &r.from);
    /* only the time moved: the pixels of the ring alone, the paper and the children as they are, and of the ring only
       where the arc's ends went since the step last drawn, kept in the place of a mark, which a spinner has not */
    const bool    keeps = !(n->widget->flags & DGX_UI_MARKED);
    const int     last  = keeps ? n->state_drawn.mark - 1 : -1;
    dgx_ui_rect_t at[2] = {dgx_ui_rect(n->x, n->y, n->w, n->h)};
    int           count = 1;
    r.ring_only = !paint->whole && !(n->marks & (DGX_UI_MARK_CHANGED | DGX_UI_MARK_FIT)) && dgx_ui_bits_shown(ui, n) == n->state_drawn.bits;
    if (r.ring_only && turning && last >= 0) {
        const int32_t turned = r.start - (int32_t)((uint32_t)last * 360 / steps) * DEGREE;
        if (turned) count = ends_of(&r, turned < 0 ? turned + 360 * DEGREE : turned, now.angle, at);
        else at[0] = dgx_ui_rect(n->x, n->y, 0, 0); /* within the step */
        if (paint->strips && paint->strips->only && !paint->composing) /* told, not drawn */
            for (int k = 0; k < count; ++k) paint->strips->only(paint, at[k]);
    }
    for (int k = 0; k < count; ++k) rows_of(&r, at[k].x, at[k].y, at[k].x + at[k].w, at[k].y + at[k].h, &now, NULL);
    if (keeps && !paint->composing && paint->part + 1 >= paint->parts) dgx_ui_at(ui, i)->state_drawn.mark = (uint16_t)(step + 1);
    if (!turning) return false;
    dgx_ui_wake_in(paint, step_ms - now_ms % step_ms); /* the next step */
    return true;
}

static const dgx_ui_spinner_look_t spinner_default = {.fill = 3, .track = 2, .paper = DGX_UI_PAPER, .width = 3, .arc = 90, .steps = 24, .turn_ms = 1200};
static bool spinner_room(const dgx_ui_look_t *look, const dgx_ui_t *ui, int i, int *y0, int *y1, int *x0, int *x1)
{
    return circle_room(ui, i, ((const dgx_ui_spinner_look_t *)look->params)->width, INT16_MAX, y0, y1, x0, x1);
}

const dgx_ui_shape_t dgx_ui_shape_spinner = {.box = spinner_room, .lay = dgx_ui_shape_lay};

const dgx_ui_look_t                 dgx_ui_look_spinner = {.draw = dgx_ui_draw_spinner, .params = &spinner_default, .fill = DGX_UI_PAPER, .shape = &dgx_ui_shape_spinner};
