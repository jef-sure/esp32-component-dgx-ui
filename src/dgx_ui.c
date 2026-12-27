/*
 * dgx_ui.c
 *
 *  The core of dgx-ui: the tree in the program's array and in blocks, links as in the DOM, the layout in rows and
 *  columns, the state of the widgets, the pointer, the keys and the focus. It draws nothing and calls no function of
 *  DGX. The pointer, the keys and the focus are those of DGX-GE's widgets, told by number and kept apart from what
 *  the program sets: on_event() hears what the user did only.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <stdlib.h>
#include <string.h>

#include "dgx_ui_priv.h"
#include "dgx_ui_text.h"
#include "esp_log.h"

static const char *TAG = "dgx_ui";


/* ---- the slots ---- */

const dgx_ui_node_t *dgx_ui_node(const dgx_ui_t *ui, int i)
{
    if (i < 0 || i >= ui->count) return NULL;
    if (i < ui->first_size) return &ui->first[i];
    const int b = (i - ui->first_size) / DGX_UI_BLOCK;
    return b < ui->block_count ? &ui->blocks[b][(i - ui->first_size) % DGX_UI_BLOCK] : NULL;
}

dgx_ui_node_t *dgx_ui_at(const dgx_ui_t *ui, int i)
{
    if (i < ui->first_size) return &ui->first[i];
    const unsigned k = (unsigned)(i - ui->first_size);
    return &ui->blocks[k / DGX_UI_BLOCK][k % DGX_UI_BLOCK];
}

void dgx_ui_touched(dgx_ui_t *ui, int i)
{
    for (int p = dgx_ui_at(ui, i)->parent; p >= 0; p = dgx_ui_at(ui, p)->parent) dgx_ui_at(ui, p)->marks |= DGX_UI_MARK_BELOW;
}

/* drawn by a look: its own, else its kind's, as the painter has it (dgx_ui_look_of()) */
static bool drawn(const dgx_ui_widget_t *w)
{
    return w->look || w->kind == DGX_UI_BOX || w->kind == DGX_UI_FRAME || w->kind == DGX_UI_LABEL;
}

/* a child of p moved, came or went: the nearest widget from p up that a look draws fills around its children, as one
   drawn by none fills nothing */
static void around(dgx_ui_t *ui, int p)
{
    while (p >= 0 && !drawn(dgx_ui_at(ui, p)->widget)) p = dgx_ui_at(ui, p)->parent;
    if (p < 0) return;
    dgx_ui_at(ui, p)->marks |= DGX_UI_MARK_AROUND;
    dgx_ui_touched(ui, p);
}

/* a node that holds a widget: not a free slot */
static dgx_ui_node_t *live(const dgx_ui_t *ui, int i)
{
    dgx_ui_node_t *n = dgx_ui_node_rw(ui, i);
    return n && n->widget ? n : NULL;
}

const dgx_ui_widget_t *dgx_ui_widget(const dgx_ui_t *ui, int i)
{
    const dgx_ui_node_t *n = dgx_ui_node(ui, i);
    return n ? n->widget : NULL;
}

/* the node of a number known to be in the tree */
#define NODE(ui, i) dgx_ui_at((ui), (i)) /* a number known to hold one */

void dgx_ui_init16(dgx_ui_t *ui, dgx_ui_node_t *first, int first_size, int sixteenths)
{
    memset(ui, 0, sizeof(*ui));
    ui->first      = first;
    ui->first_size = (int16_t)(first && first_size > 0 ? (first_size > 32767 ? 32767 : first_size) : 0);
    const int held = sixteenths < 16 ? 16 : sixteenths > 4080 ? 4080 : sixteenths;
    ui->unit       = (uint8_t)(held >> 4);
    ui->unit_part  = (uint8_t)(held & 15);
    ui->focus = ui->pressed = -1;
    ui->repeat_key   = -1;
    ui->needs_layout = true;
    ui->shown_told   = true; /* home is shown; a popup is told SHOWN when it comes */
}

int dgx_ui_points(const dgx_ui_t *ui, int points)
{
    const int32_t sixteenths = (int32_t)points * dgx_ui_unit16(ui);
    return sixteenths >= 0 ? (int)((sixteenths + 8) >> 4) : -(int)((8 - sixteenths) >> 4);
}

void dgx_ui_init(dgx_ui_t *ui, dgx_ui_node_t *first, int first_size, int unit)
{
    dgx_ui_init16(ui, first, first_size, (unit < 1 ? 1 : unit > 255 ? 255 : unit) * 16);
}

/* the freeing of a tree that lies in a chain of popups, named by dgx_ui_popup_open(): a program that opens no popup
   carries none of it. A hook, shared by the trees of every task (DGX_UI_HOOK) */
static void (*_Atomic popup_freeing)(dgx_ui_t *ui, void (*wipe)(dgx_ui_t *ui));

/* the place of home's pages, named by dgx_ui_page_place(): a program that names none carries none of it, but these
   calls. `what`: a widget about to be removed (true: the place goes with it), or one of the moments below; shared as
   the one above */
enum { PLACE_LAID = -1, PLACE_FINGER = -2, PLACE_TOLD = -3, PLACE_OPENED = -4, PLACE_LOWEST = -5 };
static int (*_Atomic place_hook)(dgx_ui_t *ui, int what);

/* the blocks given back, the tree made anew */
static void wipe(dgx_ui_t *ui)
{
    for (int b = 0; b < ui->block_count; ++b) free(ui->blocks[b]);
    free(ui->blocks);
    const uint8_t pixel_part = ui->pixel_part;
    dgx_ui_init16(ui, ui->first, ui->first_size, dgx_ui_unit16(ui));
    ui->pixel_part = pixel_part;
}

void dgx_ui_free(dgx_ui_t *ui)
{
    void (*freeing)(dgx_ui_t *, void (*)(dgx_ui_t *)) = DGX_UI_HOOK(popup_freeing);
    if (freeing && (ui->under || ui->popup)) freeing(ui, wipe); /* open as a popup, or with popups over it */
    else wipe(ui);
}

/* a slot for a new widget: a free one, else the next, in a new block when the last is full; -1 no memory */
static int new_slot(dgx_ui_t *ui)
{
    for (int i = 0; i < ui->count; ++i)
        if (!NODE(ui, i)->widget) return i;
    if (ui->count == 32767) return -1;
    const int i = ui->count;
    if (i >= ui->first_size && (i - ui->first_size) / DGX_UI_BLOCK >= ui->block_count) {
        dgx_ui_node_t **blocks = realloc(ui->blocks, (size_t)(ui->block_count + 1) * sizeof *blocks);
        if (!blocks) return -1;
        ui->blocks = blocks;
        if (!(blocks[ui->block_count] = calloc(DGX_UI_BLOCK, sizeof(dgx_ui_node_t)))) return -1;
        ++ui->block_count;
    }
    ++ui->count;
    return i;
}

int dgx_ui_insert(dgx_ui_t *ui, int parent, int before, const dgx_ui_widget_t *w)
{
    if (!w) return -1;
    const bool root = !live(ui, 0) || ui->count == 0;
    if (!root && !live(ui, parent)) return -1;
    if (root) parent = -1;
    const int i = root ? (ui->count ? 0 : new_slot(ui)) : new_slot(ui);
    if (i < 0) {
        ESP_LOGE(TAG, "no memory for a block of %d widgets", DGX_UI_BLOCK);
        return -1;
    }
    dgx_ui_node_t *n = NODE(ui, i);
    memset(n, 0, sizeof(*n));
    n->widget          = w;
    n->parent          = (int16_t)parent;
    n->child = n->next = -1;
    n->marks           = DGX_UI_MARK_WHOLE | DGX_UI_MARK_FIT;
    n->state.bits = (uint8_t)(w->state.bits & ~(DGX_UI_FOCUSED | DGX_UI_PRESSED));
    n->state_drawn.bits  = n->state.bits;
    n->state_drawn.value = dgx_ui_shown(n); /* its value is in its place; drawn whole anyway */
    if (parent >= 0) {
        /* linked before `before` among the parent's children, or as the last */
        dgx_ui_node_t *p  = NODE(ui, parent);
        int16_t       *at = &p->child;
        while (*at >= 0 && *at != before) at = &NODE(ui, *at)->next;
        n->next = *at;
        *at     = (int16_t)i; /* drawn when laid: place() marks it and those above it */
    }
    ui->needs_layout = true;
    return i;
}

int dgx_ui_add(dgx_ui_t *ui, int parent, const dgx_ui_widget_t *w)
{
    return dgx_ui_insert(ui, parent, -1, w);
}

/* whether i is a or under it */
static bool within(const dgx_ui_t *ui, int i, int a)
{
    for (; i >= 0; i = NODE(ui, i)->parent)
        if (i == a) return true;
    return false;
}

static void free_subtree(dgx_ui_t *ui, int i)
{
    dgx_ui_node_t *n = NODE(ui, i);
    for (int c = n->child; c >= 0;) {
        const int next = NODE(ui, c)->next;
        free_subtree(ui, c);
        c = next;
    }
    memset(n, 0, sizeof(*n)); /* widget NULL: a free slot */
    n->parent = n->child = n->next = -1;
}

void dgx_ui_remove(dgx_ui_t *ui, int i)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n) return;
    if (ui->focus >= 0 && within(ui, ui->focus, i)) ui->focus = -1;
    if (ui->pressed >= 0 && within(ui, ui->pressed, i)) ui->pressed = -1;
    const bool place_gone = DGX_UI_HOOK_CALL(place_hook, 0, ui, i); /* home's pages lose their place */
    if (n->parent >= 0) {
        dgx_ui_node_t *p = NODE(ui, n->parent);
        around(ui, n->parent); /* the place it leaves, filled around the children that stay */
        int16_t *at = &p->child;
        while (*at != i) at = &NODE(ui, *at)->next;
        *at = n->next;
    }
    free_subtree(ui, i);
    while (ui->count > 0 && !NODE(ui, ui->count - 1)->widget) --ui->count;
    if (ui->ticks) DGX_UI_HOOK_CALL(dgx_ui_tick_prune, (void)0, ui); /* the ticks of what was removed let go */
    ui->needs_layout = true;
    if (place_gone) DGX_UI_HOOK(place_hook)(ui, PLACE_TOLD); /* the pages on the screen, the chain told: last */
}

/* the next widget of the tree after i in its order (parents before children), -1 at the end; below: stays under it */
static int preorder_next(const dgx_ui_t *ui, int i, int below)
{
    const dgx_ui_node_t *n = NODE(ui, i);
    if (n->child >= 0) return n->child;
    for (; i >= 0 && i != below; i = NODE(ui, i)->parent) {
        const int next = NODE(ui, i)->next;
        if (next >= 0) return next;
    }
    return -1;
}

