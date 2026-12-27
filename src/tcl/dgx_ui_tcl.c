/*
 * dgx_ui_tcl.c
 *
 *  The commands of src/tcl/dgx_ui_cmds.tcmd: widgets made by a script in the Tcl of DGX, their paths, -variable and
 *  -command. See dgx_ui_tcl.h.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#include "dgx_ui_tcl.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "dgx_tcl_vector.h"
#include "dgx_ui_chart.h"
#include "dgx_ui_cmds_tcl.h"
#include "dgx_ui_load.h"
#include "../dgx_ui_priv.h" /* dgx_ui_node_rw(): a node of a page pointed at the widget that takes it up */

/* the options of the commands, each command's in the order its description gives them; its bits of given are read
   in that order into these */
enum {
    O_WIDTH,
    O_HEIGHT,
    O_REST,
    O_STRETCH,
    O_HIDDEN,
    O_DISABLED,
    O_STYLE,
    O_LOOK,
    O_PAD,
    O_GAP,
    O_SCROLL,
    O_TEXT,
    O_REPEAT,
    O_COMMAND,
    O_VARIABLE,
    O_FROM,
    O_TO,
    O_ROW,
    O_COLUMN,
    O_RESOLUTION,
    O_VALUE,
    O_IMAGE,
    O_IN,
    O_ID,
    O_COUNT,
    O_SERIES,
    O_MODE,
    O_STEP,
    O_MARK,
};
#define PLACE  O_WIDTH, O_HEIGHT, O_REST, O_STRETCH, O_HIDDEN, O_DISABLED, O_IN, O_ID
#define FACE   O_STYLE, O_LOOK
#define HOLDER O_PAD, O_GAP, O_SCROLL

static const uint8_t box_options[]              = {PLACE, FACE, HOLDER, O_ROW, O_COLUMN};
static const uint8_t label_options[]            = {PLACE, FACE, O_TEXT};
static const uint8_t button_options[]           = {PLACE, FACE, O_TEXT, O_REPEAT, O_IMAGE, O_COMMAND};
static const uint8_t checkbutton_options[]      = {PLACE, FACE, O_VARIABLE, O_COMMAND};
static const uint8_t progressbar_options[]      = {PLACE, FACE, HOLDER, O_VARIABLE, O_FROM, O_TO, O_MARK, O_ROW, O_COLUMN};
static const uint8_t scale_options[]            = {PLACE, FACE, HOLDER, O_VARIABLE, O_FROM, O_TO, O_RESOLUTION, O_COMMAND, O_MARK, O_ROW, O_COLUMN};
static const uint8_t radiobutton_options[]      = {PLACE, FACE, O_TEXT, O_VARIABLE, O_VALUE, O_COMMAND};
static const uint8_t chart_options[]            = {PLACE, FACE, O_COUNT, O_SERIES, O_MODE, O_STEP, O_FROM, O_TO};
static const uint8_t chart_configure_options[]  = {PLACE, FACE, O_STEP, O_FROM, O_TO};
#define COUNT(table) ((int)(sizeof(table) / sizeof *(table)))

/* the most places of a chart's series, -count */
enum { CHART_MOST_PLACES = 4096 };

/* what a call said, its options by name; given has a bit 1 << O_* for each it gave */
typedef struct {
    uint32_t         given;
    dgx_tcl_str_t    width, height, style, look, pad, gap, text, image, id;
    bool             rest, stretch, hidden, disabled, scroll, repeat, row, column;
    float            from, to, resolution;
    int32_t          number;
    bool             numbered;   ///< a scale or a progressbar: from, to and resolution are its steps'
    dgx_tcl_var_t    variable;
    dgx_tcl_var_t    mark;       ///< a second variable, a dot on a ring
    dgx_tcl_value_t  command;    ///< a script's, or a callback's when calls_back
    dgx_ui_tcl_widget_t *in;     ///< -in: the box to make it in
    bool             calls_back;
    int32_t          step;         ///< a chart's -step
    void            *chart;        ///< a chart's block made, the widget's once it is made
    dgx_ui_chart_t  *charted;      ///< the chart in that block
    bool             taking_chart; ///< chart -id: a page's chart taken up, its values given count places
    int32_t          count;        ///< a chart's -count
    int              mode;         ///< a chart's -mode, DGX_CHART_SHIFT or DGX_CHART_SWEEP
    const dgx_ui_look_t *default_look; ///< the look of a widget that names none, before its kind's word
} said_t;

/* a command's bits of given, in the order of its options, made bits of O_* */
static uint32_t spread(uint32_t given, const uint8_t *options, int count)
{
    uint32_t out = 0;
    for (int k = 0; k < count; ++k)
        if (given & 1u << k) out |= 1u << options[k];
    return out;
}

static bool said(const said_t *s, int option)
{
    return (s->given & 1u << option) != 0;
}

/* ---- the words ---- */

static int16_t clip16(int32_t n)
{
    return (int16_t)(n < INT16_MIN ? INT16_MIN : n > INT16_MAX ? INT16_MAX : n);
}

/* points, a whole number from low to 32767, or a percent of one or two decimals, "58%", "12.5%": -128 % (0 % when low is
   0) to 127.99 %, its flag set in *flags, as the loader reads "want" and "pad" */
static dgx_tcl_status_t measure(dgx_tcl_call_t *call, const char *option, dgx_tcl_str_t text, int32_t low, int16_t *out, uint32_t flag,
                                uint32_t *flags)
{
    const char *c = text.text, *end = text.text + text.len;
    const bool  negative = c < end && *c == '-';
    c += negative;
    const char *digits = c;
    int32_t     whole = 0, hundredths = 0, decimals = 0;
    for (; c < end && *c >= '0' && *c <= '9'; ++c) whole = whole >= 100000 ? 100000 : whole * 10 + (*c - '0');
    bool form = c > digits;
    if (form && c < end && *c == '.') {
        const char *point = c++;
        for (; c < end && *c >= '0' && *c <= '9'; ++c, ++decimals)
            if (decimals < 2) hundredths = hundredths * 10 + (*c - '0');
        form = c > point + 1 && decimals <= 2;
        if (decimals == 1) hundredths *= 10;
    }
    const bool percent = form && c + 1 == end && *c == '%';
    if (!form || (!percent && (c != end || decimals))) return dgx_tcl_errorf(call, "bad %s \"%s\": must be points or a percent", option, text.text);
    if (percent) {
        const int32_t all = negative ? -(whole * 100 + hundredths) : whole * 100 + hundredths;
        if (all < (low < 0 ? -12800 : 0) || all > 12799) return dgx_tcl_errorf(call, "bad %s \"%s\": a percent from %d to 127.99", option, text.text, low < 0 ? -128 : 0);
        *out = (int16_t)(all >= 0 ? (all * 256 + 50) / 100 : -((-all * 256 + 50) / 100));
        *flags |= flag;
        return DGX_TCL_OK;
    }
    const int32_t points = negative ? -whole : whole;
    if (points < low || points > 32767) return dgx_tcl_errorf(call, "bad %s \"%s\": points from %d to 32767", option, text.text, (int)low);
    *out = (int16_t)points;
    *flags &= ~flag;
    return DGX_TCL_OK;
}

/* a look of the appearance by its name; NULL none */
static const dgx_ui_look_t *look_named(const dgx_ui_appearance_t *a, const char *name, size_t len)
{
    for (int k = 0; a && k < a->look_count; ++k)
        if (strlen(a->looks[k].name) == len && memcmp(a->looks[k].name, name, len) == 0) return a->looks[k].look;
    return NULL;
}

static const dgx_ui_text_style_t *style_named(const dgx_ui_appearance_t *a, const char *name, size_t len)
{
    for (int k = 0; a && k < a->style_count; ++k)
        if (strlen(a->styles[k].name) == len && memcmp(a->styles[k].name, name, len) == 0) return a->styles[k].style;
    return NULL;
}

/* ---- widgets ---- */

/* the word of a kind, as a page's description names it: the look a widget takes when it names none */
static const char *kind_word(int kind)
{
    switch (kind) {
    case DGX_UI_BUTTON: return "button";
    case DGX_UI_SWITCH: return "switch";
    case DGX_UI_SLIDER: return "slider";
    case DGX_UI_RADIO: return "radio";
    case DGX_UI_OWN: return "level"; /* a progressbar's: a bar, as Tk's */
    default: return NULL;
    }
}

/*
 * The numbers of a scale and of a progressbar. The core's widget holds its range in int16_t and its value in int32_t.
 * A scale of whole numbers within them has them there as they are, its value the variable's. Any other scale counts:
 * its value is the number of the step from -from, of -resolution each, 21.5 from 16 by 0.5 the 11th, and the variable
 * is written from + step x resolution. A progressbar, which no finger moves, counts parts of its range as fine as the
 * widget holds, so a whole number stands where it stood in a range of whole numbers.
 */
struct dgx_ui_tcl_steps_t {
    float                from, to, resolution; /* as the script said them; a resolution of 0: 1 */
    float                step;                 /* what one step adds */
    float                parts;                /* a power of ten, 1 to 10^6: every step is a whole number of 1/parts; 0: no such */
    int32_t              at;                   /* the step shown, the widget's value */
    bool                 counted;              /* the value is the number of a step */
    const dgx_ui_look_t *look;                 /* the look the script named, whose bands are values */
    struct banded_t     *banded;               /* that look with its bands in steps; NULL: it has none, or the values are the steps */
    dgx_ui_tcl_binding_t *marked;              /* -mark; NULL when none */
    int32_t              mark_at;              /* its place between from and to, in MARK_PARTS, or DGX_UI_NO_MARK */
    dgx_ui_mark_t        mark;                 /* the widget's own */
};
enum { MARK_PARTS = INT16_MAX };

typedef struct banded_t {
    dgx_ui_look_t look;
    union {
        dgx_ui_level_look_t level;
        dgx_ui_ring_look_t  ring;
    } params;
    dgx_ui_band_t bands[];
} banded_t;

/* the draws whose looks have bands: named weakly, so that a program without them does not carry them for this */
extern bool dgx_ui_draw_level(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms) __attribute__((weak));
extern bool dgx_ui_draw_ring(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms) __attribute__((weak));
extern bool dgx_ui_draw_ring_dial(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms) __attribute__((weak));
extern const dgx_ui_mark_look_t dgx_ui_ring_mark __attribute__((weak)); /* and the dot of a mark */

/* the farthest a number of steps goes, far past any range and within int32_t */
#define STEPS_FAR 1e9f

