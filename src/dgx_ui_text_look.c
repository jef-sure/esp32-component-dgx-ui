/*
 * dgx_ui_text_look.c
 *
 *  The look of a text of one line, the default of a LABEL: the variant of the style it goes into, set in a field of
 *  DGX, cut with an ellipsis when none takes it whole. A value drawn again writes its field once and nothing else; to
 *  a pass that tells what changed (dgx_ui_paint_changes()) it names the columns of the letters, before and after.
 *  Several lines, a scroll and letters appearing are the look of lines, dgx_ui_lines_look.c, named by a widget that
 *  wants them: a program of labels does not carry it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <limits.h>

#include "dgx_draw.h"
#include "dgx_ui_paint_priv.h"
#include "dgx_ui_text.h"
#include "dgx_ui_text_priv.h"

static const char ELLIPSIS[] = "...";

/* how many bytes of a text go into a field with an ellipsis after them, in whole letters, a pixel of the font so many
   sixteenths of a pixel; and how many letters */
static int cut_for(const dgx_font_t *font, int scale, const char *text, int field, int *letters)
{
    const int dots = dgx_ui_width_of(font, ELLIPSIS, (int)sizeof ELLIPSIS - 1);
    int       n = 0, count = 0;
    for (int k = 0; text[k]; k = dgx_ui_next_char(text, k)) {
        const int end = dgx_ui_next_char(text, k);
        if (end > DGX_UI_LINE || dgx_ui_grown(dgx_ui_width_of(font, text, end) + dots, scale) > field) break; /* past the line kept: not taken */
        n = end, ++count;
    }
    if (letters) *letters = count;
    return n;
}

/* the first variant the text goes into whole; else the one that shows the most letters, the earlier of equals; -1
   when there is none the look can draw. A handwritten one that does not go in even narrowed is cut by the box: it
   counts as showing none, taken only when nothing else can draw */
static int fit(const dgx_ui_text_style_t *st, const char *text, int field, const dgx_ui_t *ui)
{
    int best = -1, most = -1;
    for (int v = 0; v < st->count; ++v) {
        const dgx_ui_font_variant_t *candidate = &st->fonts[v];
        const dgx_font_t            *f         = candidate->font;
        if (candidate->hand) {
            if (candidate->hand->width(candidate, dgx_ui_unit16(ui), text, field) <= field) return v;
            if (most < 0) best = v, most = 0;
            continue;
        }
        if (!dgx_ui_variant_usable(f)) continue;
        const int scale = dgx_ui_variant_scale16(candidate, ui);
        if (dgx_ui_grown(dgx_ui_width_of(f, text, (int)strlen(text)), scale) <= field && strlen(text) <= DGX_UI_LINE) return v;
        int letters;
        cut_for(f, scale, text, field, &letters);
        if (letters > most) best = v, most = letters;
    }
    return best;
}