int dgx_ui_find(const dgx_ui_t *ui, int parent, int tag)
{
    const int from = parent < 0 ? 0 : parent;
    if (!live(ui, from)) return -1;
    for (int i = parent < 0 ? 0 : preorder_next(ui, from, from); i >= 0; i = preorder_next(ui, i, from))
        if (NODE(ui, i)->widget->tag == tag) return i;
    return -1;
}

/* ---- the layout ---- */

void dgx_ui_set_root(dgx_ui_t *ui, int x, int y, int w, int h)
{
    ui->root_given   = true;
    ui->root_rect    = dgx_ui_rect(x, y, w, h);
    ui->needs_layout = true;
}

void dgx_ui_relayout(dgx_ui_t *ui)
{
    ui->needs_layout = true;
}

void dgx_ui_screen(dgx_ui_t *ui, int width, int height, int turn)
{
    if (width == ui->screen_w && height == ui->screen_h && (uint8_t)turn == ui->screen_turn) return;
    ui->screen_w = (int16_t)width, ui->screen_h = (int16_t)height, ui->screen_turn = (uint8_t)turn;
    ui->turned = ui->needs_layout = true;
}

/* the program's display in millimetres: width << 16 | height, the last told; 0 none */
static _Atomic uint32_t program_mm;

void dgx_ui_screen_mm(int mm_w, int mm_h)
{
    if (mm_w <= 0 || mm_h <= 0 || mm_w > INT16_MAX || mm_h > INT16_MAX) return;
    program_mm = (uint32_t)mm_w << 16 | (uint32_t)mm_h;
}

void dgx_ui_screen_mm_told(int *mm_w, int *mm_h)
{
    const uint32_t told = program_mm;
    *mm_w = (int)(told >> 16), *mm_h = (int)(told & 0xffff);
}

/* the root of a square, the greatest whose square is not past v */
static uint32_t root_of(uint32_t v)
{
    uint32_t m = 0;
    for (uint32_t bit = 1u << 15; bit; bit >>= 1)
        if ((m + bit) * (m + bit) <= v) m += bit;
    return m;
}

int dgx_ui_mm(const dgx_ui_t *ui, int mm)
{
    int mm_w, mm_h;
    dgx_ui_screen_mm_told(&mm_w, &mm_h);
    if (mm_w <= 0 || mm_h <= 0 || ui->screen_w <= 0 || ui->screen_h <= 0) return mm * 6;
    const uint32_t pixels = root_of((uint32_t)(ui->screen_w * ui->screen_w + ui->screen_h * ui->screen_h));
    const uint32_t mms    = root_of((uint32_t)(mm_w * mm_w + mm_h * mm_h));
    return mms ? (int)(((int64_t)mm * pixels + mms / 2) / mms) : mm * 6;
}

bool dgx_ui_hidden(const dgx_ui_t *ui, int i)
{
    for (; i >= 0; i = NODE(ui, i)->parent)
        if (NODE(ui, i)->state.bits & DGX_UI_HIDDEN) return true;
    return false;
}

/* the size a widget asks for, in pixels: its own, else its content's; LABEL has no width of its content */
/* the size a widget's picture asks for, across or down: a picture's and an icon's its own; a button's, a switch's and a
   radio's 5 points more, a point of face and the frame's point each side and one of a shadow (a picture button's,
   dgx_ui_look_picture_button); -1 none */
static int picture_wants(const dgx_ui_t *ui, const dgx_ui_widget_t *w, bool across)
{
    enum { OWN = 1u << DGX_UI_PICTURE | 1u << DGX_UI_ICON, ROOMED = 1u << DGX_UI_BUTTON | 1u << DGX_UI_SWITCH | 1u << DGX_UI_RADIO };
    const unsigned kind = w->picture && w->kind < 32 ? 1u << w->kind : 0;
    if (!(kind & (OWN | ROOMED))) return -1;
    int pw, ph;
    dgx_ui_picture_size(w->picture, &pw, &ph);
    return dgx_ui_picture_span(ui, w->picture, across ? pw : ph) + (kind & ROOMED ? dgx_ui_points(ui, 5) : 0);
}

/* a percent of a length in pixels, the percent 8.8 fixed point, rounded half away from zero; a running total of
   percents is held within +-65535 (255.99 %), so that a length of an int16_t times it stays within 32 bits */
enum { PERCENT_TOTAL_MOST = 65535 };
static int percent_of(int length, int32_t percent)
{
    const int32_t scaled = (int32_t)length * percent;
    return scaled >= 0 ? (int)((scaled + 12800) / 25600) : -(int)((12800 - scaled) / 25600);
}

static int32_t percent_total(int32_t total, int16_t percent)
{
    total += percent;
    return total > PERCENT_TOTAL_MOST ? PERCENT_TOTAL_MOST : total < -PERCENT_TOTAL_MOST ? -PERCENT_TOTAL_MOST : total;
}

/* the size a widget asks for across a length, in pixels: a percent of the length, its points, else its content's */
static int want_w(const dgx_ui_t *ui, const dgx_ui_widget_t *w, int length)
{
    if (w->flags & DGX_UI_PERCENT_W) return percent_of(length, w->want_w);
    if (w->want_w) return dgx_ui_points(ui, w->want_w);
    const int pictured = picture_wants(ui, w, true);
    return pictured >= 0 ? pictured : 0;
}

/* a control with a text whose look frames it while it has the focus: a button, a dropdown, a radio, a checkbox */
static bool framed_with_text(const dgx_ui_widget_t *w)
{
    enum { FRAMED = 1u << DGX_UI_BUTTON | 1u << DGX_UI_DROPDOWN | 1u << DGX_UI_RADIO | 1u << DGX_UI_SWITCH };
    return w->kind < 32 && ((1u << w->kind) & FRAMED);
}

static int want_h(const dgx_ui_t *ui, const dgx_ui_widget_t *w, int length)
{
    if (w->flags & DGX_UI_PERCENT_H) return percent_of(length, w->want_h);
    if (w->want_h) return dgx_ui_points(ui, w->want_h);
    const int pictured = picture_wants(ui, w, false);
    if (pictured >= 0) return pictured;
    if (w->text) return dgx_ui_textbox_height(ui, w->text) + (framed_with_text(w) ? dgx_ui_points(ui, 2) : 0); /* the frame's room */
    return 0;
}

int dgx_ui_list_rows(const dgx_ui_t *ui, const dgx_ui_node_t *n, int *rh, int *top)
{
    const dgx_ui_widget_t  *w   = n->widget;
    const dgx_ui_textbox_t *box = w->text;
    const int               all = w->max - w->min + 1;
    const int line  = box && box->style && box->style->count ? dgx_ui_variant_line(ui, &box->style->fonts[0]) : 0;
    const int step  = dgx_ui_points(ui, w->step), least = line > step ? line : step;
    int       shown = all > 0 ? all : 0;
    if (all > 0 && least > 0 && all * least > n->h) shown = n->h / least > 0 ? n->h / least : 1; /* it scrolls */
    *rh   = shown > 0 ? n->h / shown : n->h;
    int t = box && shown < all ? box->top : 0;
    *top  = t > all - shown ? all - shown : t;
    return shown;
}

/* a list's window brought to its pick: its text box's top moved so that the pick is shown and the window within the
   rows; moved, every row drawn again */
static int clamp_value(const dgx_ui_widget_t *w, int value);
static void list_follow(dgx_ui_t *ui, int i)
{
    dgx_ui_node_t    *n   = NODE(ui, i);
    dgx_ui_textbox_t *box = n->widget->text;
    if (n->widget->kind != DGX_UI_LIST || !box || n->h <= 0) return; /* not laid yet: the layout brings it */
    int       rh, top;
    const int shown = dgx_ui_list_rows(ui, n, &rh, &top), all = n->widget->max - n->widget->min + 1, pick = clamp_value(n->widget, dgx_ui_value_of(n)) - n->widget->min; /* within its rows */
    if (shown >= all) top = 0;
    else if (pick < top) top = pick;
    else if (pick >= top + shown) top = pick - shown + 1;
    if (top < 0) top = 0;
    if (top == box->top) return;
    box->top = (uint16_t)top;
    n->marks |= DGX_UI_MARK_CHANGED;
    dgx_ui_touched(ui, i);
}

/* a widget laid in a place: drawn whole when the place changed, its parent filling around it and the others; a list
   of another place brings its window to its pick when its look draws it, a mark: a program of no list carries none of
   the counting of its rows */
static void place(dgx_ui_t *ui, int i, int x, int y, int w, int h)
{
    dgx_ui_node_t *n = NODE(ui, i);
    if (n->x == x && n->y == y && n->w == w && n->h == h) return;
    if (n->w != w) n->marks |= DGX_UI_MARK_FIT;
    n->x = (int16_t)x, n->y = (int16_t)y, n->w = (int16_t)w, n->h = (int16_t)h;
    n->marks |= DGX_UI_MARK_WHOLE;
    around(ui, n->parent);
    if (n->widget->kind == DGX_UI_LIST) n->marks |= DGX_UI_MARK_WINDOW;
    dgx_ui_touched(ui, i);
}

/* a place asked, at_x or at_y, in pixels from the near edge of a length: its points or its percent of the length; a
   negative one, by the sign it was asked with, from the far edge, less the widget's size */
static int place_in(const dgx_ui_t *ui, int16_t at, bool percent, int length, int size)
{
    const int pixels = percent ? percent_of(length, at) : dgx_ui_points(ui, at);
    return at >= 0 ? pixels : length - size + pixels;
}

int dgx_ui_pad(const dgx_ui_t *ui, const dgx_ui_node_t *n)
{
    return n->widget->flags & DGX_UI_PERCENT_PAD ? percent_of(n->w, n->widget->pad) : dgx_ui_points(ui, n->widget->pad);
}

int dgx_ui_column_gap(const dgx_ui_t *ui, const dgx_ui_node_t *n)
{
    return n->widget->flags & DGX_UI_PERCENT_GAP ? percent_of(n->h - 2 * dgx_ui_pad(ui, n), n->widget->gap) : dgx_ui_points(ui, n->widget->gap);
}

int dgx_ui_percent_of(int length, int32_t percent)
{
    return percent_of(length, percent);
}

void dgx_ui_place(dgx_ui_t *ui, int i, int x, int y, int w, int h)
{
    place(ui, i, x, y, w, h);
}

/* the children of i laid in its inside, narrower: so many pixels narrower at its right, a scrolling box's bar there;
   below 0, from the layout: a scrolling box's by its behaviour, which lays them here at the top of its column
   (dgx_ui_lay_children()) and carries them to its offset */