static bool whole(float number)
{
    return fabsf(number) < STEPS_FAR && number == floorf(number);
}

/* a float's steps, a fraction's error off: 20.000002 is 20, 20.3 is 20 down and 21 up; NaN far below */
static int32_t steps_down(float steps)
{
    if (!(steps > -STEPS_FAR)) return (int32_t)-STEPS_FAR;
    return steps < STEPS_FAR ? (int32_t)floorf(steps + 0.01f) : (int32_t)STEPS_FAR;
}

static int32_t steps_up(float steps)
{
    return -steps_down(-steps);
}

static int32_t steps_nearest(float steps)
{
    if (!(steps > -STEPS_FAR)) return (int32_t)-STEPS_FAR;
    return steps < STEPS_FAR ? (int32_t)lroundf(steps) : (int32_t)STEPS_FAR;
}

static bool counts(const dgx_ui_tcl_widget_t *w)
{
    return w->steps && w->steps->counted;
}

/* the value of a step, the shortest decimal of its digits: 16.7, not 16.700001 */
static float number_of(const dgx_ui_tcl_steps_t *steps, int32_t at)
{
    const float number = steps->from + (float)at * steps->step, parts = number * steps->parts;
    return steps->parts > 0 && fabsf(parts) < 8388608.0f ? roundf(parts) / steps->parts : number;
}

/* the value of a widget: what -command, get and the variable have, a whole number or not */
static float number_shown(const dgx_ui_tcl_widget_t *w, bool *is_whole)
{
    *is_whole = !counts(w) || w->steps->parts == 1;
    if (!w->binding) return 0;
    return counts(w) ? number_of(w->steps, w->steps->at) : (float)w->binding->value;
}

static dgx_tcl_status_t write_number(dgx_tcl_t *tcl, dgx_tcl_var_t var, float number, bool is_whole)
{
    return is_whole ? dgx_tcl_var_set_int(tcl, var, steps_nearest(number)) : dgx_tcl_var_set_float(tcl, var, number);
}

/* the finger, or a key, did something to a widget of a script: a value it wrote goes to the -variable, then the
   -command runs, a button's at a click, a callback's with the value as its last word */
static void told(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    dgx_ui_tcl_widget_t  *w   = ctx;
    dgx_tcl_t            *tcl = w->set->tcl;
    dgx_ui_tcl_binding_t *b   = w->binding;
    bool                  is_whole;
    const float           number = number_shown(w, &is_whole);
    if (what == DGX_UI_EVENT_CHANGED && b) write_number(tcl, b->var, number, is_whole);
    const int  kind = w->widget.kind;
    const bool runs = (what == DGX_UI_EVENT_ACTIVATED && kind == DGX_UI_BUTTON) || (what == DGX_UI_EVENT_CHANGED && kind != DGX_UI_BUTTON);
    if (!runs || !w->commanded) return;
    if (!w->calls_back) dgx_tcl_script_start(tcl, (dgx_tcl_script_t){w->command});
    else if (is_whole) dgx_tcl_callback_start(tcl, (dgx_tcl_callback_t){w->command}, steps_nearest(number));
    else dgx_tcl_callback_start_float(tcl, (dgx_tcl_callback_t){w->command}, number);
}

/* a variable's value read, a whole number or a fraction; one that has none, or no number, keeps what was read before */
static void read_number(dgx_tcl_t *tcl, dgx_tcl_var_t var, dgx_ui_tcl_binding_t *b)
{
    int32_t value;
    float   number;
    b->known = true;
    if (dgx_tcl_var_int(tcl, var, &value) == DGX_TCL_OK) b->value = value, b->number = (float)value;
    else if (dgx_tcl_var_float(tcl, var, &number) == DGX_TCL_OK) b->value = steps_nearest(number), b->number = number;
    else b->known = false;
}

/* where a widget's value lives: the variable's, or its own number of the step */
static void placed(dgx_ui_tcl_widget_t *w)
{
    if (!w->binding) return;
    if (!counts(w)) {
        w->widget.value = &w->binding->value;
        return;
    }
    w->steps->at    = steps_nearest((w->binding->number - w->steps->from) / w->steps->step);
    w->widget.value = &w->steps->at;
}

/* where a widget's mark stands on its numbers, a fraction as fine as the mark holds; none while its variable has no
   number */
static void mark_placed(dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_steps_t *steps = w->steps;
    if (!steps || !steps->marked) return;
    const float range = steps->to - steps->from;
    steps->mark_at = !steps->marked->known ? DGX_UI_NO_MARK : range > 0 ? steps_down((steps->marked->number - steps->from) / range * MARK_PARTS) : 0;
}

/* a script wrote a variable widgets show: they show it at the next paint, which looks at their place */
static void written(dgx_tcl_t *tcl, dgx_tcl_var_t var, void *ctx)
{
    dgx_ui_tcl_binding_t *b = ctx;
    read_number(tcl, var, b);
    for (dgx_ui_tcl_widget_t *w = b->set->all; w; w = w->next) {
        if (w->binding == b && b->known && counts(w)) placed(w);
        if (w->steps && w->steps->marked == b) mark_placed(w);
    }
}

/* a binding let go by one of its widgets: it goes with the last */
static void let_go(dgx_ui_tcl_binding_t *b)
{
    if (!b || --b->users > 0) return;
    for (dgx_ui_tcl_binding_t **at = &b->set->bindings; *at; at = &(*at)->next)
        if (*at == b) {
            *at = b->next;
            break;
        }
    dgx_tcl_var_release(b->set->tcl, &b->var);
    free(b);
}

/* a widget's -variable let go */
static void unbind(dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_binding_t *b = w->binding;
    w->binding              = NULL;
    w->widget.value         = NULL;
    let_go(b);
}

/* the binding of a variable, made with the first widget that shows it, one user more; NULL: an error in the call */
static dgx_ui_tcl_binding_t *binding_of(dgx_tcl_call_t *call, dgx_ui_tcl_t *set, dgx_tcl_var_t var)
{
    dgx_tcl_str_t name;
    if (dgx_tcl_value_str(call, var.name, &name) != DGX_TCL_OK) return NULL;
    if (name.len >= 2 && name.text[0] == ':' && name.text[1] == ':') name.text += 2, name.len -= 2;
    dgx_ui_tcl_binding_t *b = set->bindings;
    while (b && !(strlen(b->name) == name.len && memcmp(b->name, name.text, name.len) == 0)) b = b->next;
    if (!b) {
        b = calloc(1, sizeof *b + name.len + 1);
        if (!b) return dgx_tcl_error(call, DGX_TCL_LIT("no memory")), NULL;
        memcpy(b->name, name.text, name.len);
        b->set = set;
        b->var = var;
        if (dgx_tcl_var_keep(call, &b->var) != DGX_TCL_OK) return free(b), NULL;
        read_number(set->tcl, b->var, b);
        dgx_tcl_watch(set->tcl, b->var, written, b);
        b->next       = set->bindings;
        set->bindings = b;
    }
    b->users++;
    return b;
}

/* a widget's -variable: the place of its value the widget's. A variable with no value takes initial, the widget's
   least, as Tk's checkbutton makes its own */
static dgx_tcl_status_t bind(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w, dgx_tcl_var_t var, float initial, bool is_whole)
{
    dgx_ui_tcl_binding_t *b = binding_of(call, w->set, var);
    if (!b) return DGX_TCL_ERROR;
    if (!b->known && w->binding != b) {
        b->value = steps_nearest(initial), b->number = initial, b->known = true;
        write_number(w->set->tcl, b->var, initial, is_whole);
    }
    unbind(w);
    w->binding = b;
    placed(w);
    return DGX_TCL_OK;
}

static bool short_whole(float number)
{
    return whole(number) && number >= INT16_MIN && number <= INT16_MAX;
}

/* a widget's numbers made its range and its step: as they are, or counted */
static dgx_tcl_status_t ranged(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_steps_t *steps  = w->steps;
    dgx_ui_widget_t    *v      = &w->widget;
    const bool          worked = v->kind == DGX_UI_SLIDER || (v->look && v->look->behavior); /* by the finger */
    const float         range  = steps->to - steps->from;
    if (worked && short_whole(steps->from) && short_whole(steps->to) && short_whole(steps->resolution)) {
        steps->counted = false;
        v->min = (int16_t)steps->from, v->max = (int16_t)steps->to, v->step = (int16_t)steps->resolution;
        placed(w), mark_placed(w);
        return DGX_TCL_OK;
    }
    const float resolution = steps->resolution > 0 ? steps->resolution : 1;
    int32_t     most       = 0;
    if (worked) {
        if (range > 0) most = steps_down(range / resolution);
        if (most > INT16_MAX)
            return dgx_tcl_errorf(call, "more than %d steps of %g from %g to %g: give a larger -resolution", INT16_MAX, (double)resolution,
                                  (double)steps->from, (double)steps->to);
        steps->step = resolution;
    } else {
        /* a range of whole numbers in a whole number of parts each */
        if (range > 0) most = whole(range) && range <= INT16_MAX ? (int32_t)range * (INT16_MAX / (int32_t)range) : INT16_MAX;
        steps->step = most ? range / (float)most : 1;
    }
    steps->parts = 0;
    for (float parts = 1; parts <= 1e6f; parts *= 10) {
        const float step = resolution * parts, from = steps->from * parts;
        if (roundf(step) >= 1 && fabsf(step - roundf(step)) < 1e-4f && fabsf(from - roundf(from)) <= fabsf(from) * 2e-7f) {
            steps->parts = parts;
            break;
        }
    }
    steps->counted = true;
    v->min = 0, v->max = (int16_t)most, v->step = 1;
    placed(w), mark_placed(w);
    return DGX_TCL_OK;
}

