#pragma once
/*
 * dgx_ui_paint_priv.h
 *
 *  What the painter and the looks of a box and a frame share: the look a widget is drawn by.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include "dgx_draw.h"
#include "dgx_font.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_priv.h"

/* the hatched fill of DGX_UI_HATCH (dgx_ui_looks.c): on a chip by CONFIG_DGX_UI_HATCH, which the drivers of 1-bit panels
   turn on; on the computer always */
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#if CONFIG_DGX_UI_HATCH
#define DGX_UI_HATCHES 1
#endif
#elif !defined DGX_UI_HATCHES
#define DGX_UI_HATCHES 1
#endif

#if DGX_UI_HATCHES
/* a rectangle of the tree's screen filled with a colour of the table; DGX_UI_HATCH on a screen of 1 bit hatched, a pixel
   lit where (x + y) & 1 of the tree's screen, each pixel once; on a deeper screen 0 */
void dgx_ui_fill(dgx_ui_paint_t *paint, int x, int y, int w, int h, uint32_t color);
/* the paper under letters or a picture of 1 bit drawn in ink: DGX_UI_HATCH on a screen of 1 bit is the opposite of the
   ink, so that they show; any other the paper given */
static inline uint32_t dgx_ui_under_ink(const dgx_ui_paint_t *paint, uint32_t ink, uint32_t paper)
{
    return paper == DGX_UI_HATCH && paint->scr->color_bits == 1 ? (ink ? 0u : 1u) : paper;
}
#else
/* the fill as it was written before the hatch, word for word: a program with no hatch is built to the same bytes */
#define dgx_ui_fill(paint, x, y, w, h, color) dgx_fill_rectangle((paint)->scr, (x) - (paint)->ox, (y) - (paint)->oy, w, h, color)
#define dgx_ui_under_ink(paint, ink, paper)   (paper)
#endif

/* the look of a widget: its own, else its kind's; NULL: nothing draws it */
const dgx_ui_look_t *dgx_ui_look_of(const dgx_ui_widget_t *w);

/* the part of the paint's buffer a look may use now, its bytes in *size: past the painter's strip while the widget is
   drawn in strips over the buffer (a display of 18 or 24 bits), else all of it; NULL none */
void *dgx_ui_buffer_free(const dgx_ui_paint_t *paint, size_t *size);

/* the painter's strips, named by the program (dgx_ui_strips, dgx_ui_strips.c): a part r of widget i drawn through the
   buffer, *more set when the look asks for time; false, not drawn: the painter draws the part straight */
struct dgx_ui_strips_t {
    bool (*draw)(dgx_ui_paint_t *paint, const dgx_ui_look_t *look, dgx_ui_t *ui, int i, uint32_t now_ms, dgx_ui_rect_t r, bool *more);
    /* pictures on a screen of 18 or 24 bits (dgx_ui_strips_pictures, dgx_ui_deep.c): w x h pixels of a source, a row
       every `stride` of them, put at x, y of the tree's screen, each pixel k x k, through a strip of the screen's depth
       in the free part of the buffer past `used` bytes, the caller's own strip of indices; 8-bit indices of the
       painter's table (transparent: 0 leaves the drawn background), or RGB565. false: no room, or no memory: nothing
       drawn. NULL in dgx_ui_strips */
    bool (*put_indexed)(dgx_ui_paint_t *paint, int x, int y, const uint8_t *src, int stride, int w, int h, int k, bool transparent, size_t used);
    bool (*put_rgb565)(dgx_ui_paint_t *paint, int x, int y, const uint16_t *src, int stride, int w, int h, int k);
    /* the pass that tells and draws nothing (dgx_ui_paint_changes()): a look that would write only some rectangles of its
       widget names each of them, on the tree's screen, while it is called, and only they are told, in place of the
       part; one that names none is told as the part. NULL elsewhere */
    void (*only)(dgx_ui_paint_t *paint, dgx_ui_rect_t rect);
};

/* the strips' draw, kept_half: the strip takes half the free room at most, the rest a look's of pictures */
bool dgx_ui_strips_draw(dgx_ui_paint_t *paint, const dgx_ui_look_t *look, dgx_ui_t *ui, int i, uint32_t now_ms, dgx_ui_rect_t r, bool *more,
                        bool kept_half);