static void lay(dgx_ui_t *ui, int i, int narrower)
{
    const dgx_ui_node_t   *pn = NODE(ui, i);
    const dgx_ui_widget_t *p  = pn->widget;
    if (narrower < 0) {
        if ((p->flags & DGX_UI_SCROLL) && p->look && p->look->behavior && p->look->behavior->lay) return p->look->behavior->lay(ui, i);
        if ((p->flags & DGX_UI_COLUMN) && p->look && p->look->shape && p->look->shape->lay) return p->look->shape->lay(ui, i);
        narrower = 0;
    }
    const int  pad = p->flags & DGX_UI_PERCENT_PAD ? percent_of(pn->w, p->pad) : dgx_ui_points(ui, p->pad);
    const int  ix = pn->x + pad, iy = pn->y + pad, iw = pn->w - 2 * pad - narrower, ih = pn->h - 2 * pad;
    const bool column = p->flags & DGX_UI_COLUMN, row = !column && (p->flags & DGX_UI_ROW);
    const int  gap = p->flags & DGX_UI_PERCENT_GAP ? percent_of(column ? ih : iw, p->gap) : dgx_ui_points(ui, p->gap);
    /* along the stacking: the room the children share, the inside less the gaps between those shown; what the children
       of points take, the percents by their running total, and the rest shared by those that take it. A hidden child is
       out of all of it: no gap, no part of the room, no step of the total */
    const unsigned along_percent = column ? DGX_UI_PERCENT_H : DGX_UI_PERCENT_W;
    int            fixed = 0, shown = 0, takers = 0;
    int32_t        percents = 0;
    if (column || row)
        for (int c = pn->child; c >= 0; c = NODE(ui, c)->next) {
            const dgx_ui_widget_t *w = NODE(ui, c)->widget;
            if (NODE(ui, c)->state.bits & DGX_UI_HIDDEN) continue;
            ++shown;
            if (w->flags & DGX_UI_REST) ++takers;
            else if (w->flags & along_percent) percents = percent_total(percents, column ? w->want_h : w->want_w);
            else fixed += column ? want_h(ui, w, ih) : want_w(ui, w, iw);
        }
    int room = (column ? ih : iw) - (shown > 1 ? (shown - 1) * gap : 0);
    if (room < 0) room = 0;
    int left = room - fixed - percent_of(room, percents);
    if (left < 0) left = 0;
    const int share = takers ? left / takers : 0;
    int       along = 0, taken = 0, before = 0; /* before: the pixels of the percents laid so far */
    int32_t   total = 0;
    for (int c = pn->child; c >= 0; c = NODE(ui, c)->next) {
        const dgx_ui_widget_t *w = NODE(ui, c)->widget;
        if (NODE(ui, c)->state.bits & DGX_UI_HIDDEN) continue;
        int        ww = want_w(ui, w, iw), wh = want_h(ui, w, ih), x, y;
        const bool rest = w->flags & DGX_UI_REST; /* a box of neither lays it where it asks */
        const int  took = !rest ? 0 : ++taken < takers ? share : left - share * (takers - 1); /* the last: the odd pixels */
        if ((column || row) && !rest && (w->flags & along_percent)) { /* its part of the running total */
            total          = percent_total(total, column ? w->want_h : w->want_w);
            const int upto = percent_of(room, total);
            *(column ? &wh : &ww) = upto - before, before = upto;
        }
        if (column) {
            if (rest) wh = took;
            if (w->flags & DGX_UI_STRETCH || (!ww && !(w->flags & DGX_UI_PERCENT_W))) ww = iw;
            x = ix + place_in(ui, w->at_x, w->flags & DGX_UI_PERCENT_X, iw, ww), y = iy + along;
            along += wh + gap;
        } else if (row) {
            if (rest) ww = took;
            if (w->flags & DGX_UI_STRETCH || (!wh && !(w->flags & DGX_UI_PERCENT_H))) wh = ih;
            if (!ww && w->text && !rest && !(w->flags & DGX_UI_PERCENT_W) && !ui->told_width) {
                ESP_LOGW(TAG, "widget %d of a text in a row has no width: give it want_w", c);
                ui->told_width = true;
            }
            x = ix + along, y = iy + place_in(ui, w->at_y, w->flags & DGX_UI_PERCENT_Y, ih, wh);
            along += ww + gap;
        } else {
            const int ax = place_in(ui, w->at_x, w->flags & DGX_UI_PERCENT_X, iw, 0), ay = place_in(ui, w->at_y, w->flags & DGX_UI_PERCENT_Y, ih, 0);
            if (!ww && !(w->flags & DGX_UI_PERCENT_W)) ww = w->at_x >= 0 ? iw - ax : ax; /* the rest of the inside beside its place */
            if (!wh && !(w->flags & DGX_UI_PERCENT_H)) wh = w->at_y >= 0 ? ih - ay : ay;
            x = ix + place_in(ui, w->at_x, w->flags & DGX_UI_PERCENT_X, iw, ww);
            y = iy + place_in(ui, w->at_y, w->flags & DGX_UI_PERCENT_Y, ih, wh);
        }
        place(ui, c, x, y, ww, wh);
        lay(ui, c, -1);
    }
}

void dgx_ui_lay_children(dgx_ui_t *ui, int i, int narrower)
{
    lay(ui, i, narrower);
}

bool dgx_ui_layout(dgx_ui_t *ui)
{
    if (!ui->needs_layout) return false;
    ui->needs_layout = false;
    if (!live(ui, 0)) return true;
    const dgx_ui_rect_t root = ui->root_given ? ui->root_rect : dgx_ui_rect(0, 0, ui->screen_w, ui->screen_h);
    ui->root_rect            = root; /* a popup on the whole screen: where the finger finds it and the trees under it are cut */
    place(ui, 0, root.x, root.y, root.w, root.h);
    lay(ui, 0, -1);
    if (ui->turned) {
        for (int i = 0; i < ui->count; ++i) NODE(ui, i)->marks |= DGX_UI_MARK_WHOLE | DGX_UI_MARK_FIT;
        ui->turned = false;
    }
    (void)DGX_UI_HOOK_CALL(place_hook, 0, ui, PLACE_LAID); /* home's pages follow their place */
    return true;
}

/* ---- the state ---- */

static void unpress(dgx_ui_t *ui);
static dgx_ui_t *home_of(dgx_ui_t *ui);

/* a button told again and again while it is held (DGX_UI_REPEAT); one also of DGX_UI_DRAG is the drag's. The finger's
   repeat is home's repeat_key of DGX_UI_REPEAT_FINGER, no key's, its time home's repeat_at, as a key's; its step reached
   by dgx_ui_time() only through this, named where a press begins it: a program with no finger carries none of it */
static bool (*_Atomic finger_repeat)(dgx_ui_t *home, uint32_t now_ms);

bool (*_Atomic dgx_ui_idle_hook)(dgx_ui_t *ui, int input, uint32_t ms, const dgx_ui_pointer_t *p, uint32_t *held);
void (*_Atomic dgx_ui_idle_step)(dgx_ui_t *ui, uint32_t now_ms);
void (*_Atomic dgx_ui_tick_step)(dgx_ui_t *home, uint32_t now_ms);
void (*_Atomic dgx_ui_tick_prune)(dgx_ui_t *ui);
void (*_Atomic dgx_ui_scroll_follow)(dgx_ui_t *ui, int i);
bool (*_Atomic dgx_ui_scroll_take)(dgx_ui_t *ui, int x, int y);
bool (*_Atomic dgx_ui_scroll_busy)(const dgx_ui_t *ui, int i);

/* a repeat of home ended: the two members free, and the idle's moment back in them at once, for dgx_ui_wake() */
static void repeat_ended(dgx_ui_t *home)
{
    home->repeat_key = -1;
    (void)DGX_UI_HOOK_CALL(dgx_ui_idle_hook, false, home, DGX_UI_INPUT_REPEAT_ENDED, 0, NULL, NULL);
}
static bool finger_step(dgx_ui_t *home, uint32_t now_ms);
static const dgx_ui_behavior_t *behavior_of(const dgx_ui_widget_t *w);
/* a widget of the program's own whose behaviour steps while the finger holds it */
static bool held_steps(const dgx_ui_widget_t *w)
{
    const dgx_ui_behavior_t *b = behavior_of(w);
    return b && b->held;
}
static bool repeating(const dgx_ui_widget_t *w)
{
    return w->kind == DGX_UI_BUTTON && (w->flags & (DGX_UI_REPEAT | DGX_UI_DRAG)) == DGX_UI_REPEAT;
}

/* a list's or a dropdown's rows: min..max, one when they are equal, none when max is below min */
static bool has_rows(const dgx_ui_widget_t *w)
{
    return w->kind == DGX_UI_LIST || w->kind == DGX_UI_DROPDOWN;
}

/* within min..max when there is a range, a list's or a dropdown's of one row too; an ICON's value outside it is no
   picture, so it is not clamped */
static int clamp_value(const dgx_ui_widget_t *w, int value)
{
    if (has_rows(w) ? w->max < w->min : w->max <= w->min || w->kind == DGX_UI_ICON || w->kind == DGX_UI_RADIO) return value;
    return value < w->min ? w->min : value > w->max ? w->max : value;
}

/* a control whose widget names no place has no value: it shows 0 and nothing changes it. Its look tells it in the log,
   so that a program of no control carries none of the words */
static bool no_place(const dgx_ui_widget_t *w)
{
    return !w->value;
}

int32_t dgx_ui_shown(const dgx_ui_node_t *n)
{
    return dgx_ui_shown_inline(n);
}

int32_t dgx_ui_value(const dgx_ui_t *ui, int i)
{
    const dgx_ui_node_t *n = live(ui, i);
    return n ? dgx_ui_value_of(n) : 0;
}

void dgx_ui_set_value(dgx_ui_t *ui, int i, int value)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n || no_place(n->widget)) return;
    *n->widget->value = clamp_value(n->widget, value);
    if (n->widget->kind == DGX_UI_LIST) n->marks |= DGX_UI_MARK_WINDOW; /* its window brought to the pick when drawn */
    if (n->widget->flags & DGX_UI_SCROLL) ui->needs_layout = true;      /* its children laid at the offset */
    dgx_ui_touched(ui, i);
}

/*
 * The painter's look at the places, before a pass: every widget whose place, or its mark's, holds other than what was
 * drawn is marked as a writer marks it, a list's window to be brought to its pick. So the program writes its memory and calls
 * nothing, and every widget of one place follows it. A hidden one, itself or by a box above it, is left: shown, it is
 * drawn whole, or with the box shown. Asked only of a widget whose place differs, the few written since the last pass.
 */