/* the look of a widget that counts: its bands, which are values, in steps, in a copy of the look the widget's own */
static dgx_tcl_status_t banded(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_steps_t *steps = w->steps;
    if (!steps) return DGX_TCL_OK;
    if (!steps->banded || w->widget.look != &steps->banded->look) steps->look = w->widget.look;
    const dgx_ui_look_t *look = w->widget.look = steps->look;
    free(steps->banded), steps->banded = NULL;
    if (!steps->counted || !look || !look->params) return DGX_TCL_OK;
    const bool                 level = look->draw == dgx_ui_draw_level, ring = look->draw == dgx_ui_draw_ring || look->draw == dgx_ui_draw_ring_dial;
    const dgx_ui_level_look_t *of_level = look->params;
    const dgx_ui_ring_look_t  *of_ring  = look->params;
    const int                  count    = level ? of_level->band_count : ring ? of_ring->band_count : 0;
    const dgx_ui_band_t       *bands    = level ? of_level->bands : ring ? of_ring->bands : NULL;
    if (!count) return DGX_TCL_OK;
    banded_t *own = malloc(sizeof *own + (size_t)count * sizeof *bands);
    if (!own) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    own->look = *look;
    if (level) own->params.level = *of_level, own->params.level.bands = own->bands;
    else own->params.ring = *of_ring, own->params.ring.bands = own->bands;
    own->look.params = &own->params;
    /* a step is in the band when its value is below the band's: below the first step that is not */
    for (int k = 0; k < count; ++k)
        own->bands[k] = (dgx_ui_band_t){.below = steps_up(((float)bands[k].below - steps->from) / steps->step), .color = bands[k].color};
    steps->banded  = own;
    w->widget.look = &own->look;
    return DGX_TCL_OK;
}

/* a look that draws a mark: a ring's or a dial's */
static bool draws_mark(const dgx_ui_look_t *look)
{
    return look && (look->draw == dgx_ui_draw_ring || look->draw == dgx_ui_draw_ring_dial);
}

static dgx_tcl_status_t no_mark(dgx_tcl_call_t *call)
{
    return dgx_tcl_error(call, DGX_TCL_LIT("-mark is a dot on a ring: the look of this widget draws none"));
}

/* a widget's text box, empty, in the appearance's first style till -style names one */
static bool textbox(dgx_ui_tcl_widget_t *w)
{
    if (w->widget.text) return true;
    if (!(w->text = calloc(1, 1))) return false;
    const dgx_ui_appearance_t *a = w->set->appearance;
    dgx_ui_textbox_init(&w->box, w->text, 1, 1, a && a->style_count ? a->styles[0].style : NULL);
    w->widget.text = &w->box;
    return true;
}

/* the text of a widget, its memory grown to hold it; a button of a picture takes its text box with its first text */
static dgx_tcl_status_t set_text(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w, dgx_tcl_str_t text)
{
    const bool fresh = !w->widget.text;
    if (!textbox(w)) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    if (fresh && w->node >= 0) dgx_ui_relayout(w->ui), dgx_ui_redraw(w->ui, w->node); /* its text takes room now */
    if (text.len + 1 > 65535) return dgx_tcl_errorf(call, "a text of %u bytes: at most 65534", (unsigned)text.len);
    if (text.len + 1 > w->box.size) {
        char *grown = realloc(w->text, text.len + 1);
        if (!grown) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
        w->text     = grown;
        w->box.buf  = grown;
        w->box.size = (uint16_t)(text.len + 1);
    }
    if (w->node >= 0) dgx_ui_text_set(w->ui, w->node, text.text);
    else memcpy(w->text, text.text, text.len + 1);
    return DGX_TCL_OK;
}

/* what a call said written into a widget, made or living: the first error stops it, what came before it stays */
static dgx_tcl_status_t apply(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w, const said_t *s)
{
    if (said(s, O_ID) && w->node >= 0 && !w->taking) return dgx_tcl_error(call, DGX_TCL_LIT("-id takes up a widget of a page when it is named, not later"));
    dgx_ui_tcl_t    *set   = w->set;
    dgx_ui_widget_t *v     = &w->widget;
    const bool       lives = w->node >= 0;
    if (lives && said(s, O_IN)) return dgx_tcl_error(call, DGX_TCL_LIT("-in is said when a widget is made: it does not move to another box"));
    if (said(s, O_WIDTH) && measure(call, "-width", s->width, INT16_MIN, &v->want_w, DGX_UI_PERCENT_W, &v->flags) != DGX_TCL_OK) return DGX_TCL_ERROR;
    if (said(s, O_HEIGHT) && measure(call, "-height", s->height, INT16_MIN, &v->want_h, DGX_UI_PERCENT_H, &v->flags) != DGX_TCL_OK) return DGX_TCL_ERROR;
    if (said(s, O_PAD) && measure(call, "-pad", s->pad, 0, &v->pad, DGX_UI_PERCENT_PAD, &v->flags) != DGX_TCL_OK) return DGX_TCL_ERROR;
    if (said(s, O_GAP) && measure(call, "-gap", s->gap, 0, &v->gap, DGX_UI_PERCENT_GAP, &v->flags) != DGX_TCL_OK) return DGX_TCL_ERROR;
    if (said(s, O_REST)) v->flags |= DGX_UI_REST;
    if (said(s, O_STRETCH)) v->flags |= DGX_UI_STRETCH;
    if (said(s, O_REPEAT)) v->flags |= DGX_UI_REPEAT;
    if (said(s, O_ROW)) v->flags = (v->flags & ~DGX_UI_COLUMN) | DGX_UI_ROW;
    if (said(s, O_COLUMN)) v->flags = (v->flags & ~DGX_UI_ROW) | DGX_UI_COLUMN;
    if (said(s, O_SCROLL)) {
        if (v->kind != DGX_UI_BOX || !(v->flags & DGX_UI_COLUMN)) return dgx_tcl_error(call, DGX_TCL_LIT("-scroll is a column's"));
        v->flags |= DGX_UI_SCROLL;
        if (!v->value) v->value = &w->offset;
    }
    if (said(s, O_LOOK)) {
        const dgx_ui_look_t *look = look_named(set->appearance, s->look.text, s->look.len);
        if (!look) return dgx_tcl_errorf(call, "unknown look \"%s\"", s->look.text);
        if (w->node >= 0 && w->steps && w->steps->marked && !draws_mark(look)) return no_mark(call);
        /* a scale of a look that works it itself, a dial: that look's widget, made so */
        if (v->kind == DGX_UI_SLIDER && look->behavior) {
            if (w->node >= 0) return dgx_tcl_errorf(call, "the look \"%s\" works its scale itself: given when the scale is made", s->look.text);
            v->kind = DGX_UI_OWN;
        }
        v->look = look;
    }
    if (said(s, O_STYLE)) {
        const dgx_ui_text_style_t *style = style_named(set->appearance, s->style.text, s->style.len);
        if (!style) return dgx_tcl_errorf(call, "unknown style \"%s\"", s->style.text);
        if (!v->text && v->kind != DGX_UI_BUTTON) return dgx_tcl_error(call, DGX_TCL_LIT("-style is for a widget with a text"));
        if (!textbox(w)) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
        w->box.style = style;
    }
    if (said(s, O_TEXT) && set_text(call, w, s->text) != DGX_TCL_OK) return DGX_TCL_ERROR;
    if (said(s, O_IMAGE)) {
        int k = 0;
        while (k < set->picture_count && !(strlen(set->pictures[k].name) == s->image.len && memcmp(set->pictures[k].name, s->image.text, s->image.len) == 0)) ++k;
        if (k == set->picture_count) return dgx_tcl_errorf(call, "image \"%s\" doesn't exist", s->image.text);
        v->picture = set->pictures[k].picture;
    }
    if (w->steps) {
        const dgx_ui_tcl_steps_t before = *w->steps; /* what stays when they are refused */
        if (said(s, O_FROM)) w->steps->from = s->from;
        if (said(s, O_TO)) w->steps->to = s->to;
        if (said(s, O_RESOLUTION)) w->steps->resolution = s->resolution;
        if (s->given & (1u << O_FROM | 1u << O_TO | 1u << O_RESOLUTION | 1u << O_VARIABLE) && ranged(call, w) != DGX_TCL_OK)
            return *w->steps = before, DGX_TCL_ERROR;
    } else {
        if (said(s, O_FROM)) v->min = clip16((int32_t)s->from);
        if (said(s, O_TO)) v->max = clip16((int32_t)s->to);
    }
    /* a radio's number, a slider's step: the one field */
    if (said(s, O_VALUE)) v->step = clip16(s->number);
    if (said(s, O_STEP)) v->step = clip16(s->step < 0 ? 0 : s->step);
    if (said(s, O_COMMAND)) {
        if (w->commanded) dgx_tcl_value_release(set->tcl, &w->command);
        w->command    = dgx_tcl_value_keep(set->tcl, s->command);
        w->commanded  = true;
        w->calls_back = s->calls_back;
    }
    if (said(s, O_VARIABLE)) {
        const bool counted = counts(w);
        if (bind(call, w, s->variable, counted ? w->steps->from : v->min, !counted || w->steps->parts == 1) != DGX_TCL_OK) return DGX_TCL_ERROR;
    }
    if (said(s, O_MARK)) {
        if (lives && !draws_mark(v->look)) return no_mark(call); /* one being made has its look after this */
        dgx_ui_tcl_binding_t *marked = binding_of(call, set, s->mark);
        if (!marked) return DGX_TCL_ERROR;
        let_go(w->steps->marked);
        w->steps->marked = marked;
        w->steps->mark   = (dgx_ui_mark_t)DGX_UI_RING_MARK(&w->steps->mark_at, 0, MARK_PARTS);
        mark_placed(w);
        v->own = &w->steps->mark, v->flags |= DGX_UI_MARKED;
    }
    if (lives) {
        if (banded(call, w) != DGX_TCL_OK) return DGX_TCL_ERROR;
        if (said(s, O_HIDDEN)) dgx_ui_show(w->ui, w->node, !s->hidden);
        if (said(s, O_DISABLED)) dgx_ui_set_state(w->ui, w->node, DGX_UI_DISABLED, s->disabled);
        if (s->given & ~(1u << O_TEXT | 1u << O_HIDDEN | 1u << O_DISABLED | 1u << O_COMMAND | 1u << O_VARIABLE | 1u << O_MARK)) {
            dgx_ui_relayout(w->ui);
            dgx_ui_redraw(w->ui, w->node);
        }
    } else {
        if (said(s, O_HIDDEN) && s->hidden) v->state.bits |= DGX_UI_HIDDEN;
        if (said(s, O_DISABLED) && s->disabled) v->state.bits |= DGX_UI_DISABLED;
    }
    return DGX_TCL_OK;
}

/* a widget's memory and what it holds let go: out of the tree already */
static void drop(dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_t *set = w->set;
    for (int k = 0; k < set->depth; ++k)
        if (set->open[k] == w) set->open[k] = NULL;
    for (dgx_ui_tcl_widget_t **at = &set->all; *at; at = &(*at)->next)
        if (*at == w) {
            *at = w->next;
            break;
        }
    unbind(w);
    if (w->steps) let_go(w->steps->marked), free(w->steps->banded), free(w->steps);
    if (w->commanded) dgx_tcl_value_release(set->tcl, &w->command);
    if (w->page) dgx_ui_free(w->page), free(w->page);
    free(w->text);
    free(w->path);
    if (w->chart && w->widget.own) { /* a chart's values let go: a page's chart, whose data stays, holds none again */
        dgx_ui_chart_data_t *data = ((const dgx_ui_chart_t *)w->widget.own)->data;
        if (data) memset(data->values, 0, sizeof data->values), data->count = 0;
    }
    free(w->chart);
    free(w);
}