/* the bytes a row of a source w pixels wide at k x k takes in the strip of the screen's depth: 3 a pixel */
static inline size_t dgx_ui_deep_row(int w, int k)
{
    return (size_t)3 * (size_t)w * (size_t)k * (size_t)k;
}

/* the scrolling boxes' part of a paint (dgx_ui_scroll_look.c), reached by the painter through these two only: a program
   of no scrolling box carries none of it */
struct dgx_ui_scroller_t {
    void (*before)(dgx_ui_paint_t *paint, dgx_ui_t *ui);          /* before a pass: an area of the panel let go and composed */
    void (*free)(dgx_ui_paint_t *paint);                          /* the area let go, the state freed */
};

/* a place a cover left composed before the walk, as the painter's own composing of it: a widget the walk will draw
   left to it, marked whole */
void dgx_ui_compose_left(dgx_ui_t *ui, dgx_ui_paint_t *paint, dgx_ui_rect_t area);

/* the children of widget i composed within an area of the tree's screen, while its look draws: each drawn whole under
   a clip of its part of the area, one the walk will draw left to it; the paint's state for the look given back */
void dgx_ui_compose_in(dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, dgx_ui_rect_t area);

/* the drawn halves of laying the paper and of letters in a field (dgx_ui_background.c), named by the program through
   dgx_ui_background_set(): the drawn background under a clip of a rectangle of the tree's screen; letters over it */
struct dgx_ui_drawn_background_t {
    void (*lay)(dgx_ui_paint_t *paint, int x, int y, int w, int h);
    void (*text)(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int y, const char *text, uint8_t paper);
};

/* letters of a field over a drawn paper, the background's or a look's (dgx_ui_under.c): the field's rectangle, as high
   as the cell of DGX_FONT_FILL, laid by paint->drawn; the letters set in it as the field sets them, cut to it */
void dgx_ui_drawn_text(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int y, const char *text, uint8_t paper);

/* a widget whose look draws under its children, what the paper is while they are drawn (dgx_ui_under.c): the look and
   what lay under the widget itself, and the one of the same around it. paint->under points to it, and paint->drawn
   to the kit's drawn paper, which lays it by drawing the look again under a clip of the rectangle */
typedef struct dgx_ui_under_t {
    const struct dgx_ui_under_t     *around;
    dgx_ui_t                        *ui;
    int                              i;
    const dgx_ui_look_t             *look;
    const dgx_ui_drawn_background_t *drawn;
    uint8_t                          paper;
    bool                             on_background;
    bool                             drew_whole; /* the look drew all of the widget in this pass: a plain box on it has nothing to lay */
} dgx_ui_under_t;

/* the walk of the children of a widget whose look draws under them (dgx_ui_under.c), reached through paint->under_kit,
   which such a look names when it draws: a program with no such look carries none of it */
typedef struct dgx_ui_under_kit_t {
    /* before the children of widget i are walked: the paint as it is kept in *under, for end(); its look drawing under
       them (drawn whole in this pass or not), *under made and the paint pointed at it; a box of no look keeps the one
       it lies on; NULL: neither */
    const dgx_ui_under_t *(*begin)(dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, const dgx_ui_look_t *look, uint8_t paper, bool on_bg,
                                   bool drew_whole, dgx_ui_under_t *under);
    /* before child c is walked on `on`: a box of no look stays on it, any other child lies on what lay under that
       widget; returns whether what the child lies on is drawn (on_bg: what the parent passes otherwise) */
    bool (*child)(dgx_ui_paint_t *paint, const dgx_ui_t *ui, int c, const dgx_ui_under_t *on, bool on_bg);
    /* a box of no look on a look that drew all of its widget in this pass, under the box too: nothing to lay */
    bool (*through)(const dgx_ui_paint_t *paint, const dgx_ui_t *ui, int i);
    /* after the children: the paint as begin() kept it */
    void (*end)(dgx_ui_paint_t *paint, const dgx_ui_under_t *under);
} dgx_ui_under_kit_t;
extern const dgx_ui_under_kit_t dgx_ui_under_kit;

/* the clip of the screen cut to a rectangle of it, in c (x, y, w, h); was: the clip it had. false: nothing of it
   within the clip, the clip as it was */