void dgx_ui_places(dgx_ui_t *ui)
{
    /* run by run, the program's array and then each block, the nodes of a run in a row of memory: no call a node */
    for (int start = 0; start < ui->count;) {
        const int limit = start < ui->first_size ? ui->first_size : start + DGX_UI_BLOCK, end = limit < ui->count ? limit : ui->count;
        dgx_ui_node_t *n = NODE(ui, start);
        for (int i = start; i < end; ++i, ++n) {
            if (!n->widget || ((!n->widget->value || dgx_ui_shown_inline(n) == n->state_drawn.value) && !dgx_ui_mark_moved(n)) || dgx_ui_hidden(ui, i)) continue;
            if (n->widget->kind == DGX_UI_LIST) n->marks |= DGX_UI_MARK_WINDOW;
            dgx_ui_touched(ui, i);
        }
        start = end;
    }
}

void dgx_ui_set_state(dgx_ui_t *ui, int i, unsigned bits, bool on)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n) return;
    bits &= DGX_UI_DISABLED | DGX_UI_PRESSED;
    n->state.bits = (uint8_t)(on ? n->state.bits | bits : n->state.bits & ~bits);
    dgx_ui_touched(ui, i);
    if ((bits & DGX_UI_DISABLED) && on && ui->focus >= 0 && within(ui, ui->focus, i)) dgx_ui_focus(ui, -1);
    if ((bits & DGX_UI_DISABLED) && on && ui->pressed >= 0 && within(ui, ui->pressed, i)) unpress(ui); /* the press ends, told nothing */
}

int dgx_ui_enable_tag(dgx_ui_t *ui, int tag, bool on)
{
    if (tag == 0) return 0;
    int reached = 0;
    for (int i = 0; i < ui->count; ++i) {
        const dgx_ui_widget_t *w = dgx_ui_widget(ui, i);
        if (w && w->tag == tag) dgx_ui_set_state(ui, i, DGX_UI_DISABLED, !on), ++reached;
    }
    return reached;
}

void dgx_ui_show(dgx_ui_t *ui, int i, bool shown)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n || !(n->state.bits & DGX_UI_HIDDEN) == shown) return;
    n->state.bits = (uint8_t)(shown ? n->state.bits & ~DGX_UI_HIDDEN : n->state.bits | DGX_UI_HIDDEN);
    if (!shown && ui->focus >= 0 && within(ui, ui->focus, i)) dgx_ui_focus(ui, -1);
    if (!shown && ui->pressed >= 0 && within(ui, ui->pressed, i)) unpress(ui);
    around(ui, n->parent); /* where it went, or will lie: filled around the others */
    n->marks |= DGX_UI_MARK_WHOLE;
    dgx_ui_touched(ui, i);
    ui->needs_layout = true;
}

void dgx_ui_redraw(dgx_ui_t *ui, int i)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n) return;
    n->marks |= DGX_UI_MARK_WHOLE;
    dgx_ui_touched(ui, i);
}

/* ---- the pointer, the keys and the focus ---- */

/* the behaviour of a widget of the program's own, named by its look; NULL, none */
static const dgx_ui_behavior_t *behavior_of(const dgx_ui_widget_t *w)
{
    return (w->kind == DGX_UI_OWN || (w->flags & DGX_UI_SCROLL)) && w->look ? w->look->behavior : NULL;
}

static bool interactive(const dgx_ui_widget_t *w)
{
    return w->kind == DGX_UI_LIST || w->kind == DGX_UI_SWITCH || w->kind == DGX_UI_SLIDER || w->kind == DGX_UI_BUTTON ||
           w->kind == DGX_UI_INPUT || w->kind == DGX_UI_DROPDOWN || w->kind == DGX_UI_RADIO || behavior_of(w);
}

/* answers the pointer and takes the focus: interactive, shown and not disabled, nor any above it */
static bool usable(const dgx_ui_t *ui, int i)
{
    const dgx_ui_node_t *n = live(ui, i);
    if (!n || !interactive(n->widget) || dgx_ui_hidden(ui, i)) return false;
    for (; i >= 0; i = NODE(ui, i)->parent)
        if (NODE(ui, i)->state.bits & DGX_UI_DISABLED) return false;
    return true;
}

static int depth_of(const dgx_ui_t *ui, int i)
{
    int d = 0;
    for (i = NODE(ui, i)->parent; i >= 0; i = NODE(ui, i)->parent) ++d;
    return d;
}

static bool inside(const dgx_ui_node_t *n, int x, int y)
{
    return x >= n->x && y >= n->y && x < n->x + n->w && y < n->y + n->h;
}

/* the deepest usable widget under a point in the tree from i, at depth d: down only where the point is, as a widget is
   seen only within its parent's box; nothing under a hidden or a disabled one */
typedef struct {
    int  best, depth;
    long area;
} hit_t;

static void hit_in(const dgx_ui_t *ui, int i, int d, int x, int y, hit_t *h)
{
    const dgx_ui_node_t *n = NODE(ui, i);
    if (n->state.bits & (DGX_UI_HIDDEN | DGX_UI_DISABLED)) return;
    const bool in = inside(n, x, y);
    if (in && interactive(n->widget)) {
        /* of two as deep (a control over a row of a list), the smaller; of two as small, the first in the tree */
        const long a = (long)n->w * n->h;
        if (d > h->depth || (d == h->depth && a < h->area)) h->best = i, h->depth = d, h->area = a;
    }
    if (!in) return;
    for (int c = n->child; c >= 0; c = NODE(ui, c)->next) hit_in(ui, c, d + 1, x, y, h);
}

int dgx_ui_hit(dgx_ui_t *ui, int x, int y)
{
    dgx_ui_layout(ui);
    hit_t h = {.best = -1, .depth = -1};
    if (live(ui, 0)) hit_in(ui, 0, 0, x, y, &h);
    return h.best;
}

static void tell(dgx_ui_t *ui, int i, int what)
{
    const dgx_ui_widget_t *w = NODE(ui, i)->widget;
    if (w->on_event) w->on_event(ui, i, NODE(ui, i), what, w->ctx);
}

/* takes the focus: usable, and a widget of the program's own only with DGX_UI_BEHAVIOR_FOCUS */
static bool focusable(const dgx_ui_t *ui, int i)
{
    if (!usable(ui, i)) return false;
    const dgx_ui_behavior_t *b = behavior_of(NODE(ui, i)->widget);
    if (b && (b->flags & DGX_UI_BEHAVIOR_ALONE) && DGX_UI_HOOK_CALL(dgx_ui_scroll_busy, false, ui, i)) return false; /* a widget under it takes the focus */
    return !b || (b->flags & DGX_UI_BEHAVIOR_FOCUS);
}

bool dgx_ui_focusable(const dgx_ui_t *ui, int i)
{
    return live(ui, i) && focusable(ui, i);
}

void dgx_ui_focus(dgx_ui_t *ui, int i)
{
    if (i >= 0 && !focusable(ui, i)) i = -1;
    if (ui->focus == i) return;
    dgx_ui_node_t *old = live(ui, ui->focus);
    if (old) old->state.bits &= (uint8_t)~DGX_UI_FOCUSED, dgx_ui_touched(ui, ui->focus);
    ui->focus = (int16_t)i;
    if (i >= 0) {
        NODE(ui, i)->state.bits |= DGX_UI_FOCUSED;
        dgx_ui_touched(ui, i);
        DGX_UI_HOOK_CALL(dgx_ui_scroll_follow, (void)0, ui, i); /* in the view of the scrolling boxes above it */
        tell(ui, i, DGX_UI_EVENT_FOCUS);
    }
}

void dgx_ui_tell(dgx_ui_t *ui, int i, int what)
{
    if (live(ui, i)) tell(ui, i, what);
}

/* a value set by the user: within its bounds, on_event() told when it changed */
static void set_value_as_user(dgx_ui_t *ui, int i, int value)
{
    dgx_ui_node_t *n = NODE(ui, i);
    value            = clamp_value(n->widget, value);
    if (no_place(n->widget) || (has_rows(n->widget) && n->widget->max < n->widget->min) || value == dgx_ui_value_of(n)) return; /* no row to pick */
    *n->widget->value = value;
    dgx_ui_touched(ui, i);
    list_follow(ui, i); /* a list's pick in its window */
    tell(ui, i, DGX_UI_EVENT_CHANGED);
}

/* weak: a program that names no chart carries none of it (dgx_ui_chart.h) */
extern bool dgx_ui_draw_chart(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms) __attribute__((weak));

int32_t dgx_ui_value_of(const dgx_ui_node_t *node)
{
    const dgx_ui_widget_t *w = node->widget;
    if (!w || !w->value) return 0;
    const int32_t value = *w->value;
    const bool    rows  = w->kind == DGX_UI_LIST || w->kind == DGX_UI_DROPDOWN; /* of one row too; of none, max below min */
    if (rows ? w->max < w->min : w->max <= w->min || w->kind == DGX_UI_ICON || w->kind == DGX_UI_RADIO) return value;
    if (value >= w->min && value <= w->max) return value;
    if (dgx_ui_draw_chart && w->look && w->look->draw == dgx_ui_draw_chart) return value; /* a count of changes; min and max are its scale */
    return value < w->min ? w->min : w->max;
}

int dgx_ui_mark_now(const dgx_ui_node_t *n)
{
    const dgx_ui_mark_t *mark = n->widget->own;
    return mark && mark->look ? mark->look->of(n) : 0;
}

int dgx_ui_mark_of(const dgx_ui_node_t *node)
{
    const dgx_ui_widget_t *w    = node->widget;
    const dgx_ui_mark_t   *mark = w && (w->flags & DGX_UI_MARKED) ? w->own : NULL;
    if (!mark || !mark->value || *mark->value == DGX_UI_NO_MARK) return 0;
    const bool    own   = mark->max > mark->min;
    const int32_t value = *mark->value, min = own ? mark->min : w->min, max = own ? mark->max : w->max;
    if (max <= min || value <= min) return 1;
    return value >= max ? DGX_UI_MARK_END : 1 + (int)((uint32_t)(value - min) * (uint32_t)(DGX_UI_MARK_END - 1) / (uint32_t)(max - min));
}

void dgx_ui_set_value_as_user(dgx_ui_t *ui, int i, int value)
{
    if (live(ui, i)) set_value_as_user(ui, i, value);
}

/* the height of a row of a list; *top the first row shown, *scrolls whether some rows are not */
static int row_height(const dgx_ui_t *ui, const dgx_ui_node_t *n, int *top, bool *scrolls)
{
    int       rh, t;
    const int shown = dgx_ui_list_rows(ui, n, &rh, &t);
    if (top) *top = t;
    if (scrolls) *scrolls = shown < n->widget->max - n->widget->min + 1;
    return rh;
}