/* ---- pages of JSON ---- */

struct dgx_ui_tcl_page_t {
    dgx_ui_tcl_page_t *next;
    dgx_ui_t          *ui;       /* the tree it was loaded into */
    void              *memory;   /* the loader's: its widgets, their text boxes and strings */
    char              *names;    /* the names of its values, ids and handlers, each ended by 0 */
    int32_t           *values;   /* the places of its values, till a widget's -variable binds one */
    const char       **ids;      /* its ids' names, and where the load wrote their widgets */
    int               *index;
    int                id_count;
    dgx_ui_chart_data_t *charts; /* the values of its charts, "data": empty till chart -id gives them their places */
};

/* a handler of a page: the widget's -command answers, taken up by -id; one not taken up does nothing */
static void unanswered(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    (void)ui, (void)i, (void)node, (void)what, (void)ctx;
}

/* the words of a text between spaces: how many, and with names their places in a copy of the text, each ended by 0 */
static int words_of(dgx_tcl_str_t text, char *copy, const char **names)
{
    int count = 0;
    for (size_t k = 0; k < text.len;) {
        while (k < text.len && text.text[k] == ' ') ++k;
        if (k == text.len) break;
        const size_t start = k;
        while (k < text.len && text.text[k] != ' ') ++k;
        if (copy) {
            memcpy(copy + start, text.text + start, k - start), copy[k] = 0;
            names[count] = copy + start;
        }
        ++count;
    }
    return count;
}

static void page_free(dgx_ui_tcl_page_t *page)
{
    free(page->memory), free(page->names), free(page->values), free(page->ids), free(page->index), free(page->charts), free(page);
}

dgx_tcl_status_t dgx_ui_tcl_page(dgx_tcl_call_t *call, dgx_tcl_str_t json, dgx_tcl_str_t values, dgx_tcl_str_t ids, dgx_tcl_str_t handlers,
                                 dgx_tcl_str_t charts)
{
    dgx_ui_tcl_t              *set = call->ctx;
    const dgx_ui_appearance_t *a   = set->appearance;
    /* where it goes: under the box whose body runs, its toplevel's tree too; else the top of the tree */
    dgx_ui_t *tree   = set->ui;
    int       parent = -1;
    if (set->depth) {
        const dgx_ui_tcl_widget_t *box = set->open[set->depth - 1];
        if (!box) return dgx_tcl_error(call, DGX_TCL_LIT("its box was destroyed"));
        if (box->page) tree = box->page;
        else tree = box->ui, parent = box->node;
    }
    /* the names, copied: the values' places, the ids' indices, the handlers answered by their widgets */
    const size_t       text = values.len + 1 + ids.len + 1 + handlers.len + 1 + charts.len + 1;
    dgx_ui_tcl_page_t *page = calloc(1, sizeof *page);
    const int          value_count = words_of(values, NULL, NULL), id_count = words_of(ids, NULL, NULL), handler_count = words_of(handlers, NULL, NULL);
    const int          chart_count = words_of(charts, NULL, NULL);
    const char       **chart_names = calloc((size_t)chart_count + 1, sizeof *chart_names);
    dgx_ui_context_name_t *chart_table = calloc((size_t)chart_count + 1, sizeof *chart_table);
    const char       **value_names   = calloc((size_t)value_count + 1, sizeof *value_names);
    const char       **handler_names = calloc((size_t)handler_count + 1, sizeof *handler_names);
    dgx_ui_value_name_t    *value_table   = calloc((size_t)value_count + 1, sizeof *value_table);
    dgx_ui_on_event_name_t *handler_table = calloc((size_t)handler_count + 1, sizeof *handler_table);
    dgx_ui_id_name_t       *id_table      = calloc((size_t)id_count + 1, sizeof *id_table);
    if (page) {
        page->names  = calloc(1, text);
        page->values = calloc((size_t)value_count + 1, sizeof *page->values);
        page->ids    = calloc((size_t)id_count + 1, sizeof *page->ids);
        page->index  = calloc((size_t)id_count + 1, sizeof *page->index);
        page->charts = calloc((size_t)chart_count + 1, sizeof *page->charts);
    }
    dgx_tcl_status_t status = DGX_TCL_OK;
    if (!page || !page->names || !page->values || !page->ids || !page->index || !page->charts || !value_names || !handler_names || !value_table ||
        !handler_table || !id_table || !chart_names || !chart_table) {
        status = dgx_tcl_error(call, DGX_TCL_LIT("no memory for a page"));
        goto out;
    }
    char *at = page->names;
    words_of(values, at, value_names), at += values.len + 1;
    words_of(ids, at, page->ids), at += ids.len + 1;
    words_of(handlers, at, handler_names), at += handlers.len + 1;
    words_of(charts, at, chart_names);
    for (int k = 0; k < value_count; ++k) value_table[k] = (dgx_ui_value_name_t){value_names[k], &page->values[k]};
    for (int k = 0; k < handler_count; ++k) handler_table[k] = (dgx_ui_on_event_name_t){handler_names[k], unanswered, DGX_UI_CTX_NUMBER};
    for (int k = 0; k < id_count; ++k) page->index[k] = -1, id_table[k] = (dgx_ui_id_name_t){page->ids[k], &page->index[k]};
    for (int k = 0; k < chart_count; ++k) chart_table[k] = (dgx_ui_context_name_t){chart_names[k], &page->charts[k], false};
    page->id_count = id_count, page->ui = tree;
    const dgx_ui_load_names_t names = {.looks         = a ? a->looks : NULL,
                                       .look_count    = a ? a->look_count : 0,
                                       .styles        = a ? a->styles : NULL,
                                       .style_count   = a ? a->style_count : 0,
                                       .values        = value_table,
                                       .value_count   = value_count,
                                       .handlers      = handler_table,
                                       .handler_count = handler_count,
                                       .ids           = id_table,
                                       .id_count      = id_count,
                                       .pictures      = set->pictures,
                                       .picture_count = set->picture_count,
                                       .contexts      = chart_table,
                                       .context_count = chart_count};
    dgx_ui_load_need_t  need;
    dgx_ui_load_error_t err;
    if (!dgx_ui_load_need(json.text, json.len, &names, &need, &err)) {
        status = dgx_tcl_errorf(call, "a page refused at byte %d: error %d %s", err.offset, err.code, err.name);
        goto out;
    }
    if (!(page->memory = malloc(need.bytes ? need.bytes : 1))) {
        status = dgx_tcl_error(call, DGX_TCL_LIT("no memory for a page"));
        goto out;
    }
    if (dgx_ui_load(tree, parent, json.text, json.len, &names, page->memory, need.bytes, &err) < 0) {
        status = dgx_tcl_errorf(call, "a page not loaded at byte %d: error %d %s", err.offset, err.code, err.name);
        goto out;
    }
    page->next = set->pages, set->pages = page, page = NULL;
out:
    if (page) page_free(page);
    free(value_names), free(handler_names), free(value_table), free(handler_table), free(id_table), free(chart_names), free(chart_table);
    return status;
}

/* a widget of a page taken up by -id: its record holds a copy of it, which the tree's node points to from then on, and
   the options of the call are written to it, as to a widget made; a command of its kind, a scale a dial's too */