bool dgx_ui_draw_text(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    dgx_ui_node_t            *w   = dgx_ui_node_rw(ui, i);
    dgx_ui_textbox_t         *box = w->widget->text;
    const dgx_ui_text_look_t *p   = look->params;
    const uint32_t ink = dgx_ui_color(paint, p->ink), paper = dgx_ui_color(paint, p->paper == DGX_UI_PAPER ? paint->paper : p->paper);
    const int      x = w->x - paint->ox, oy = paint->oy;
    if (!box || !box->style || !box->style->count || w->w <= 0) {
        if (paint->whole) dgx_ui_lay_paper(paint, p->paper, w->x, w->y, w->w, w->h);
        return false;
    }
    const dgx_ui_text_style_t *st   = box->style;
    const char                *text = box->buf ? box->buf : "";
    /* the variant: fitted again when the text or the width changed; remembered only by the painter's own pass, so
       that a composing does not hide from it that the variant, and with it the rows around the field, changed */
    int v = box->variant;
    if (w->marks & DGX_UI_MARK_FIT) v = fit(st, text, w->w, ui);
    if (v < 0 || v >= st->count || !(st->fonts[v].hand || dgx_ui_variant_usable(st->fonts[v].font))) {
        if (paint->whole) dgx_ui_lay_paper(paint, p->paper, w->x, w->y, w->w, w->h);
        return false;
    }
    if (v != box->variant) paint->whole = true; /* another height: around it too */
    if (!paint->composing && paint->part + 1 >= paint->parts) box->variant = (uint8_t)v; /* stored by the last part only */
    if (st->fonts[v].hand) return st->fonts[v].hand->draw(look, paint, ui, i, now_ms, &st->fonts[v]); /* the library's handwriting */
    const dgx_font_t *f = st->fonts[v].font;
    const int         s = dgx_ui_variant_scale16(&st->fonts[v], ui); /* the sixteenths of a pixel a pixel of the font takes */
    /* the base line: the first variant's, its own when the first cannot be drawn; or the middle of the box */
    const int first_rows = dgx_ui_first_base(st, ui);
    /* the base line: the first variant's, or the middle of the box for a smaller one */
    const int cell = dgx_ui_grown(f->y_bottom_max - f->y_offset_lowest, s), rise = dgx_ui_grown(f->y_offset_lowest, s); /* the cell's top over the base line */
    const int base = (st->flags & DGX_UI_STYLE_MIDDLE) ? w->y + (w->h - cell) / 2 - rise : w->y + (first_rows >= 0 ? first_rows : -rise);
    const int top = base + rise, bottom = top + cell;
    if (paint->whole) {
        /* the rows of the box above and below the field: the field writes its own */
        if (top > w->y) dgx_ui_lay_paper(paint, p->paper, w->x, w->y, w->w, top - w->y);
        if (bottom < w->y + w->h) dgx_ui_lay_paper(paint, p->paper, w->x, bottom, w->w, w->y + w->h - bottom);
    }
    /* the text, cut with an ellipsis when it does not go in */
    char      line[DGX_UI_LINE + sizeof ELLIPSIS];
    const int n = (int)strlen(text);
    int       wide = n <= DGX_UI_LINE ? dgx_ui_grown(dgx_ui_width_of(f, text, n), s) : INT_MAX; /* of the line drawn */
    if (wide <= w->w) {
        memcpy(line, text, (size_t)n + 1);
    } else {
        const int keep = cut_for(f, s, text, w->w, NULL);
        memcpy(line, text, (size_t)keep);
        memcpy(line + keep, ELLIPSIS, sizeof ELLIPSIS);
        wide = w->w;
    }
    /* the columns of the letters in the field, half a letter's height to spare on each side: a letter may reach out of
       its advance */
    const int spare = cell / 2, free = w->w - wide, start = st->align == DGX_FONT_ALIGN_LEFT ? 0 : st->align == DGX_FONT_ALIGN_RIGHT ? free : free / 2;
    const int from = DGX_MAX(start - spare, 0), to = DGX_MIN(start + wide + spare, w->w);
    if (!paint->composing && paint->part + 1 >= paint->parts) {
        /* the text alone changed: only the columns of the one before and of this one are told */
        if (!paint->whole && (box->flags & DGX_UI_TEXTBOX_PLACED) && dgx_ui_telling(paint)) {
            const int first = DGX_MIN(from, box->total_lines), last = DGX_MAX(to, box->total_letters);
            paint->strips->only(paint, dgx_ui_rect(w->x + first, top, last - first, cell));
        }
        box->total_lines = (uint16_t)from, box->total_letters = (uint16_t)to;
        box->flags |= DGX_UI_TEXTBOX_PLACED;
    }
    dgx_font_context_t ctx = {.scr = paint->scr, .font = f, .color = ink, .bg = paper, .field = w->w, .align = st->align};
    dgx_ui_field_text(paint, &ctx, s, x, base - oy, line, p->paper);
    return false;
}

static const dgx_ui_text_look_t text_default = {.ink = 1, .paper = DGX_UI_PAPER};
const dgx_ui_look_t             dgx_ui_look_text = {.draw = dgx_ui_draw_text, .params = &text_default, .fill = DGX_UI_PAPER};