/* the point of a slider or a list in its own coordinates to a value */
static void point_to_value(dgx_ui_t *ui, int i, int lx, int ly)
{
    const dgx_ui_node_t   *n = NODE(ui, i);
    const dgx_ui_widget_t *w = n->widget;
    if (w->kind == DGX_UI_SLIDER) {
        /* the knob's middle at the point: its travel is the width less the knob; a slider too narrow: the width */
        const int knob = dgx_ui_points(ui, DGX_UI_KNOB);
        int       span = n->w - knob, at = lx - knob / 2;
        if (span <= 0) span = n->w - 1, at = lx;
        at             = at < 0 ? 0 : at > span ? span : at;
        const int step = w->step > 0 ? w->step : 1;
        int       v    = span > 0 ? w->min + ((w->max - w->min) * at + span / 2) / span : w->min;
        v              = w->min + (v - w->min + step / 2) / step * step;
        set_value_as_user(ui, i, v);
    } else if (w->kind == DGX_UI_LIST) {
        int       top;
        const int rh = row_height(ui, n, &top, NULL);
        if (rh > 0) set_value_as_user(ui, i, w->min + top + ly / rh); /* the row under the point, from the first shown */
    }
}

/* a swiped slider: its value when the pointer went down and the way it has gone since, its width the whole range */
static void swipe_to_value(dgx_ui_t *ui, int i, int dx)
{
    const dgx_ui_node_t   *n = NODE(ui, i);
    const dgx_ui_widget_t *w = n->widget;
    if (n->w <= 0) return;
    const int32_t num  = (int32_t)dx * (w->max - w->min);
    const int     by   = (int)(num >= 0 ? (num + n->w / 2) / n->w : -((-num + n->w / 2) / n->w));
    const int     step = w->step > 0 ? w->step : 1;
    if (w->max <= w->min) return;                                   /* no range: nothing a swipe changes */
    const int     v    = ui->press_value + by; /* the value read within the range: no overflow */
    set_value_as_user(ui, i, w->min + (v - w->min + (v >= w->min ? step / 2 : -(step / 2))) / step * step);
}

static bool swiped_slider(const dgx_ui_widget_t *w)
{
    return w->kind == DGX_UI_SLIDER && (w->flags & DGX_UI_RELATIVE);
}

/* a list under a point (the deepest), -1 none */
static int list_at(dgx_ui_t *ui, int x, int y)
{
    int best = -1, depth = -1;
    for (int i = 0; i < ui->count; ++i) {
        const dgx_ui_node_t *n = live(ui, i);
        if (!n || n->widget->kind != DGX_UI_LIST || !inside(n, x, y) || !usable(ui, i)) continue;
        const int d = depth_of(ui, i);
        if (d > depth) best = i, depth = d;
    }
    return best;
}

/* a point of a list (its own y) between two of its rows: the top or bottom 1/DGX_UI_LIST_ROW_EDGE of a row */
static bool between_rows(const dgx_ui_t *ui, const dgx_ui_node_t *n, int ly)
{
    if (n->widget->kind != DGX_UI_LIST) return false;
    const int rh = row_height(ui, n, NULL, NULL), m = rh / DGX_UI_LIST_ROW_EDGE, in = rh > 0 && ly >= 0 ? ly % rh : 0;
    return rh > 0 && (in < m || in >= rh - m);
}

/* a list whose rows are not all shown: a finger moves its pick, as DGX-GE's, and put down it picks nothing */
static bool list_scrolls(const dgx_ui_t *ui, const dgx_ui_node_t *n)
{
    bool scrolls = false;
    if (n->widget->kind == DGX_UI_LIST) row_height(ui, n, NULL, &scrolls);
    return scrolls;
}

/* pressed: the one under it, where, its value then; a slider or a list takes the point (a swiped slider not yet) */
static void press(dgx_ui_t *ui, int i, int x, int y)
{
    dgx_ui_node_t *n = NODE(ui, i);
    ui->pressed      = (int16_t)i;
    ui->press_x = ui->move_x = (int16_t)x, ui->press_y = ui->move_y = (int16_t)y, ui->dragged = false;
    ui->between = between_rows(ui, n, y - n->y);
    n->state.bits |= DGX_UI_PRESSED;
    dgx_ui_touched(ui, i);
    const dgx_ui_behavior_t *b = behavior_of(n->widget);
    if (b && b->down) b->down(ui, i, x - n->x, y - n->y); /* a widget of the program's own: its own */
    else if (!b && !swiped_slider(n->widget) && !ui->between && !list_scrolls(ui, n)) point_to_value(ui, i, x - n->x, y - n->y);
    if (!live(ui, i)) { /* on(CHANGED) removed it */
        ui->pressed = -1;
        return;
    }
    ui->press_value = dgx_ui_value_of(n);
}

static void unpress(dgx_ui_t *ui)
{
    dgx_ui_node_t *n = live(ui, ui->pressed);
    if (n) n->state.bits &= (uint8_t)~DGX_UI_PRESSED, dgx_ui_touched(ui, ui->pressed);
    ui->pressed = -1;
}

bool dgx_ui_set_look(dgx_ui_t *ui, int i, const dgx_ui_look_t *look, dgx_ui_widget_t *copy)
{
    dgx_ui_node_t *n = live(ui, i);
    if (!n || !copy) return false;
    const dgx_ui_widget_t *w = n->widget;
    if (look == w->look) return true;
    const dgx_ui_behavior_t *worked = behavior_of(w);
    if (w != copy) {
        *copy     = *w;
        n->widget = copy;
        for (dgx_ui_tick_t *tick = ui->ticks; tick; tick = tick->next)
            if (tick->i == i && tick->widget == w) tick->widget = copy; /* its ticks go on */
    }
    copy->look = look;
    if (behavior_of(copy) != worked) {
        if (ui->pressed == i) unpress(ui);
        if (ui->focus == i) dgx_ui_focus(ui, -1);
    }
    dgx_ui_relayout(ui); /* its shape may be another */
    dgx_ui_redraw(ui, i);
    return true;
}

/* whether slot i still holds the widget of w after its on_event(): w, or its copy that dgx_ui_set_look() made there */
static bool still(const dgx_ui_t *ui, int i, const dgx_ui_widget_t *w)
{
    const dgx_ui_node_t *n = live(ui, i);
    if (!n || n->widget == w) return n;
    const dgx_ui_widget_t *now = n->widget;
    return now->kind == w->kind && now->value == w->value && now->text == w->text && now->on_event == w->on_event && now->ctx == w->ctx && now->own == w->own;
}

bool dgx_ui_holding(const dgx_ui_t *ui)
{
    return live(ui, ui->pressed) || (ui->popup && dgx_ui_holding(ui->popup));
}

bool dgx_ui_dragging(const dgx_ui_t *ui)
{
    if (ui->popup && dgx_ui_holding(ui->popup)) return dgx_ui_dragging(ui->popup);
    const dgx_ui_node_t *n = live(ui, ui->pressed);
    if (!n) return false;
    const dgx_ui_widget_t *w = n->widget;
    return w->kind == DGX_UI_SLIDER || w->kind == DGX_UI_LIST || (w->kind == DGX_UI_BUTTON && (w->flags & DGX_UI_DRAG)) ||
           (behavior_of(w) && ui->dragged); /* a widget of the program's own that took a move as a drag */
}

static bool pointer_in(dgx_ui_t *ui, const dgx_ui_pointer_t *p);

/* whether a point lies on a popup or on one over it, which may hang out of it */
static bool on_popup(const dgx_ui_t *pop, int x, int y)
{
    for (; pop; pop = pop->popup) {
        const dgx_ui_rect_t r = pop->root_rect;
        if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return true;
    }
    return false;
}

bool dgx_ui_pointer(dgx_ui_t *ui, const dgx_ui_pointer_t *p)
{
    if (!ui->under && DGX_UI_HOOK_CALL(dgx_ui_idle_hook, false, ui, DGX_UI_INPUT_FINGER, p->ms, p, NULL)) return true; /* spent */
    (void)DGX_UI_HOOK_CALL(place_hook, 0, ui, PLACE_FINGER); /* home first: its pages where its place is now */
    dgx_ui_t *pop = ui->popup;
    if (pop) {
        const bool inside = on_popup(pop, p->x, p->y);
        if (p->pressed && !inside && (ui->popup_flags & DGX_UI_POPUP_CLOSE_OUTSIDE)) {
            dgx_ui_popup_close(ui);
            return true; /* the finger that closed it is spent */
        }
        /* a finger down on the popup or on one over it is theirs or nobody's, whatever the flags: no widget they
           hide is pressed; the one on top first */
        if (p->pressed && inside) return dgx_ui_pointer(pop, p) || (ui->popup_flags & DGX_UI_POPUP_MODAL); /* a modal takes it, as all */
        if (dgx_ui_pointer(pop, p)) return true; /* held by a popup's widget, at whatever level; or one over closed */
        /* modal: nobody's; a page in home's place lets the finger outside it, or one that moves held by none of them,
           down to the trees under it */
        if ((ui->popup_flags & DGX_UI_POPUP_MODAL) && !(ui->popup_flags & DGX_UI_POPUP_PLACE)) return true;
    }
    return pointer_in(ui, p);
}