static dgx_tcl_status_t taken_up(dgx_tcl_call_t *call, int kind, dgx_tcl_str_t path, const said_t *s, const dgx_tcl_body_t *body)
{
    dgx_ui_tcl_t *set = call->ctx;
    dgx_tcl_str_t written;
    if (body && dgx_tcl_value_str(call, body->value, &written) == DGX_TCL_OK && strspn(written.text, " \t\n") < written.len)
        return dgx_tcl_error(call, DGX_TCL_LIT("a widget taken up by -id holds the widgets of its page, not a body"));
    int       node = -1;
    dgx_ui_t *tree = NULL;
    for (const dgx_ui_tcl_page_t *page = set->pages; page && node < 0; page = page->next)
        for (int k = 0; k < page->id_count; ++k)
            if (strlen(page->ids[k]) == s->id.len && memcmp(page->ids[k], s->id.text, s->id.len) == 0 && page->index[k] >= 0) {
                node = page->index[k], tree = page->ui;
                break;
            }
    if (node < 0 || !dgx_ui_widget(tree, node)) return dgx_tcl_errorf(call, "no widget of the id \"%s\" in a page", s->id.text);
    dgx_ui_node_t         *n    = dgx_ui_node_rw(tree, node);
    const dgx_ui_widget_t *from = n->widget;
    const bool dial = kind == DGX_UI_SLIDER && from->kind == DGX_UI_OWN && from->look && from->look->behavior;
    if (from->kind != kind && !dial && !(kind == DGX_UI_BOX && from->kind == DGX_UI_FRAME))
        return dgx_tcl_errorf(call, "the widget of the id \"%s\" is of another kind", s->id.text);
    /* a chart of a page, "data" and "series", taken up by chart alone, and chart takes up nothing else */
    const bool page_chart = from->kind == DGX_UI_OWN && from->own && from->look && from->look->draw == dgx_ui_draw_chart;
    if (page_chart != s->taking_chart)
        return dgx_tcl_errorf(call, page_chart ? "the widget of the id \"%s\" is a chart: chart takes it up" : "the widget of the id \"%s\" is no chart",
                              s->id.text);
    for (const dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        if (x->ui == tree && x->node == node) return dgx_tcl_errorf(call, "the widget of the id \"%s\" is taken up already", s->id.text);
    dgx_ui_tcl_widget_t *w = calloc(1, sizeof *w);
    if (!w) return free(s->chart), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    w->widget = *from;
    if (from->text) w->box = *from->text, w->widget.text = &w->box; /* its text box the record's, the page's bytes till it grows */
    w->widget.on_event = told, w->widget.ctx = w;
    w->set = set, w->ui = tree, w->node = (int16_t)node, w->next = set->all, set->all = w;
    if (s->numbered) {
        if (!(w->steps = calloc(1, sizeof *w->steps))) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
        w->steps->from = from->min, w->steps->to = from->max, w->steps->resolution = from->step;
    }
    if (page_chart) { /* its values given their places: count of each series of the page, empty */
        const dgx_ui_chart_t *chart = from->own;
        dgx_ui_chart_data_t  *data  = chart->data;
        if (!data) return drop(w), dgx_tcl_errorf(call, "the chart of the id \"%s\" has no values: name its \"data\" in page", s->id.text);
        if (data->count) return drop(w), dgx_tcl_errorf(call, "the values of the chart of the id \"%s\" are taken already", s->id.text);
        if (s->count < 1 || s->count > CHART_MOST_PLACES) return drop(w), dgx_tcl_errorf(call, "-count: 1 to %d places", CHART_MOST_PLACES);
        int32_t *places = malloc((size_t)chart->series_count * (size_t)s->count * sizeof *places);
        if (!places) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
        for (int k = 0; k < chart->series_count; ++k) {
            data->values[k] = places + (size_t)k * (size_t)s->count;
            for (int32_t at = 0; at < s->count; ++at) data->values[k][at] = DGX_CHART_GAP;
        }
        data->count = (uint16_t)s->count, data->mode = (uint8_t)s->mode, w->chart = places;
        dgx_ui_chart_changed(data, 0, data->count);
    }
    w->taking = true;
    const dgx_tcl_status_t applied = apply(call, w, s);
    w->taking = false;
    if (applied != DGX_TCL_OK) return drop(w), DGX_TCL_ERROR;
    if (path.len && !(w->path = malloc(path.len + 1))) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    if (path.len) memcpy(w->path, path.text, path.len + 1);
    n->widget = &w->widget; /* from now on the tree's widget */
    dgx_ui_relayout(tree), dgx_ui_redraw(tree, node);
    if (dgx_tcl_return_instance(call, w) != DGX_TCL_OK) {
        n->widget = from;
        return drop(w), DGX_TCL_ERROR;
    }
    w->named = path.len > 0;
    return DGX_TCL_OK;
}

/*
 * A widget made, the first entry of a command that makes one: its record, what the call said, its place in the tree
 * under the box whose body runs, and its path. A box's body runs next, the widget the parent of what it makes; on the
 * entry after it the box is closed. The result is the path, empty for a widget of none.
 */
static dgx_tcl_status_t make(dgx_tcl_call_t *call, int kind, uint32_t flags, dgx_tcl_str_t path, const said_t *s, const dgx_tcl_body_t *body)
{
    dgx_ui_tcl_t *set = call->ctx;
    if (call->entry) {
        /* the body ran, or the script ended while it ran */
        set->depth--;
        if (call->entry == DGX_TCL_ENTRY_CANCEL || call->code != DGX_TCL_OK) return call->code;
        return dgx_tcl_return_str(call, path.text, path.len);
    }
    if (said(s, O_ID)) return taken_up(call, kind, path, s, body);
    if (body && set->depth == DGX_UI_TCL_DEPTH) return dgx_tcl_errorf(call, "boxes too deep: at most %d", DGX_UI_TCL_DEPTH);
    /* the tree and the parent: the box -in names, else the box whose body runs; a toplevel's page, its top; else the
       top of the program's tree */
    dgx_ui_t *tree   = set->ui;
    int       parent = -1;
    if (said(s, O_IN) || set->depth) {
        const dgx_ui_tcl_widget_t *box = said(s, O_IN) ? s->in : set->open[set->depth - 1];
        if (!box) return dgx_tcl_error(call, DGX_TCL_LIT("its box was destroyed"));
        const int kind = box->widget.kind;
        if (!box->page && kind != DGX_UI_BOX && kind != DGX_UI_OWN) return dgx_tcl_errorf(call, "\"%s\" holds no widgets", box->path ? box->path : "");
        if (box->page) tree = box->page;
        else tree = box->ui, parent = box->node;
    }

    dgx_ui_tcl_widget_t *w = calloc(1, sizeof *w);
    if (!w) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    w->set             = set;
    w->ui              = tree;
    w->node            = -1;
    w->widget.kind     = (uint8_t)kind;
    w->widget.flags    = flags;
    w->widget.on_event = told;
    w->widget.ctx      = w;
    w->next            = set->all;
    set->all           = w;
    /* a text box for the kinds of a text; a button of a picture has none till it is given a text */
    const bool texted = kind == DGX_UI_LABEL || kind == DGX_UI_RADIO || (kind == DGX_UI_BUTTON && !said(s, O_IMAGE));
    if (texted && !textbox(w)) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    if (s->numbered && !(w->steps = calloc(1, sizeof *w->steps))) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    if (s->chart) { /* a chart's values and series, the widget's from now */
        w->chart = s->chart, w->widget.own = s->charted, w->widget.value = &s->charted->data->version;
    }
    if (apply(call, w, s) != DGX_TCL_OK) return drop(w), DGX_TCL_ERROR;
    if (!w->widget.look && s->default_look) w->widget.look = s->default_look;
    /* the look of its kind when it names none, as a page's description takes it */
    if (!w->widget.look && (w->widget.flags & DGX_UI_SCROLL || kind_word(kind))) {
        const char *word = w->widget.flags & DGX_UI_SCROLL ? "scroll" : kind_word(kind);
        w->widget.look = look_named(set->appearance, word, strlen(word));
        if (!w->widget.look) return drop(w), dgx_tcl_errorf(call, "no look \"%s\" in the appearance", word);
    }
    if (w->steps && w->steps->marked && !draws_mark(w->widget.look)) return no_mark(call), drop(w), DGX_TCL_ERROR;
    if (banded(call, w) != DGX_TCL_OK) return drop(w), DGX_TCL_ERROR;
    if (path.len && !(w->path = malloc(path.len + 1))) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    if (path.len) memcpy(w->path, path.text, path.len + 1);
    const int node = dgx_ui_add(tree, parent, &w->widget);
    if (node < 0 && parent < 0) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("a page has one widget at the top: make the others in its body"));
    if (node < 0) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory for a widget"));
    w->node = (int16_t)node;
    if (dgx_tcl_return_instance(call, w) != DGX_TCL_OK) {
        dgx_ui_remove(tree, node);
        return drop(w), DGX_TCL_ERROR;
    }
    w->named = path.len > 0;
    if (!body) return DGX_TCL_OK;
    set->open[set->depth++] = w;
    return dgx_tcl_run(call, *body);
}

/* ---- the commands ---- */

#define SAID_PLACE(s)                                                                                                       \
    (s).width = width, (s).height = height, (s).rest = rest, (s).stretch = stretch, (s).hidden = hidden, (s).disabled = disabled, \
    (s).style = style, (s).look = look, (s).in = in, (s).id = id
#define SAID_HOLDER(s) (s).pad = pad, (s).gap = gap, (s).scroll = scroll

dgx_tcl_status_t dgx_ui_tcl_row(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll, uint32_t given,
                                dgx_tcl_body_t body)
{
    said_t s = {.given = spread(given, box_options, COUNT(box_options) - 2)};
    SAID_PLACE(s), SAID_HOLDER(s);
    return make(call, DGX_UI_BOX, DGX_UI_ROW, path, &s, &body);
}

dgx_tcl_status_t dgx_ui_tcl_column(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                   bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll, uint32_t given,
                                   dgx_tcl_body_t body)
{
    said_t s = {.given = spread(given, box_options, COUNT(box_options) - 2)};
    SAID_PLACE(s), SAID_HOLDER(s);
    return make(call, DGX_UI_BOX, DGX_UI_COLUMN, path, &s, &body);
}

dgx_tcl_status_t dgx_ui_tcl_box(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll, bool row, bool column,
                                uint32_t given, dgx_tcl_body_t body)
{
    said_t s = {.given = spread(given, box_options, COUNT(box_options)), .row = row, .column = column};
    SAID_PLACE(s), SAID_HOLDER(s);
    return make(call, DGX_UI_BOX, 0, path, &s, &body);
}

dgx_tcl_status_t dgx_ui_tcl_label(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                  bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text, uint32_t given)
{
    said_t s = {.given = spread(given, label_options, COUNT(label_options)), .text = text};
    SAID_PLACE(s);
    return make(call, DGX_UI_LABEL, 0, path, &s, NULL);
}

dgx_tcl_status_t dgx_ui_tcl_button(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                   bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text, bool repeat, dgx_tcl_str_t image,
                                   dgx_tcl_script_t command, uint32_t given)
{
    said_t s = {.given = spread(given, button_options, COUNT(button_options)), .text = text, .repeat = repeat, .image = image, .command = command.value};
    SAID_PLACE(s);
    return make(call, DGX_UI_BUTTON, 0, path, &s, NULL);
}

dgx_tcl_status_t dgx_ui_tcl_checkbutton(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch,
                                        bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_var_t variable, dgx_tcl_script_t command,
                                        uint32_t given)
{
    said_t s = {.given = spread(given, checkbutton_options, COUNT(checkbutton_options)), .variable = variable, .command = command.value};
    SAID_PLACE(s);
    /* a switch's value is 0 or 1 */
    if (!said(&s, O_ID)) s.given |= 1u << O_TO, s.to = 1; /* a widget taken up keeps its page's */
    return make(call, DGX_UI_SWITCH, 0, path, &s, NULL);
}

dgx_tcl_status_t dgx_ui_tcl_progressbar(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch,
                                        bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll,
                                        dgx_tcl_var_t variable, float from, float to, dgx_tcl_var_t mark, bool row, bool column, uint32_t given, dgx_tcl_body_t body)
{
    said_t s = {.numbered = true, .given = spread(given, progressbar_options, COUNT(progressbar_options)), .variable = variable, .from = from, .to = to, .mark = mark, .row = row, .column = column};
    SAID_PLACE(s), SAID_HOLDER(s);
    /* from 0 to 100 unless it says, as Tk's progressbar */
    if (!said(&s, O_ID)) s.given |= 1u << O_FROM | 1u << O_TO; /* a widget taken up keeps its page's */
    return make(call, DGX_UI_OWN, 0, path, &s, &body);
}

/* whether node lies under top, or is it */
static bool under(const dgx_ui_t *ui, int node, int top)
{
    for (int at = node; at >= 0; at = dgx_ui_node(ui, at)->parent)
        if (at == top) return true;
    return false;
}

/* a toplevel's page closed, and those over it: the top page goes back till it is no more open */
static void withdrawn(dgx_ui_tcl_widget_t *w)
{
    while (w->page->under && dgx_ui_page_back(w->set->ui)) {
    }
}