static inline bool dgx_ui_clip_to(dgx_screen_t *scr, int x, int y, int w, int h, int c[4], int was[4])
{
    dgx_screen_clip_get(scr, &was[0], &was[1], &was[2], &was[3]);
    c[0] = DGX_MAX(x, was[0]), c[1] = DGX_MAX(y, was[1]);
    c[2] = DGX_MIN(x + w, was[0] + was[2]) - c[0], c[3] = DGX_MIN(y + h, was[1] + was[3]) - c[1];
    if (c[2] <= 0 || c[3] <= 0) return false;
    dgx_screen_clip(scr, c[0], c[1], c[2], c[3]);
    return true;
}

/* a colour of 16 bits as 0xRRGGBB, each channel stretched to 8 bits as dgx_lut_gradient() makes it back */
static inline uint32_t dgx_ui_rgb888(uint32_t c)
{
    const uint32_t r = c >> 11 & 31, g = c >> 5 & 63, b = c & 31;
    return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2);
}

/* the canvases of a paint (dgx_ui_canvas.c), reached by the painter through these two only: a program with no canvas
   carries none of them */
struct dgx_ui_canvases_t {
    void (*end)(dgx_ui_paint_t *paint, dgx_ui_t *ui); /* after a pass over ui: the canvases of widgets gone freed, NO_MEMORY told */
    void (*free)(dgx_ui_paint_t *paint);              /* all freed, the table too */
};

/* memory a look keeps for widget i from pass to pass, of at least size bytes, in the paint's table of canvases
   (dgx_ui_canvas.c): freed when the widget goes, as a canvas is; *made: new or larger, its contents not set. NULL:
   none to be had, the look does without */
void *dgx_ui_kept(dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, size_t size, bool *made);

/* the canvas of widget i as dgx_ui_canvas() gives it, and in *note sixteen bytes a look keeps with it (dgx_ui_canvas.c),
   the paint's as the canvas is: zeros when the canvas is made or made again, gone with it; what they mean is the
   look's. NULL in *note with no canvas */
enum { DGX_UI_CANVAS_NOTE = 16 };
dgx_screen_t *dgx_ui_canvas_noted(dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, bool *made, void **note);

/* a look's paper, an index or DGX_UI_PAPER, is the program's drawn background here: laid by dgx_ui_lay_paper(), and
   the letters and pictures over it drawn without paper */
static inline bool dgx_ui_paper_drawn(const dgx_ui_paint_t *paint, uint8_t paper)
{
    return paper == DGX_UI_PAPER && paint->on_background;
}

/* the drawing of a tree of dgx_ui_pixels_half() (dgx_ui_half.c), which names it: a pixel of a font and of a picture as a
   pixel and a half of the screen. A program that does not call it carries none of it */
typedef struct dgx_ui_half_t {
    /* letters in their field, as dgx_ui_field_text() draws them, the paper laid too; drawn: it is paint->drawn's */
    void (*text)(dgx_ui_paint_t *paint, const dgx_font_context_t *ctx, int x, int y, const char *text, bool drawn);
    /* a picture of 1, 4 or 8 bits with its corner at x, y of the tree's screen, cut by the clip: of 1 bit in `ink` on
       `paper`, colours; of 4 and 8 bits its values the indices of the table, its value 0 the index `paper`. drawn: the
       paper lies there already, a pixel of it is left. false: nothing drawn, no memory or not a screen of 16 bits */
    bool (*picture)(dgx_ui_paint_t *paint, const dgx_ui_picture_t *picture, uint32_t ink, uint32_t paper, bool drawn, int x, int y);
} dgx_ui_half_t;
extern const dgx_ui_half_t *_Atomic dgx_ui_half; /* dgx_ui_looks.c; NULL: no tree of it in the program */

/* it, for a picture whose pixel takes so many sixteenths of the screen's; NULL: drawn by whole squares, in the middle */
static inline const dgx_ui_half_t *dgx_ui_half_for(const dgx_ui_paint_t *paint, int scale16)
{
    return (scale16 & 15) && paint->scr->color_bits == 16 ? DGX_UI_HOOK(dgx_ui_half) : NULL;
}

/* the pixels from `from` up to `to` of a source, `size` of them, that make the pixels d0 up to d1 of the screen from its
   corner at a pixel and a half each: whole pairs, which make threes; the last one of an odd size alone */
static inline void dgx_ui_half_pairs(int d0, int d1, int size, int *from, int *to)
{
    *from = d0 / 3 * 2, *to = DGX_MIN((d1 + 2) / 3 * 2, size);
}