static bool pointer_in(dgx_ui_t *ui, const dgx_ui_pointer_t *p)
{
    dgx_ui_layout(ui);
    if (p->pressed) {
        unpress(ui);
        const int i = dgx_ui_hit(ui, p->x, p->y);
        if (i < 0) return false;
        ui->press_ms = p->ms, ui->swiped = p->swipe;
        const dgx_ui_t *popup = ui->popup;
        if (focusable(ui, i)) dgx_ui_focus(ui, i); /* a widget of the program's own of the finger alone leaves it */
        /* on(FOCUS) may have removed it, or opened a popup over it (an editor of a field): the finger is spent then; a
           popup closed by it (a hint, a dropdown left) takes nothing of the press */
        if (live(ui, i) && (!ui->popup || ui->popup == popup)) press(ui, i, p->x, p->y);
        if (ui->pressed == i && (repeating(NODE(ui, i)->widget) || held_steps(NODE(ui, i)->widget))) {
            /* told now, and again from the first repeat's time on by dgx_ui_time(), while held; nothing read after. A
               widget of the program's own: its behaviour's held() at those times, its down() was the first */
            dgx_ui_t  *home    = home_of(ui);
            const bool own     = !repeating(NODE(ui, i)->widget);
            home->repeat_key   = DGX_UI_REPEAT_FINGER, home->repeat_at = p->ms + DGX_UI_REPEAT_FIRST_MS;
            DGX_UI_HOOK_NAME(finger_repeat, finger_step);
            if (!own) tell(ui, i, DGX_UI_EVENT_ACTIVATED);
        }
        return true;
    }
    dgx_ui_node_t *n = live(ui, ui->pressed);
    if (!n) {
        ui->pressed = -1;
        return false;
    }
    const dgx_ui_widget_t *w = n->widget;
    if (p->swipe) ui->swiped = true; /* told once: kept till it goes up */
    if (p->down) {
        const int dx = p->x - ui->press_x, dy = p->y - ui->press_y, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        ui->move_x = (int16_t)p->x, ui->move_y = (int16_t)p->y;
        if (DGX_UI_HOOK_CALL(dgx_ui_scroll_take, false, ui, p->x, p->y)) return true; /* up or down first: a scrolling box above it scrolls */
        const dgx_ui_behavior_t *b = behavior_of(w);
        if (b) {
            /* a widget of the program's own: the move its own, taken as a drag when it says so */
            if (b->move && b->move(ui, ui->pressed, p->x - n->x, p->y - n->y)) ui->dragged = true;
            return true; /* removed by it, or by on_event(): dgx_ui_remove() let the finger go */
        }
        if (w->kind == DGX_UI_BUTTON && (w->flags & DGX_UI_DRAG)) {
            /* dragged up or down half its width: changed at every move from then on (a scroll bar's knob following) */
            if (!ui->dragged && 2 * ay >= n->w) ui->dragged = true;
            if (ui->dragged) tell(ui, ui->pressed, DGX_UI_EVENT_CHANGED);
            if (!live(ui, ui->pressed)) ui->pressed = -1;
            return true;
        }
        if (swiped_slider(w) && !ui->dragged && 2 * ay >= n->h && ay > ax) {
            /* up or down first, half its height: the list under it is swiped instead, from where the pointer went down */
            const int l = list_at(ui, ui->press_x, ui->press_y);
            if (l >= 0) {
                if (dgx_ui_value_of(n) != ui->press_value) set_value_as_user(ui, ui->pressed, ui->press_value);
                n->state.bits &= (uint8_t)~DGX_UI_PRESSED;
                dgx_ui_touched(ui, ui->pressed);
                if (!live(ui, l)) return ui->pressed = -1, true;
                press(ui, l, ui->press_x, ui->press_y);
                if (ui->pressed < 0) return true;
                n = NODE(ui, l), w = n->widget;
            }
        }
        const int i = ui->pressed;
        if (swiped_slider(w)) {
            swipe_to_value(ui, i, dx);
            if (live(ui, i) && dgx_ui_value_of(n) != ui->press_value) ui->dragged = true; /* moved once: no tap when let go */
        } else if (w->kind == DGX_UI_SLIDER) {
            point_to_value(ui, i, p->x - n->x, p->y - n->y); /* the knob follows */
        } else if (w->kind == DGX_UI_LIST) {
            bool      scrolls;
            const int rh = row_height(ui, n, NULL, &scrolls), ly = p->y - n->y;
            if (scrolls) {
                /* a list that scrolls, as DGX-GE's: up or down half a row's height, then a row along for each row's
                   height the finger went (up: on down the list), from the pick when it went down; the window follows */
                if (rh > 0 && 2 * ay >= rh) ui->dragged = true;
                if (rh > 0 && ui->dragged) set_value_as_user(ui, i, ui->press_value + (dy <= 0 ? (-dy + rh / 2) / rh : -((dy + rh / 2) / rh)));
            } else {
                /* the row under the finger picked, as a slider's knob follows it (the rows stand, the bar moves);
                   between two rows the pick stays; once it left the row it went down on, it is dragged: no click */
                if (!between_rows(ui, n, ly)) point_to_value(ui, i, p->x - n->x, ly);
                if (live(ui, i) && dgx_ui_value_of(n) != ui->press_value) ui->dragged = true;
            }
        }
        if (!live(ui, i)) ui->pressed = -1; /* on(CHANGED) removed it */
        return true;                        /* pressed till it goes up, wherever it goes */
    }
    if (p->released) {
        const int  i     = ui->pressed;
        const bool click = !ui->dragged && !ui->swiped && !ui->between && (uint32_t)(p->ms - ui->press_ms) < DGX_UI_CLICK_MS;
        unpress(ui);
        if (repeating(w)) { /* told at the press: its repeat ends, nothing told now */
            dgx_ui_t *home = home_of(ui);
            if (home->repeat_key == DGX_UI_REPEAT_FINGER) repeat_ended(home);
            return true;
        }
        if (held_steps(w)) { /* its steps while held end; it is let go as any of the program's own */
            dgx_ui_t *home = home_of(ui);
            if (home->repeat_key == DGX_UI_REPEAT_FINGER) repeat_ended(home);
        }
        const dgx_ui_behavior_t *b = behavior_of(w);
        if (b) {
            /* a widget of the program's own: up() first, a value it sets heard of with the click */
            if (b->up) b->up(ui, i, p->x - n->x, p->y - n->y, click);
            if (click && still(ui, i, w)) tell(ui, i, DGX_UI_EVENT_ACTIVATED); /* not one put in its place */
            return true;
        }
        if (!click) return true;
        if (swiped_slider(w)) {
            tell(ui, i, DGX_UI_EVENT_ACTIVATED); /* a click: nothing moved */
            return true;
        }
        if (w->kind == DGX_UI_SWITCH) set_value_as_user(ui, i, dgx_ui_value_of(n) ? 0 : 1);
        if (w->kind == DGX_UI_RADIO) set_value_as_user(ui, i, w->step); /* its number into the group's place */
        if (!still(ui, i, w)) return true; /* on(CHANGED) removed it, freed the tree, or put another in its place */
        /* a list that scrolls, a click: the row it went down on, picked now */
        if (list_scrolls(ui, n)) point_to_value(ui, i, ui->press_x - n->x, ui->press_y - n->y);
        if (!still(ui, i, w)) return true; /* the same, by the list's on(CHANGED) */
        if (w->kind == DGX_UI_INPUT) tell(ui, i, DGX_UI_EVENT_EDIT); /* a field clicked: to be edited */
        if (w->kind == DGX_UI_BUTTON || w->kind == DGX_UI_LIST || w->kind == DGX_UI_DROPDOWN) tell(ui, i, DGX_UI_EVENT_ACTIVATED);
        return true;
    }
    return true;
}

/* the next widget that may be focused after i in the order of the tree (step 1) or before it (-1); -1 none */
static int next_focus(dgx_ui_t *ui, int i, int step)
{
    if (!live(ui, 0)) return -1;
    if (step > 0) {
        int j = i < 0 ? 0 : preorder_next(ui, i, -1);
        for (int k = 0; k <= ui->count; ++k, j = preorder_next(ui, j, -1)) {
            if (j < 0) j = 0; /* round the tree */
            if (focusable(ui, j)) return j;
        }
        return -1;
    }
    /* back: the last usable one before i, else the last of all */
    int before = -1, last = -1;
    for (int j = 0; j >= 0; j = preorder_next(ui, j, -1)) {
        if (j == i) before = last;
        if (focusable(ui, j)) last = j;
    }
    return i >= 0 && before >= 0 ? before : last;
}

static bool key_in(dgx_ui_t *ui, int key);

/* the closing by the key back, reached from the keys only through this, named by dgx_ui_popup_open(): a program that
   opens no popup has none to close, and carries none of it. A hook, shared by the trees of every task (DGX_UI_HOOK) */
static bool (*_Atomic back_closing)(dgx_ui_t *ui);

bool dgx_ui_popup_back(dgx_ui_t *ui)
{
    dgx_ui_t *popup = ui->popup;
    if (!popup) return false;
    const dgx_ui_t *over = popup->popup;
    if (!popup->leaving && live(popup, 0)) {
        /* while it is open: its widgets may be read; a back for it from that on_event() closes it, untold again. The mark is
           the popup's own, as a tree is its task's: a tree of another task is told meanwhile as it should be */
        popup->leaving = true;
        tell(popup, 0, DGX_UI_EVENT_BACK);
        popup->leaving = false;
    }
    /* closed unless its on_event() closed it, put another in its place or opened one over it: the program's then */
    if (ui->popup == popup && popup->popup == over) dgx_ui_popup_close(ui);
    return true;
}

/* the key to the popups over ui, the top first, then to ui: 1 taken, 0 not, -1 stopped by a modal popup that does
   not close by back: back stays the program's, and reaches no tree under it */
static int key_to(dgx_ui_t *ui, int key)
{
    if (ui->popup) {
        const int over = key_to(ui->popup, key);
        if (over) return over;
        if (key == DGX_UI_KEY_BACK && (ui->popup_flags & DGX_UI_POPUP_BACK)) return DGX_UI_HOOK(back_closing)(ui); /* named: a popup is open */
        if (ui->popup_flags & DGX_UI_POPUP_MODAL) return key == DGX_UI_KEY_BACK ? -1 : 1;
    }
    return key_in(ui, key);
}

bool dgx_ui_key(dgx_ui_t *ui, int key)
{
    if (DGX_UI_HOOK_CALL(dgx_ui_idle_hook, false, ui, DGX_UI_INPUT_KEY, 0, NULL, NULL)) return true; /* spent */
    return key_to(ui, key) > 0;
}