dgx_tcl_status_t dgx_ui_tcl_destroy(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w)
{
    dgx_ui_tcl_t *set = w->set;
    /* the widgets under it, or of its page, marked while their tree still holds them; their paths let go; then they are
       taken out, and a toplevel's page freed with it */
    if (w->page) withdrawn(w);
    for (dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        x->doomed = x == w || (w->page ? x->ui == w->page : x->ui == w->ui && x->node >= 0 && under(w->ui, x->node, w->node));
    for (dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        if (x->doomed && x->named) dgx_tcl_ref_remove(set->tcl, x->path);
    if (!w->page) dgx_ui_remove(w->ui, w->node);
    for (dgx_ui_tcl_widget_t *x = set->all, *next; x; x = next) {
        next = x->next;
        if (x->doomed && x != w) drop(x);
    }
    drop(w);
    return DGX_TCL_OK;
}

/* pixels of the screen in whole points of the tree */
static int32_t in_points(const dgx_ui_t *ui, int pixels)
{
    return pixels * 16 / dgx_ui_unit16(ui);
}

/* the widget a window's path names, NULL for ., the program's tree; false: there is none of the path */
static bool window_of(const dgx_ui_tcl_t *set, dgx_tcl_str_t window, dgx_ui_tcl_widget_t **found)
{
    *found = NULL;
    if (window.len == 1 && window.text[0] == '.') return true;
    for (dgx_ui_tcl_widget_t *w = set->all; w; w = w->next)
        if (w->named && strlen(w->path) == window.len && !memcmp(w->path, window.text, window.len)) return *found = w, true;
    return false;
}

static dgx_tcl_status_t no_window(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return dgx_tcl_errorf(call, "bad window path name \"%s\"", window.text);
}

/* one side of the screen a window is on, in points or in millimetres */
static dgx_tcl_status_t screen_side(dgx_tcl_call_t *call, dgx_tcl_str_t window, bool height, bool mm)
{
    const dgx_ui_tcl_t  *set = call->ctx;
    dgx_ui_tcl_widget_t *w;
    if (!window_of(set, window, &w)) return no_window(call, window);
    if (!set->ui) return dgx_tcl_return_int(call, 0);
    const int wide = set->ui->screen_w, high = set->ui->screen_h;
    if (!mm) return dgx_tcl_return_int(call, in_points(set->ui, height ? high : wide));
    int mm_w, mm_h;
    dgx_ui_screen_mm_told(&mm_w, &mm_h);
    /* the display may be told standing while the screen lies, and the other way */
    if ((wide > high && mm_w < mm_h) || (wide < high && mm_w > mm_h)) height = !height;
    return dgx_tcl_return_int(call, height ? mm_h : mm_w);
}

dgx_tcl_status_t dgx_ui_tcl_screenwidth(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return screen_side(call, window, false, false);
}

dgx_tcl_status_t dgx_ui_tcl_screenheight(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return screen_side(call, window, true, false);
}

dgx_tcl_status_t dgx_ui_tcl_screenmmwidth(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return screen_side(call, window, false, true);
}

dgx_tcl_status_t dgx_ui_tcl_screenmmheight(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return screen_side(call, window, true, true);
}

/* a coordinate of the finger on the screen a window is on, in points; -1 while no finger is on it */
static dgx_tcl_status_t pointer_at(dgx_tcl_call_t *call, dgx_tcl_str_t window, bool down)
{
    const dgx_ui_tcl_t  *set = call->ctx;
    dgx_ui_tcl_widget_t *w;
    if (!window_of(set, window, &w)) return no_window(call, window);
    if (!set->ui || !set->pointer_down) return dgx_tcl_return_int(call, -1);
    return dgx_tcl_return_int(call, in_points(set->ui, down ? set->pointer_y : set->pointer_x));
}

dgx_tcl_status_t dgx_ui_tcl_pointerx(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return pointer_at(call, window, false);
}

dgx_tcl_status_t dgx_ui_tcl_pointery(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return pointer_at(call, window, true);
}

dgx_tcl_status_t dgx_ui_tcl_exists(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    dgx_ui_tcl_widget_t *w;
    return dgx_tcl_return_int(call, window_of(call->ctx, window, &w));
}

/* pixels of a tree in the nearest whole points: what -width asked comes back */
static int32_t near_points(const dgx_ui_t *ui, int pixels)
{
    const int unit16 = dgx_ui_unit16(ui), half = pixels < 0 ? -unit16 / 2 : unit16 / 2;
    return (pixels * 16 + half) / unit16;
}

/* the place of a window in its box, or its size: of a widget its node's, of . and of a toplevel its tree's */
static dgx_tcl_status_t window_place(dgx_tcl_call_t *call, dgx_tcl_str_t window, bool size, bool down)
{
    const dgx_ui_tcl_t  *set = call->ctx;
    dgx_ui_tcl_widget_t *w;
    if (!window_of(set, window, &w)) return no_window(call, window);
    const dgx_ui_t      *ui = !w ? set->ui : w->page ? w->page : w->ui;
    const dgx_ui_node_t *n  = w && !w->page ? dgx_ui_node(ui, w->node) : NULL;
    if (!ui) return dgx_tcl_return_int(call, size);
    const dgx_ui_rect_t at = n ? dgx_ui_rect(n->x, n->y, n->w, n->h) : ui->root_rect;
    if (size) {
        const int pixels = down ? at.h : at.w;
        return dgx_tcl_return_int(call, pixels > 0 ? near_points(ui, pixels) : 1); /* not laid yet: 1, as in Tk */
    }
    int from = 0;
    if (n) {
        const dgx_ui_node_t *box = n->parent >= 0 ? dgx_ui_node(ui, n->parent) : NULL;
        from = box ? (down ? box->y : box->x) : (down ? ui->root_rect.y : ui->root_rect.x);
    }
    return dgx_tcl_return_int(call, near_points(ui, (down ? at.y : at.x) - from));
}

dgx_tcl_status_t dgx_ui_tcl_width(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_place(call, window, true, false);
}

dgx_tcl_status_t dgx_ui_tcl_height(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_place(call, window, true, true);
}

dgx_tcl_status_t dgx_ui_tcl_x(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_place(call, window, false, false);
}

dgx_tcl_status_t dgx_ui_tcl_y(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_place(call, window, false, true);
}

/* whether a window is itself mapped, and with above whether it is seen: every box it is in and its toplevel too */
static dgx_tcl_status_t window_mapped(dgx_tcl_call_t *call, dgx_tcl_str_t window, bool above)
{
    const dgx_ui_tcl_t  *set = call->ctx;
    dgx_ui_tcl_widget_t *w;
    if (!window_of(set, window, &w)) return no_window(call, window);
    bool mapped = true;
    if (w && w->page) mapped = w->page->under != NULL;
    else if (w && above) mapped = !dgx_ui_hidden(w->ui, w->node) && (w->ui == set->ui || w->ui->under);
    else if (w) mapped = !(dgx_ui_node(w->ui, w->node)->state.bits & DGX_UI_HIDDEN);
    return dgx_tcl_return_int(call, mapped);
}

dgx_tcl_status_t dgx_ui_tcl_ismapped(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_mapped(call, window, false);
}

dgx_tcl_status_t dgx_ui_tcl_viewable(dgx_tcl_call_t *call, dgx_tcl_str_t window)
{
    return window_mapped(call, window, true);
}

/* a page of its own: its tree, the widgets its body makes in it, the first of them its top */
dgx_tcl_status_t dgx_ui_tcl_toplevel(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_body_t body)
{
    dgx_ui_tcl_t *set = call->ctx;
    if (call->entry) {
        set->depth--;
        if (call->entry == DGX_TCL_ENTRY_CANCEL || call->code != DGX_TCL_OK) return call->code;
        return dgx_tcl_return_str(call, path.text, path.len);
    }
    if (set->depth == DGX_UI_TCL_DEPTH) return dgx_tcl_errorf(call, "boxes too deep: at most %d", DGX_UI_TCL_DEPTH);
    dgx_ui_tcl_widget_t *w = calloc(1, sizeof *w);
    if (!w) return dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    w->set   = set;
    w->node  = -1;
    w->next  = set->all;
    set->all = w;
    w->page  = calloc(1, sizeof *w->page);
    w->path  = malloc(path.len + 1);
    if (!w->page || !w->path) return drop(w), dgx_tcl_error(call, DGX_TCL_LIT("no memory"));
    memcpy(w->path, path.text, path.len + 1);
    /* its nodes in blocks, at the unit of the program's tree */
    dgx_ui_init16(w->page, NULL, 0, dgx_ui_unit16(set->ui));
    w->page->pixel_part = set->ui->pixel_part;
    if (dgx_tcl_return_instance(call, w) != DGX_TCL_OK) return drop(w), DGX_TCL_ERROR;
    w->named                = true;
    set->open[set->depth++] = w;
    return dgx_tcl_run(call, body);
}

/* a toplevel's page opened over the program's tree, as Tk's wm deiconify shows a window */
dgx_tcl_status_t dgx_ui_tcl_deiconify(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w)
{
    if (!w->page) return dgx_tcl_errorf(call, "\"%s\" is no toplevel", w->path ? w->path : "");
    if (!w->page->under && !dgx_ui_page_open(w->set->ui, w->page)) return dgx_tcl_errorf(call, "\"%s\" cannot be opened", w->path);
    return DGX_TCL_OK;
}

/* a toplevel's page closed, as Tk's wm withdraw hides a window */
dgx_tcl_status_t dgx_ui_tcl_withdraw(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *w)
{
    if (!w->page) return dgx_tcl_errorf(call, "\"%s\" is no toplevel", w->path ? w->path : "");
    withdrawn(w);
    return DGX_TCL_OK;
}

dgx_tcl_status_t dgx_ui_tcl_box_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch,
                                          bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll,
                                          uint32_t given)
{
    said_t s = {.given = spread(given, box_options, COUNT(box_options) - 2)};
    SAID_PLACE(s), SAID_HOLDER(s);
    return apply(call, self, &s);
}

dgx_tcl_status_t dgx_ui_tcl_label_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                            bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text, uint32_t given)
{
    said_t s = {.given = spread(given, label_options, COUNT(label_options)), .text = text};
    SAID_PLACE(s);
    return apply(call, self, &s);
}

dgx_tcl_status_t dgx_ui_tcl_label_cget(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_ui_tcl_option_t option)
{
    /* the one option of the enum: -text */
    return dgx_tcl_return_str(call, self->box.buf, strlen(self->box.buf));
}