/* letters in a field of a look, as dgx_font_draw() draws them with ctx->field at x, y of paint's screen, a pixel of the
   font so many sixteenths of the screen's (ctx->scale is set by it), the field's paper `paper`, an index or DGX_UI_PAPER
   (ctx->bg its colour). On a drawn background the field's rectangle is laid and the letters drawn over it without a
   field, set where the field sets them and cut to it */
void dgx_ui_field_text(dgx_ui_paint_t *paint, dgx_font_context_t *ctx, int scale16, int x, int y, const char *text, uint8_t paper);

/* a rectangle of the tree's screen composed, as dgx_ui_paint_area() does it; background: only where the drawn
   background shows (dgx_ui_background_changed()), nothing within a widget whose look fills */
void dgx_ui_compose(dgx_ui_t *ui, dgx_ui_paint_t *paint, dgx_ui_rect_t area, bool background);

/*
 * The focus of a widget, drawn by a look as a frame of a point round a rectangle of its box (the box, or a button's
 * face), inside it. dgx_ui_frame_begin() narrows the screen's clip to the rectangle less the frame while the widget has
 * the focus, so that the look draws its inside as it does without the focus; dgx_ui_frame_end() gives the clip back
 * and lays the frame's four sides in its colour, every pixel once. Without the focus, or with a colour of DGX_UI_PAPER
 * (the parameters' word for "no focus shown"), neither does anything.
 *
 * Between them the look may narrow the clip it finds and give back the one it found, as the text's field and
 * dgx_ui_lay_paper() do; it may not set a clip of its own choosing, nor draw outside the rectangle's part of the box.
 * begin() returns false when nothing of the inside lies within the clip: the look draws nothing then.
 */
typedef struct dgx_ui_frame_t {
    dgx_ui_rect_t rect;    /* the rectangle framed, in pixels of the tree's screen; w 0: no focus, no frame */
    int           clip[4]; /* the clip as it was */
    uint8_t       color;   /* the frame's: an index of the table */
} dgx_ui_frame_t;
bool dgx_ui_frame_begin(dgx_ui_paint_t *paint, const dgx_ui_t *ui, int i, dgx_ui_rect_t rect, uint8_t color, dgx_ui_frame_t *frame);
void dgx_ui_frame_end(dgx_ui_paint_t *paint, const dgx_ui_t *ui, const dgx_ui_frame_t *frame);

/* a button's face over its shadow, the face's inside drawn by `inside` at fx, fy, fw by fh, in the face's colour and the
   ink of the state (DGX_UI_PRESSED, DGX_UI_DISABLED): pressed, the face moves onto the shadow; the focus a frame round
   the face, moving with it (dgx_ui_button_look_t, dgx_ui_draw_button()). Shared by the looks of a button and of a
   picture button */
typedef void (*dgx_ui_face_t)(dgx_ui_paint_t *paint, const dgx_ui_node_t *n, int fx, int fy, int fw, int fh, uint32_t face, uint32_t ink, const dgx_ui_t *ui);
void dgx_ui_draw_button_face(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, dgx_ui_face_t inside);

/* only the value of a widget moved since it was drawn, its bits the same and nothing else changed */
static inline bool dgx_ui_value_alone(const dgx_ui_paint_t *paint, const dgx_ui_t *ui, const dgx_ui_node_t *n)
{
    return !paint->whole && !(n->marks & (DGX_UI_MARK_CHANGED | DGX_UI_MARK_FIT)) && dgx_ui_bits_shown(ui, n) == n->state_drawn.bits;
}

/* a pass that tells and draws nothing (dgx_ui_paint_changes()): what a look names is told in place of its widget */
static inline bool dgx_ui_telling(const dgx_ui_paint_t *paint)
{
    return paint->strips && paint->strips->only && !paint->composing;
}

/* a look that changes only a rectangle of its widget: named when the pass tells, false, nothing to draw; else the clip
   cut to it for the look to draw the widget under, the clip there was kept in `kept` for it to give back */
bool dgx_ui_draw_only(dgx_ui_paint_t *paint, dgx_ui_rect_t rect, dgx_ui_rect_t *kept);

/* a control drawn with no place for its value (its widget's .value NULL), told in the log by the look that draws it,
   once a look: its number, its tag and its kind in words (dgx_ui_control_looks.c). A program of no control carries
   none of the words */
void dgx_ui_tell_no_place(int i, const dgx_ui_widget_t *w, const char *kind, atomic_bool *told);