static bool key_in(dgx_ui_t *ui, int key)
{
    dgx_ui_layout(ui);
    const int                f = ui->focus;
    dgx_ui_node_t           *n = live(ui, f);
    const dgx_ui_widget_t   *w = n ? n->widget : NULL;
    const dgx_ui_behavior_t *b = w ? behavior_of(w) : NULL;
    if (b && b->key && b->key(ui, f, key)) return true; /* a widget of the program's own first */
    n = live(ui, f), w = n ? n->widget : NULL;           /* it may have gone */
    switch (key) {
    case DGX_UI_KEY_NEXT:
    case DGX_UI_KEY_PREV: {
        const int step = key == DGX_UI_KEY_NEXT ? 1 : -1;
        /* in a list the rows first, then the focus goes on */
        /* compared, not added: the value is the program's, any int32_t */
        const int32_t value = w ? dgx_ui_value_of(n) : 0;
        if (w && w->kind == DGX_UI_LIST && (step > 0 ? value >= w->min - 1 && value < w->max : value > w->min && value <= w->max + 1)) {
            set_value_as_user(ui, f, value + step);
            return true;
        }
        const int i = next_focus(ui, f, step);
        if (i < 0) return false;
        dgx_ui_focus(ui, i);
        return true;
    }
    case DGX_UI_KEY_MORE:
    case DGX_UI_KEY_LESS:
        if (!w) return false;
        if (w->kind == DGX_UI_SLIDER) {
            /* a step from the value, at most to the end of int32_t: the value is the program's; the range clamps it */
            const int32_t value = dgx_ui_value_of(n), by = w->step > 0 ? w->step : 1;
            set_value_as_user(ui, f, key == DGX_UI_KEY_MORE ? (value > INT32_MAX - by ? INT32_MAX : value + by) : (value < INT32_MIN + by ? INT32_MIN : value - by));
            return true;
        }
        if (w->kind == DGX_UI_SWITCH) {
            set_value_as_user(ui, f, key == DGX_UI_KEY_MORE ? 1 : 0);
            return true;
        }
        return false;
    case DGX_UI_KEY_ACTIVATE:
        if (!w) return false;
        if (w->kind == DGX_UI_SWITCH) set_value_as_user(ui, f, dgx_ui_value_of(n) ? 0 : 1);
        else if (w->kind == DGX_UI_RADIO) set_value_as_user(ui, f, w->step);
        else if (w->kind == DGX_UI_BUTTON || w->kind == DGX_UI_LIST || w->kind == DGX_UI_DROPDOWN || behavior_of(w)) tell(ui, f, DGX_UI_EVENT_ACTIVATED); /* of the program's own: what key() did not take, as a click */
        else if (w->kind == DGX_UI_INPUT) tell(ui, f, DGX_UI_EVENT_EDIT);
        else return false;
        return true;
    default:
        return false;
    }
}
/* the key of each button, as DGX-GE's dialogs and DGX-DI's pad are laid: up and down move, left and right change */
static const uint8_t default_keys[8] = {
    DGX_UI_KEY_LESS, DGX_UI_KEY_MORE, DGX_UI_KEY_PREV, DGX_UI_KEY_NEXT, DGX_UI_KEY_ACTIVATE, 0xff, DGX_UI_KEY_BACK, DGX_UI_KEY_BACK,
};

static bool repeats(int key)
{
    return key == DGX_UI_KEY_NEXT || key == DGX_UI_KEY_PREV || key == DGX_UI_KEY_MORE || key == DGX_UI_KEY_LESS;
}

/* the key ACTIVATE held on a button of DGX_UI_REPEAT with the focus, in the first tree from the top of the chain that
   has one: it repeats, as the finger's does */
static bool focus_repeats(dgx_ui_t *home)
{
    dgx_ui_t *top = home;
    while (top->popup) top = top->popup;
    for (const dgx_ui_t *tree = top; tree; tree = tree->under) {
        const dgx_ui_node_t *n = live(tree, tree->focus);
        if (n) return repeating(n->widget);
    }
    return false;
}

/* the next step of a held key. By difference: now_ms runs over in 49.7 days */
static bool repeat(dgx_ui_t *ui, uint32_t now_ms)
{
    /* ACTIVATE held repeats only while the focus is on a button of DGX_UI_REPEAT: the focus gone to another widget (a
       popup's OK its repeat opened, a button moved to), it ends, as the finger's ends when a popup opens */
    if (ui->repeat_key == DGX_UI_KEY_ACTIVATE && !focus_repeats(ui)) {
        repeat_ended(ui);
        return false;
    }
    if ((int32_t)(now_ms - ui->repeat_at) >= 0) {
        dgx_ui_key(ui, ui->repeat_key);
        ui->repeat_at += DGX_UI_REPEAT_MS;
        if ((int32_t)(now_ms - ui->repeat_at) >= 0) ui->repeat_at = now_ms + DGX_UI_REPEAT_MS; /* a long stall: no burst */
    }
    return true;
}

/* reached by dgx_ui_time() only through this, named by dgx_ui_buttons(), the one call that holds a key: a program that
   reads no buttons carries no keys. Shared by the trees of every task, and harmless: each call writes it with the one
   value it can have, and a pointer is read whole */
static bool (*_Atomic repeat_step)(dgx_ui_t *ui, uint32_t now_ms);

void dgx_ui_button_keys(dgx_ui_t *ui, const uint8_t *keys)
{
    ui->button_keys = keys;
}

bool dgx_ui_buttons(dgx_ui_t *ui, uint32_t held, uint32_t now_ms)
{
    /* those spent taken away; the call that spends them answers taken */
    bool           taken = DGX_UI_HOOK_CALL(dgx_ui_idle_hook, false, ui, DGX_UI_INPUT_BUTTONS, now_ms, NULL, &held);
    const uint8_t *keys  = ui->button_keys ? ui->button_keys : default_keys;
    const uint32_t went  = held & ~ui->held;
    ui->held             = held;
    DGX_UI_HOOK_NAME(repeat_step, repeat);
    /* the key repeating stops when its button is let go; the finger's is the finger's */
    if (ui->repeat_key >= 0 && ui->repeat_key < DGX_UI_REPEAT_IDLE) { /* a key's, not the idle's moment nor the finger's */
        bool still = false;
        for (int b = 0; b < 8; ++b)
            if ((held & (1u << b)) && keys[b] == ui->repeat_key) still = true;
        if (!still) repeat_ended(ui);
    }
    for (int b = 0; b < 8; ++b) {
        if (!(went & (1u << b)) || keys[b] == 0xff) continue;
        const bool held_repeats = repeats(keys[b]) || (keys[b] == DGX_UI_KEY_ACTIVATE && focus_repeats(ui)); /* before the key acts */
        taken |= dgx_ui_key(ui, keys[b]);
        if (held_repeats) ui->repeat_key = (int8_t)keys[b], ui->repeat_at = now_ms + DGX_UI_REPEAT_FIRST_MS;
    }
    return taken;
}

/* the finger's repeat: the button of DGX_UI_REPEAT held in the chain from home told when its time comes; none held (let
   go, swiped, its press spent), the repeat ends. By difference, and one after a stall, as a key's */
static bool finger_step(dgx_ui_t *home, uint32_t now_ms)
{
    dgx_ui_t *tree = home;
    while (tree && !(!tree->swiped && live(tree, tree->pressed) &&
                     (repeating(NODE(tree, tree->pressed)->widget) || held_steps(NODE(tree, tree->pressed)->widget))))
        tree = tree->popup;
    if (!tree) {
        repeat_ended(home);
        return false;
    }
    if ((int32_t)(now_ms - home->repeat_at) < 0) return true;
    home->repeat_at += DGX_UI_REPEAT_MS;
    if ((int32_t)(now_ms - home->repeat_at) >= 0) home->repeat_at = now_ms + DGX_UI_REPEAT_MS; /* a long stall: no burst */
    const dgx_ui_widget_t *w = NODE(tree, tree->pressed)->widget;
    if (!repeating(w)) { /* the program's own: its step, or the end of its steps for this press */
        if (!behavior_of(w)->held(tree, tree->pressed)) {
            repeat_ended(home);
            return false;
        }
        return true;
    }
    tell(tree, tree->pressed, DGX_UI_EVENT_ACTIVATED); /* nothing read after: its on_event() may remove it, or change the pages */
    return true;
}

bool dgx_ui_time(dgx_ui_t *ui, uint32_t now_ms)
{
    DGX_UI_HOOK_CALL(dgx_ui_idle_step, (void)0, ui, now_ms); /* the idle judged and told */
    DGX_UI_HOOK_CALL(dgx_ui_tick_step, (void)0, ui, now_ms); /* the ticks come: told, the next kept for dgx_ui_wake() */
    if (ui->repeat_key == DGX_UI_REPEAT_FINGER) return DGX_UI_HOOK(finger_repeat)(ui, now_ms); /* named by the press that began it */
    if ((uint8_t)ui->repeat_key >= DGX_UI_REPEAT_IDLE) return false; /* none (-1), or the idle's moment: no time asked */
    return DGX_UI_HOOK(repeat_step)(ui, now_ms); /* a key is held only after dgx_ui_buttons(), which named the step */
}

/* ---- the popup ---- */

/*
 * ---- the trees on the screen ----
 * A tree is shown while no popup of DGX_UI_POPUP_SCREEN lies over it, anywhere above it in its chain. Its root is told
 * DGX_UI_EVENT_SHOWN and DGX_UI_EVENT_COVERED as that changes, in pairs, by the calls that open and close, once the chain stands;
 * shown_told keeps what it was told last. Inner closes tell nothing: the call that changed the chain tells.
 */
enum { CHAIN = DGX_UI_POPUP_DEPTH + 1 }; /* the trees of a chain: home and its popups */

static dgx_ui_rect_t hull(dgx_ui_rect_t a, dgx_ui_rect_t b);
static bool          attach(dgx_ui_t *ui, dgx_ui_t *popup, int x, int y, int w, int h, unsigned flags, bool told_kept, dgx_ui_t **closed, int *count);

/* the veils of the chain from home up as it stands, set before any of it is told: a tree under a modal popup, anywhere
   above it, shows no focus; one whose veil changed has its focused widget looked at by the next pass, drawn if what
   it shows changed */
static void veil_chain(dgx_ui_t *home)
{
    dgx_ui_t *trees[CHAIN];
    int       count = 0;
    for (dgx_ui_t *tree = home; tree && count < CHAIN; tree = tree->popup) trees[count++] = tree;
    bool modal = false; /* a modal popup above, from the top down */
    for (int k = count - 1; k >= 0; --k) {
        dgx_ui_t *tree = trees[k];
        modal |= tree->popup && (tree->popup_flags & DGX_UI_POPUP_MODAL);
        const uint8_t veiled = modal ? DGX_UI_FOCUSED : 0;
        if (tree->veiled_bits == veiled) continue;
        tree->veiled_bits = veiled;
        if (tree->focus >= 0) dgx_ui_touched(tree, tree->focus);
    }
}

/* the trees closed by a call, the top first, told COVERED where they were shown. Each one's bit cleared before its
   on_event() is called, and nothing of it read after: that on_event() may free it */
static void tell_closed(dgx_ui_t *const *closed, int count)
{
    for (int k = 0; k < count; ++k) {
        dgx_ui_t *tree = closed[k];
        if (!tree->shown_told) continue;
        tree->shown_told = false;
        if (live(tree, 0)) tell(tree, 0, DGX_UI_EVENT_COVERED);
    }
}

/* the chain from home up told as it stands: a tree told shown and covered now, from the top down, told COVERED; else
   one told covered and shown now, from the bottom up, told SHOWN; one tell at a time, the chain read again after each,
   as an on_event() may open or close in its turn */