dgx_tcl_status_t dgx_ui_tcl_button_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                             bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text, bool repeat,
                                             dgx_tcl_str_t image, dgx_tcl_script_t command, uint32_t given)
{
    said_t s = {.given = spread(given, button_options, COUNT(button_options)), .text = text, .repeat = repeat, .image = image, .command = command.value};
    SAID_PLACE(s);
    return apply(call, self, &s);
}

dgx_tcl_status_t dgx_ui_tcl_button_invoke(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self)
{
    return self->commanded ? dgx_tcl_script_start(call->tcl, (dgx_tcl_script_t){self->command}) : DGX_TCL_OK;
}

dgx_tcl_status_t dgx_ui_tcl_scale(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                  bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad, dgx_tcl_str_t gap, bool scroll,
                                  dgx_tcl_var_t variable, float from, float to, float resolution, dgx_tcl_callback_t command, dgx_tcl_var_t mark, bool row, bool column,
                                  uint32_t given, dgx_tcl_body_t body)
{
    said_t s = {.numbered   = true,
                .given      = spread(given, scale_options, COUNT(scale_options)),
                .variable   = variable,
                .from       = from,
                .to         = to,
                .resolution = resolution,
                .command    = command.value,
                .mark       = mark,
                .calls_back = true,
                .row        = row,
                .column     = column};
    SAID_PLACE(s), SAID_HOLDER(s);
    /* from 0 to 100 unless it says, as Tk's scale */
    if (!said(&s, O_ID)) s.given |= 1u << O_FROM | 1u << O_TO; /* a widget taken up keeps its page's */
    return make(call, DGX_UI_SLIDER, 0, path, &s, &body);
}

dgx_tcl_status_t dgx_ui_tcl_scale_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                            bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad,
                                            dgx_tcl_str_t gap, bool scroll, dgx_tcl_var_t variable, float from, float to, float resolution, dgx_tcl_callback_t command, dgx_tcl_var_t mark,
                                            uint32_t given)
{
    said_t s = {.numbered   = true,
                .given      = spread(given, scale_options, COUNT(scale_options) - 2),
                .variable   = variable,
                .from       = from,
                .to         = to,
                .resolution = resolution,
                .command    = command.value,
                .mark       = mark,
                .calls_back = true};
    SAID_PLACE(s), SAID_HOLDER(s);
    return apply(call, self, &s);
}

/* a slider's value, as Tk's scale get; 0 for one of no -variable */
dgx_tcl_status_t dgx_ui_tcl_scale_get(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self)
{
    if (!counts(self)) return dgx_tcl_return_int(call, self->binding ? self->binding->value : 0);
    bool        is_whole;
    const float number = number_shown(self, &is_whole);
    return is_whole ? dgx_tcl_return_int(call, steps_nearest(number)) : dgx_tcl_return_float(call, number);
}

/* the value set, within -from and -to, on the nearest step of a scale that counts, into the -variable, as Tk's scale set */
dgx_tcl_status_t dgx_ui_tcl_scale_set(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, float value)
{
    if (!self->binding) return dgx_tcl_error(call, DGX_TCL_LIT("the scale has no -variable"));
    const dgx_ui_widget_t    *v     = &self->widget;
    const dgx_ui_tcl_steps_t *steps = self->steps;
    const int32_t             asked = steps_nearest(counts(self) ? (value - steps->from) / steps->step : value);
    const int32_t             held  = asked < v->min ? v->min : asked > v->max ? v->max : asked;
    if (counts(self)) return write_number(call->tcl, self->binding->var, number_of(steps, held), steps->parts == 1);
    return dgx_tcl_var_set_int(call->tcl, self->binding->var, held);
}

dgx_tcl_status_t dgx_ui_tcl_radiobutton(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch,
                                        bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text, dgx_tcl_var_t variable, int32_t value,
                                        dgx_tcl_script_t command, uint32_t given)
{
    said_t s = {.given = spread(given, radiobutton_options, COUNT(radiobutton_options)), .text = text, .variable = variable, .number = value, .command = command.value};
    SAID_PLACE(s);
    return make(call, DGX_UI_RADIO, 0, path, &s, NULL);
}

dgx_tcl_status_t dgx_ui_tcl_radiobutton_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                                  bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t text,
                                                  dgx_tcl_var_t variable, int32_t value, dgx_tcl_script_t command, uint32_t given)
{
    said_t s = {.given = spread(given, radiobutton_options, COUNT(radiobutton_options)), .text = text, .variable = variable, .number = value, .command = command.value};
    SAID_PLACE(s);
    return apply(call, self, &s);
}

/* its -value written into its -variable, as Tk's radiobutton select: the group shows it chosen */
dgx_tcl_status_t dgx_ui_tcl_radiobutton_select(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self)
{
    if (!self->binding) return dgx_tcl_error(call, DGX_TCL_LIT("the radiobutton has no -variable"));
    return dgx_tcl_var_set_int(call->tcl, self->binding->var, self->widget.step);
}

/* ---- charts ---- */

/* a chart's block: its values, its chart and its series; after it the values of each series, then their names and
   units, each ended by 0 */
typedef struct {
    dgx_ui_chart_data_t   data;
    dgx_ui_chart_t        chart;
    dgx_ui_chart_series_t series[DGX_UI_CHART_MOST];
} chart_block_t;

static const char *const series_options[] = {"-name", "-kind", "-area", "-right", "-hidden", "-decimals", "-unit"};
static const char *const series_kinds[]   = {"line", "curve", "bars"};

/* a series's options read from its list into *out; the bytes of its name and unit added to *bytes, and written at
   strings + the bytes before when strings is given */
static dgx_tcl_status_t series_of(dgx_tcl_call_t *call, dgx_tcl_value_t value, int number, dgx_ui_chart_series_t *out, size_t *bytes, char *strings)
{
    dgx_tcl_list_t one;
    if (dgx_tcl_value_list(call, value, &one) != DGX_TCL_OK) return DGX_TCL_ERROR;
    const size_t words = dgx_tcl_list_count(one);
    if (words % 2) return dgx_tcl_errorf(call, "-series: series %d: an option with no value", number);
    *out = (dgx_ui_chart_series_t){0};
    for (size_t at = 0; at < words; at += 2) {
        dgx_tcl_str_t option, text;
        if (dgx_tcl_value_str(call, dgx_tcl_list_item(one, at), &option) != DGX_TCL_OK) return DGX_TCL_ERROR;
        int o = 0;
        while (o < COUNT(series_options) && !(strlen(series_options[o]) == option.len && memcmp(series_options[o], option.text, option.len) == 0)) ++o;
        if (o == COUNT(series_options))
            return dgx_tcl_errorf(call, "-series: bad option \"%s\": must be -name, -kind, -area, -right, -hidden, -decimals or -unit", option.text);
        const dgx_tcl_value_t v = dgx_tcl_list_item(one, at + 1);
        bool                  truth;
        int32_t               number_said;
        switch (o) {
        case 0: /* -name, -unit: copied, as the list may go */
        case 6:
            if (dgx_tcl_value_str(call, v, &text) != DGX_TCL_OK) return DGX_TCL_ERROR;
            if (strings) memcpy(strings + *bytes, text.text, text.len + 1), *(o == 0 ? &out->name : &out->unit) = strings + *bytes;
            *bytes += text.len + 1;
            break;
        case 1: {
            if (dgx_tcl_value_str(call, v, &text) != DGX_TCL_OK) return DGX_TCL_ERROR;
            int kind = 0;
            while (kind < COUNT(series_kinds) && !(strlen(series_kinds[kind]) == text.len && memcmp(series_kinds[kind], text.text, text.len) == 0)) ++kind;
            if (kind == COUNT(series_kinds)) return dgx_tcl_errorf(call, "-series: bad kind \"%s\": must be line, curve or bars", text.text);
            out->kind = (uint8_t)kind; /* DGX_CHART_LINE, _CURVE, _BARS in this order */
            break;
        }
        case 2:
        case 3:
        case 4:
            if (dgx_tcl_value_bool(call, v, &truth) != DGX_TCL_OK) return DGX_TCL_ERROR;
            if (truth) out->flags |= (uint8_t)(o == 2 ? DGX_CHART_AREA : o == 3 ? DGX_CHART_RIGHT : DGX_CHART_HIDDEN);
            break;
        case 5:
            if (dgx_tcl_value_int(call, v, &number_said) != DGX_TCL_OK) return DGX_TCL_ERROR;
            if (number_said < 0 || number_said > 9) return dgx_tcl_error(call, DGX_TCL_LIT("-series: -decimals from 0 to 9"));
            out->decimals = (uint8_t)number_said;
            break;
        }
    }
    return DGX_TCL_OK;
}

/* the block of a chart of count places and the series of the list, its values empty; NULL with the error set */
static chart_block_t *chart_made(dgx_tcl_call_t *call, int32_t count, dgx_tcl_list_t series)
{
    const size_t n = dgx_tcl_list_count(series);
    if (n < 1 || n > DGX_UI_CHART_MOST) return dgx_tcl_errorf(call, "-series: 1 to %d series", DGX_UI_CHART_MOST), NULL;
    if (count < 1 || count > CHART_MOST_PLACES) return dgx_tcl_errorf(call, "-count: 1 to %d places", CHART_MOST_PLACES), NULL;
    /* checked and their strings counted, then laid */
    dgx_ui_chart_series_t read;
    size_t                bytes = 0;
    for (size_t k = 0; k < n; ++k)
        if (series_of(call, dgx_tcl_list_item(series, k), (int)k + 1, &read, &bytes, NULL) != DGX_TCL_OK) return NULL;
    const size_t   values = n * (size_t)count * sizeof(int32_t);
    chart_block_t *b      = calloc(1, sizeof *b + values + bytes);
    if (!b) return dgx_tcl_error(call, DGX_TCL_LIT("no memory")), NULL;
    int32_t *place   = (int32_t *)(b + 1);
    char    *strings = (char *)place + values;
    bytes            = 0;
    for (size_t k = 0; k < n; ++k) {
        series_of(call, dgx_tcl_list_item(series, k), (int)k + 1, &b->series[k], &bytes, strings);
        b->data.values[k] = place + k * (size_t)count;
        for (int32_t at = 0; at < count; ++at) b->data.values[k][at] = DGX_CHART_GAP;
    }
    b->data.count    = (uint16_t)count;
    b->chart         = (dgx_ui_chart_t){.series = b->series, .series_count = (uint8_t)n, .data = &b->data};
    return b;
}