static void tell_chain(dgx_ui_t *home)
{
    for (;;) {
        dgx_ui_t *trees[CHAIN];
        bool      shown[CHAIN];
        int       count = 0;
        for (dgx_ui_t *tree = home; tree && count < CHAIN; tree = tree->popup) trees[count++] = tree;
        /* covered: by a page of the screen above, from the top down; or by one of home's place above a tree of the place,
           the lowest popup of the place or one above it. A popup of the place while home names none: of the screen */
        const bool place  = home->page_place != 0; /* named: the hook is set */
        const int  lowest = place ? DGX_UI_HOOK(place_hook)(home, PLACE_LOWEST) : count;
        bool       by_screen = false, by_place = false;
        for (int k = count - 1; k >= 0; --k) {
            const unsigned flags = trees[k]->popup ? trees[k]->popup_flags : 0;
            by_screen |= (flags & DGX_UI_POPUP_SCREEN) || ((flags & DGX_UI_POPUP_PLACE) && !place);
            by_place |= (flags & DGX_UI_POPUP_PLACE) && place;
            shown[k] = !by_screen && !(by_place && k >= lowest);
        }
        dgx_ui_t *told = NULL;
        int       what = DGX_UI_EVENT_COVERED;
        for (int k = count - 1; k >= 0 && !told; --k)
            if (trees[k]->shown_told && !shown[k]) told = trees[k];
        for (int k = 0; k < count && !told; ++k)
            if (!trees[k]->shown_told && shown[k]) told = trees[k], what = DGX_UI_EVENT_SHOWN;
        if (!told) return;
        told->shown_told = what == DGX_UI_EVENT_SHOWN;
        if (live(told, 0)) tell(told, 0, what);
    }
}

/* the pages of home's place given its box, or the screen's while it names none, at the screen's size and turn: one
   whose rectangle changed is laid and drawn whole there, the place it left composed again; `tell`, the place itself
   changed: the chain veiled and told as it stands then */
static void follow_place(dgx_ui_t *home, bool tell)
{
    dgx_ui_rect_t place = dgx_ui_rect(0, 0, home->screen_w, home->screen_h);
    if (home->page_place) {
        const int            i = home->page_place - 1;
        const dgx_ui_node_t *n = live(home, i);
        if (n) place = dgx_ui_hidden(home, i) ? dgx_ui_rect(n->x, n->y, 0, 0) : dgx_ui_rect(n->x, n->y, n->w, n->h);
    }
    for (dgx_ui_t *tree = home; tree->popup; tree = tree->popup) {
        if (!(tree->popup_flags & DGX_UI_POPUP_PLACE)) continue;
        dgx_ui_t *page = tree->popup;
        dgx_ui_screen(page, home->screen_w, home->screen_h, home->screen_turn);
        const dgx_ui_rect_t was = page->root_rect;
        if (page->root_given && was.x == place.x && was.y == place.y && was.w == place.w && was.h == place.h) continue;
        tree->popup_was = hull(tree->popup_was, was);
        dgx_ui_set_root(page, place.x, place.y, place.w, place.h);
        for (int k = 0; k < page->count; ++k) NODE(page, k)->marks |= DGX_UI_MARK_WHOLE;
    }
    if (!tell) return;
    veil_chain(home);
    tell_chain(home);
}

/* the hook of the place (place_hook): at each moment the core names, for a tree; i >= 0: widget i about to be removed */
static int place_moment(dgx_ui_t *ui, int what)
{
    if (what >= 0) { /* the place, or a widget above it, going: the pages on the screen, told after the removal */
        if (!ui->page_place || !within(ui, ui->page_place - 1, what)) return false;
        ui->page_place = 0;
        return true;
    }
    if (what == PLACE_LOWEST) { /* the lowest popup of the place in the chain from home, the count of it if none */
        int k = 1;
        for (const dgx_ui_t *tree = ui; tree->popup; tree = tree->popup, ++k)
            if (tree->popup_flags & DGX_UI_POPUP_PLACE) return k;
        return k;
    }
    if (what == PLACE_OPENED) { /* a popup of the place opened over ui: new, the screen it had for a moment lies nowhere */
        const dgx_ui_rect_t closed_here = ui->popup_was;
        follow_place(home_of(ui), false);
        ui->popup_was = closed_here;
        return 0;
    }
    if (ui->under || !ui->popup) return 0; /* home with pages alone */
    if (what == PLACE_FINGER) dgx_ui_layout(ui); /* laid, its pages follow below as at every layout */
    else follow_place(ui, what == PLACE_TOLD);
    return 0;
}

bool dgx_ui_page_place(dgx_ui_t *home, int i)
{
    if (home->under || (i >= 0 && !live(home, i))) return false;
    DGX_UI_HOOK_NAME(place_hook, place_moment);
    home->page_place = (int16_t)(i < 0 ? 0 : i + 1);
    follow_place(home, true);
    return true;
}

/* the tree at the bottom of a chain: home */
static dgx_ui_t *home_of(dgx_ui_t *ui)
{
    while (ui->under) ui = ui->under;
    return ui;
}

/* the popup over ui and those over it closed, telling nothing: each put into closed, the top first */
static void close_untold(dgx_ui_t *ui, dgx_ui_t **closed, int *count)
{
    dgx_ui_t *pop = ui->popup;
    if (!pop) return;
    close_untold(pop, closed, count); /* the ones over it first */
    if (pop->pressed >= 0) unpress(pop);
    dgx_ui_focus(pop, -1);
    /* where it lay, and the ones over it, drawn again from this tree up; two closed before a pass: the rectangle
       that holds both */
    ui->popup_was  = hull(ui->popup_was, hull(pop->root_rect, pop->popup_was));
    pop->popup_was   = dgx_ui_rect(0, 0, 0, 0);
    pop->level       = 0;
    pop->veiled_bits = 0; /* in no chain: under nothing */
    pop->under     = NULL;
    ui->popup      = NULL;
    if (*count < CHAIN) closed[(*count)++] = pop;
}

void dgx_ui_popup_close(dgx_ui_t *ui)
{
    if (!ui->popup) return;
    dgx_ui_t *home = home_of(ui), *closed[CHAIN];
    int       count = 0;
    close_untold(ui, closed, &count);
    veil_chain(home);
    tell_closed(closed, count);
    tell_chain(home);
}

/* dgx_ui_free() of a tree open as a popup, or with popups over it: it and what lies over it closed, telling nothing;
   the trees closed told COVERED where they were shown, its own root still there; the tree closed again, untold, if an
   on_event() opened it meanwhile, so that what is wiped lies in no chain; wiped; then the chain it lay in told, SHOWN to
   what came to the screen. A tree freed is told COVERED if it was shown, never SHOWN: home freed with a page over it
   is told nothing */
static void free_from_chain(dgx_ui_t *ui, void (*wipe_tree)(dgx_ui_t *ui))
{
    dgx_ui_t *home = home_of(ui), *closed[CHAIN], *again[CHAIN];
    int       count = 0, count_again = 0;
    close_untold(ui->under ? ui->under : ui, closed, &count);
    veil_chain(home);
    tell_closed(closed, count);
    if (ui->under) close_untold(ui->under, again, &count_again);
    else if (ui->popup) close_untold(ui, again, &count_again);
    wipe_tree(ui);
    if (home == ui) return;
    veil_chain(home);
    tell_chain(home);
}

bool dgx_ui_popup_open(dgx_ui_t *ui, dgx_ui_t *popup, int x, int y, int w, int h, unsigned flags)
{
    if (!popup || popup == ui) return false;
    dgx_ui_t  *home = home_of(ui), *closed[CHAIN];
    int        count = 0;
    const bool moved = popup == ui->popup;
    if (moved) close_untold(ui, closed, &count); /* opened again, elsewhere: what was open over it goes too */
    const bool opened = attach(ui, popup, x, y, w, h, flags, moved, closed, &count);
    if (moved && opened) /* a popup moved stays as it was told: not COVERED as one closed */
        for (int k = 0; k < count; ++k)
            if (closed[k] == popup) closed[k] = closed[--count];
    veil_chain(home);
    tell_closed(closed, count);
    tell_chain(home);
    return opened;
}

/* the popup put over ui, what was open over it closed into closed; told_kept: a popup moved, as it was told; else it
   comes anew, to be told SHOWN when it shows. false: refused */
static bool attach(dgx_ui_t *ui, dgx_ui_t *popup, int x, int y, int w, int h, unsigned flags, bool told_kept, dgx_ui_t **closed, int *count)
{
    /* a tree open as a popup already, here or elsewhere, or with a popup of its own (under this one: a loop); and no
       deeper than the depth */
    if (popup->popup || popup->level || ui->level >= DGX_UI_POPUP_DEPTH) {
        ESP_LOGW(TAG, "a popup refused: %s", ui->level >= DGX_UI_POPUP_DEPTH ? "too deep" : "it is open already, or has one over it");
        return false;
    }
    if (ui->popup) close_untold(ui, closed, count);
    if (ui->pressed >= 0) unpress(ui); /* the finger on the tree under it is spent */
    DGX_UI_HOOK_NAME(back_closing, dgx_ui_popup_back), DGX_UI_HOOK_NAME(popup_freeing, free_from_chain);
    if (flags & (DGX_UI_POPUP_SCREEN | DGX_UI_POPUP_PLACE)) {
        /* the tree's screen, its rectangle at once: a finger down on it before the next pass is its; one of the place
           is put there below */
        popup->root_given = false;
        popup->root_rect  = dgx_ui_rect(0, 0, ui->screen_w, ui->screen_h);
        dgx_ui_screen(popup, ui->screen_w, ui->screen_h, ui->screen_turn);
        popup->needs_layout = true;
    } else {
        dgx_ui_set_root(popup, x, y, w, h);
    }
    for (int i = 0; i < popup->count; ++i) NODE(popup, i)->marks |= DGX_UI_MARK_WHOLE;
    popup->level = (uint8_t)(ui->level + 1);
    ui->popup = popup, ui->popup_flags = (uint8_t)flags;
    popup->under = ui;
    if (!told_kept) popup->shown_told = false;
    if (flags & DGX_UI_POPUP_PLACE) (void)DGX_UI_HOOK_CALL(place_hook, 0, ui, PLACE_OPENED); /* put in the place at once */
    return true;
}

/* the rectangle that holds two, an empty one none */
static dgx_ui_rect_t hull(dgx_ui_rect_t a, dgx_ui_rect_t b)
{
    if (dgx_ui_rect_empty(&a)) return b;
    if (dgx_ui_rect_empty(&b)) return a;
    const int x0 = a.x < b.x ? a.x : b.x, y0 = a.y < b.y ? a.y : b.y;
    const int x1 = a.x + a.w > b.x + b.w ? a.x + a.w : b.x + b.w, y1 = a.y + a.h > b.y + b.h ? a.y + a.h : b.y + b.h;
    return dgx_ui_rect(x0, y0, x1 - x0, y1 - y0);
}