dgx_tcl_status_t dgx_ui_tcl_chart(dgx_tcl_call_t *call, dgx_tcl_str_t path, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch, bool hidden,
                                  bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, int32_t count, dgx_tcl_list_t series,
                                  dgx_ui_tcl_mode_t mode, int32_t step, int32_t from, int32_t to, uint32_t given)
{
    said_t s = {.given = spread(given, chart_options, COUNT(chart_options)), .step = step, .from = from, .to = to};
    SAID_PLACE(s);
    s.mode = mode == DGX_UI_TCL_MODE_SWEEP ? DGX_CHART_SWEEP : DGX_CHART_SHIFT, s.count = count;
    if (said(&s, O_ID)) { /* a page's chart: its series the page's, its values given -count places */
        if (said(&s, O_SERIES)) return dgx_tcl_error(call, DGX_TCL_LIT("-series: a chart taken up by -id has its page's series"));
        s.taking_chart = true;
        return make(call, DGX_UI_OWN, 0, path, &s, NULL);
    }
    if (!said(&s, O_SERIES)) return dgx_tcl_error(call, DGX_TCL_LIT("a chart needs its -series"));
    chart_block_t *b = chart_made(call, count, series);
    if (!b) return DGX_TCL_ERROR;
    b->data.mode   = (uint8_t)s.mode;
    s.chart        = b, s.charted = &b->chart;
    s.default_look = look_named(((dgx_ui_tcl_t *)call->ctx)->appearance, "chart", 5);
    if (!s.default_look) s.default_look = &dgx_ui_look_chart;
    return make(call, DGX_UI_OWN, 0, path, &s, NULL);
}

dgx_tcl_status_t dgx_ui_tcl_chart_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest, bool stretch,
                                            bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, int32_t step,
                                            int32_t from, int32_t to, uint32_t given)
{
    said_t s = {.given = spread(given, chart_configure_options, COUNT(chart_configure_options)), .step = step, .from = from, .to = to};
    SAID_PLACE(s);
    return apply(call, self, &s);
}

/* the chart of a widget of the command chart, made by the script or taken up of a page */
static const dgx_ui_chart_t *chart_of(const dgx_ui_tcl_widget_t *w)
{
    return w->chart ? w->widget.own : NULL;
}

/* word at of a list of values, {} a place with no value; false with the error set */
static bool place_of(dgx_tcl_call_t *call, dgx_tcl_list_t values, size_t at, int32_t *value)
{
    dgx_tcl_str_t text;
    if (dgx_tcl_value_str(call, dgx_tcl_list_item(values, at), &text) != DGX_TCL_OK) return false;
    *value = DGX_CHART_GAP;
    return !text.len || dgx_tcl_list_int(call, values, at, value) == DGX_TCL_OK;
}

dgx_tcl_status_t dgx_ui_tcl_chart_push(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_list_t values)
{
    const dgx_ui_chart_t *c = chart_of(self);
    if (!c) return dgx_tcl_error(call, DGX_TCL_LIT("no chart"));
    const size_t n = dgx_tcl_list_count(values);
    if (n != c->series_count) return dgx_tcl_errorf(call, "push: %d values for %d series", (int)n, (int)c->series_count);
    int32_t now[DGX_UI_CHART_MOST] = {DGX_CHART_GAP, DGX_CHART_GAP, DGX_CHART_GAP, DGX_CHART_GAP};
    for (size_t k = 0; k < n; ++k) {
        if (!place_of(call, values, k, &now[k])) return DGX_TCL_ERROR;
    }
    dgx_ui_chart_push(c->data, now);
    return DGX_TCL_OK;
}

/* element at of a vector of numbers, counted row by row; a float loses its fraction, one past an integer is the last
   there is and one that is no number a place with no value */
static int32_t element_of(const dgx_tcl_vector_t *v, uint32_t at)
{
    if (v->stride != v->width) at = at / v->width * v->stride + at % v->width; /* a part of wider rows */
    switch (v->kind) {
    case DGX_TCL_VECTOR_INT8:
        return ((const int8_t *)v->data)[at];
    case DGX_TCL_VECTOR_UINT8:
        return ((const uint8_t *)v->data)[at];
    case DGX_TCL_VECTOR_INT16:
        return ((const int16_t *)v->data)[at];
    case DGX_TCL_VECTOR_FLOAT: {
        const float f = ((const float *)v->data)[at];
        return f != f ? DGX_CHART_GAP : f >= 2147483648.0f ? INT32_MAX : f <= -2147483648.0f ? -INT32_MAX : (int32_t)f;
    }
    default:
        return ((const int32_t *)v->data)[at];
    }
}

/* weak: a program whose scripts have no vector and which lends none is built without DGX's vectors */
#pragma weak dgx_tcl_vector_vector_type

dgx_tcl_status_t dgx_ui_tcl_chart_values(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, int32_t series, dgx_tcl_value_t values)
{
    const dgx_ui_chart_t *c = chart_of(self);
    if (!c) return dgx_tcl_error(call, DGX_TCL_LIT("no chart"));
    if (series < 0 || series >= c->series_count) return dgx_tcl_errorf(call, "values: no series %d: they are 0 to %d", (int)series, c->series_count - 1);
    dgx_ui_chart_data_t *data = c->data;
    dgx_tcl_list_t       list;
    if (dgx_tcl_value_list(call, values, &list) != DGX_TCL_OK) return DGX_TCL_ERROR;
    size_t n = dgx_tcl_list_count(list);
    /* the name of a vector is a list of one word */
    void                   *object;
    const dgx_tcl_vector_t *vector = NULL;
    if (n == 1 && &dgx_tcl_vector_vector_type && dgx_tcl_value_ref(call, values, &dgx_tcl_vector_vector_type, &object) == DGX_TCL_OK)
        vector = object, n = vector->count;
    if (vector && vector->kind >= DGX_TCL_VECTOR_RGB565) return dgx_tcl_error(call, DGX_TCL_LIT("the values of a chart are numbers, not colors"));
    if (n != data->count) return dgx_tcl_errorf(call, "%u values to a chart of %d places", (unsigned)n, (int)data->count);
    /* every word of a list read first: one that is no number leaves the values as they were */
    int32_t value;
    for (size_t at = 0; !vector && at < n; ++at)
        if (!place_of(call, list, at, &value)) return DGX_TCL_ERROR;
    for (size_t at = 0; at < n; ++at) {
        if (vector) value = element_of(vector, (uint32_t)at);
        else place_of(call, list, at, &value);
        data->values[series][(data->first + at) % n] = value;
    }
    dgx_ui_chart_changed(data, 0, data->count);
    return DGX_TCL_OK;
}

dgx_tcl_status_t dgx_ui_tcl_chart_clear(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self)
{
    const dgx_ui_chart_t *c = chart_of(self);
    if (!c) return dgx_tcl_error(call, DGX_TCL_LIT("no chart"));
    dgx_ui_chart_data_t *data = c->data;
    for (int k = 0; k < c->series_count; ++k)
        for (int at = 0; at < data->count; ++at) data->values[k][at] = DGX_CHART_GAP;
    data->first = data->next = 0, data->shifted = 0;
    dgx_ui_chart_changed(data, 0, data->count);
    return DGX_TCL_OK;
}

dgx_tcl_status_t dgx_ui_tcl_checkbutton_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                                  bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_var_t variable,
                                                  dgx_tcl_script_t command, uint32_t given)
{
    said_t s = {.given = spread(given, checkbutton_options, COUNT(checkbutton_options)), .variable = variable, .command = command.value};
    SAID_PLACE(s);
    return apply(call, self, &s);
}

dgx_tcl_status_t dgx_ui_tcl_progressbar_configure(dgx_tcl_call_t *call, dgx_ui_tcl_widget_t *self, dgx_tcl_str_t width, dgx_tcl_str_t height, bool rest,
                                                  bool stretch, bool hidden, bool disabled, dgx_ui_tcl_widget_t *in, dgx_tcl_str_t id, dgx_tcl_str_t style, dgx_tcl_str_t look, dgx_tcl_str_t pad,
                                                  dgx_tcl_str_t gap, bool scroll, dgx_tcl_var_t variable, float from, float to, dgx_tcl_var_t mark, uint32_t given)
{
    said_t s = {.numbered = true, .given = spread(given, progressbar_options, COUNT(progressbar_options) - 2), .variable = variable, .from = from, .to = to, .mark = mark};
    SAID_PLACE(s), SAID_HOLDER(s);
    return apply(call, self, &s);
}

/* ---- the set ---- */

void dgx_ui_tcl_widget_free(dgx_ui_tcl_widget_t *w)
{
    /* the path let go: the widget stays in its tree, the set's till it is destroyed or the page ends */
    w->named = false;
}

dgx_tcl_status_t dgx_ui_tcl_begin(dgx_ui_tcl_t *set, dgx_tcl_t *tcl, dgx_ui_t *ui, const dgx_ui_appearance_t *appearance)
{
    const dgx_tcl_queue_t events = set->events; /* made before the interpreter, by dgx_ui_tcl_queue() */
    memset(set, 0, sizeof *set);
    set->events     = events;
    set->tcl        = tcl;
    set->ui         = ui;
    set->appearance = appearance;
    return dgx_tcl_add_commands(tcl, &dgx_ui_tcl_commands, set);
}

void dgx_ui_tcl_pictures(dgx_ui_tcl_t *set, const dgx_ui_picture_name_t *pictures, int count)
{
    set->pictures      = pictures;
    set->picture_count = count;
}

void dgx_ui_tcl_pointer(dgx_ui_tcl_t *set, int x, int y, bool down)
{
    set->pointer_x = (int16_t)x, set->pointer_y = (int16_t)y, set->pointer_down = down;
}

void dgx_ui_tcl_end(dgx_ui_tcl_t *set)
{
    for (dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        if (x->page) withdrawn(x);
    for (dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        if (x->named) dgx_tcl_ref_remove(set->tcl, x->path);
    /* the top one of the program's tree taken out takes the rest with it; a page goes with its toplevel */
    for (dgx_ui_tcl_widget_t *x = set->all; x; x = x->next)
        if (x->ui == set->ui && x->node >= 0 && dgx_ui_node(set->ui, x->node)->widget == &x->widget && dgx_ui_node(set->ui, x->node)->parent < 0)
            dgx_ui_remove(set->ui, x->node);
    while (set->all) drop(set->all);
    while (set->pages) { /* their widgets out of the tree with the rest: their memory let go */
        dgx_ui_tcl_page_t *page = set->pages;
        set->pages              = page->next;
        page_free(page);
    }
}
