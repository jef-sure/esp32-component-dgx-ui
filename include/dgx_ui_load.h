/*
 * dgx_ui_load.h
 *
 *  A tree of widgets made from a description in JSON, the format a builder writes: every pointer of C is a name there,
 *  found in tables the program gives by kind, and the widgets, their text boxes and strings are laid in the program's
 *  memory. A program on C constants names none of it and carries none of it.
 *
 *      static const dgx_ui_look_name_t   looks[]    = {DGX_UI_LOOK_NAME(button), DGX_UI_LOOK_NAME(slider)};
 *      static const dgx_ui_value_name_t  values[]   = {{"volume", &settings.volume}};
 *      static const dgx_ui_on_event_name_t     handlers[] = {DGX_UI_ACTION_NAME(back), {"saved", on_saved, false}};
 *      static const dgx_ui_style_name_t  styles[]   = {{"text", &style}};
 *      static int                        title;      // the label the program sets
 *      static const dgx_ui_id_name_t          ids[]      = {{"title", &title}};
 *      static const dgx_ui_load_names_t  names = {.looks = looks, .look_count = 2, .values = values, .value_count = 1,
 *                                                 .handlers = handlers, .handler_count = 2, .styles = styles,
 *                                                 .style_count = 1, .ids = ids, .id_count = 1};
 *      ...
 *      dgx_ui_load_need_t need; dgx_ui_load_error_t err;
 *      if (dgx_ui_load_need(json, len, &names, &need, &err)) {       // the bytes, the nodes, the depth
 *          void *memory = malloc(need.bytes);                           // aligned as malloc() aligns
 *          int   root   = dgx_ui_load(&page, -1, json, len, &names, memory, need.bytes, &err);
 *          if (root >= 0) dgx_ui_text_set(&page, title, "Sound");
 *      }
 *
 *  The format, version 1: one object of the keys "dgx-ui": 1, "tree": a widget, and two that may be left out: "name",
 *  the tree's name (dgx_ui_load_need_t::name), and "editor", an object the tools that edit a description keep their
 *  own things in, which the library passes over: any JSON in it, its numbers of any kind and size, its strings checked
 *  as every string is. A widget is an object of these keys, in any order, each at most once:
 *  - "kind": "box", "frame", "label", "picture", "icon", "list", "switch", "slider", "button", "input", "dropdown",
 *    "own" or "radio", as DGX_UI_BOX ... DGX_UI_RADIO; a column or a row is a box of the flag "column" or "row";
 *  - "flags": a list of "column", "row", "stretch", "swipe", "drag", "canvas", "rest", "repeat"; "state": of "hidden",
 *    "disabled";
 *  - "pad", "gap" (0..32767), "at": [x, y], "want": [w, h], "min", "max", "step", "tag" (int16): integers; "pad", "gap",
 *    and each of "at" and "want", in points or in percent, a string of at most two decimals and "%" ("50%", "-2.5%"):
 *    -128 % to 127.99 % for "at" and "want", 0 % to 127.99 % for "pad" and "gap", its DGX_UI_PERCENT_* flag set (no
 *    word of "flags" says it), the value DGX_UI_PERCENT() of it;
 *  - names of the program's tables: "look" (or null, none), "value", "picture", "style", "on", "take", and "ctx", a
 *    name of the contexts, or an integer for a handler the table says takes a number (a stepper's +5 and -5);
 *  - "text": a string, the widget's text box over it, a constant one, or of "text_size" bytes the program may write
 *    (dgx_ui_text_set()), of "lines" lines (1 by default), in the style named, the first of the table when none is;
 *  - "id": a name the program finds the widget by: the index of the widget is written to the id's place in the table,
 *    an id the table has not left as it is, so that one table serves several pages; an id of the table on two widgets
 *    is an error, one the table has not may repeat;
 *  - "children": a list of widgets, added after the widget whatever its place in the object;
 *  - "data" and "series", of a widget of "own" alone, both or neither: a chart (dgx_ui_chart.h), "data" a name of the
 *    contexts, the program's dgx_ui_chart_data_t, the widget's value its version, so no "value" beside it; "series" a
 *    list of 1 to DGX_UI_CHART_MOST objects of "name" and "unit", strings, "kind", "line", "curve" or "bars", "area",
 *    "right" and "hidden", true or false, and "decimals", 0 to 9; its look said, "chart";
 *  - "editor": an object of the editor's, as at the top, for a widget of any kind.
 *  A widget's look, when "look" is not said: none for a box, a frame and a label (the core's own), else the look the
 *  looks' table names by the kind's own word ("button" for a button), its absence an error. A key unknown, a key twice,
 *  a field of no meaning for the kind, a number out of its field or with a fraction or an exponent, a name of another
 *  character than a letter, a digit, '_', '.' or '-', or longer than 23, is an error. The top is judged in one order:
 *  a text that is not JSON; then a version that is not the integer 1; then a key of the top unknown or twice, or no
 *  "tree" (a key of the top that is no name is one unknown); then the values of the keys known. So a description of a
 *  later version is refused as one, whatever it holds, and a number of no field is told by the fault of its place. A
 *  value stands inside at most 2 * DGX_UI_LOAD_MAX_DEPTH + 2 brackets, the top's own one of them, in an editor's object as
 *  anywhere. The keys "colors", "styles" and "looks" of the top are an appearance's (dgx_ui_appearance.h), refused in a
 *  page as any key it does not know; "fonts" and "pages" are kept for a later version, refused in this one.
 *
 *  Not in a page's description: a look's parameters and colours, fonts and text styles, which are C the program names
 *  or an appearance gives (dgx_ui_appearance.h); the tree once loaded, which the program changes by the calls of
 *  dgx_ui.h as any tree.
 *
 *  A description may only name what the program listed: no number of it becomes a pointer, or an index into the
 *  program's memory, that the program did not give. So an integer "ctx" goes only to a handler that takes a number, an
 *  icon's range and a switch's or a radio's two pictures stay within the count the pictures' table gives, and the
 *  tables say what may be reached. The text may come from a file or over the air: nothing is read past len (it need
 *  not end in 0), the depth is at most DGX_UI_LOAD_MAX_DEPTH, the stack a load takes is the same however deep the text,
 *  and the whole is checked before the first widget is added: on an error the tree is as it was. Two tasks may load at
 *  once, each into its own tree. The text may be freed after the load; the memory may not, while the widgets are in
 *  the tree.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "dgx_ui.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"

#ifdef __cplusplus
// @formatter:off
extern "C" {
// @formatter:on
#endif

/** The deepest a description nests its widgets: the root at 1; the most ids a table may hold. */
enum { DGX_UI_LOAD_MAX_DEPTH = 24, DGX_UI_LOAD_MAX_IDS = 256 };

/** A name of a table and what it stands for. Each table is the program's, a constant. */
typedef struct dgx_ui_look_name_t {
    const char          *name;
    const dgx_ui_look_t *look;
} dgx_ui_look_name_t;
typedef struct dgx_ui_value_name_t {
    const char *name;
    int32_t    *value;
} dgx_ui_value_name_t;
typedef struct dgx_ui_picture_name_t {
    const char             *name;
    const dgx_ui_picture_t *picture; ///< one, or the array an icon, a switch or a radio takes
    uint16_t                count;   ///< the pictures there; 0 or 1: one. An icon of more in its range, a switch or a radio of fewer than two, refused
} dgx_ui_picture_name_t;
typedef struct dgx_ui_style_name_t {
    const char                *name;
    const dgx_ui_text_style_t *style;
} dgx_ui_style_name_t;
/**
 * What a handler's ctx may be: a context of the program's own, as the program pairs them; a number, never read as a
 * pointer, given to it alone of an integer "ctx"; a page's tree, a context whose page is true, for the library's page
 * action; a number and nothing else, for the library's command action, a context of the program's refused. A handler of
 * the program's own (DGX_UI_CTX_OWN) is given whatever context of the program's own the description names; the loader
 * checks only a number, a page and a number alone.
 */
enum { DGX_UI_CTX_OWN = 0, DGX_UI_CTX_NUMBER = 1, DGX_UI_CTX_PAGE = 2, DGX_UI_CTX_NUMBER_ONLY = 3 };
typedef struct dgx_ui_on_event_name_t {
    const char *name;
    void (*on_event)(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
    uint8_t ctx_kind; ///< DGX_UI_CTX_*: what a widget's "ctx" may be with it
} dgx_ui_on_event_name_t;
typedef struct dgx_ui_take_name_t {
    const char *name;
    bool (*take)(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);
} dgx_ui_take_name_t;
typedef struct dgx_ui_context_name_t {
    const char *name;
    void       *ctx;  ///< a page's tree, or anything of the program's
    bool        page; ///< ctx is a page's tree, a dgx_ui_t: the context DGX_UI_ACTION_NAME(page) takes
} dgx_ui_context_name_t;
/** A widget the program finds: its index written to *index by the load, when the description has the id. */
typedef struct dgx_ui_id_name_t {
    const char *name;
    int        *index;
} dgx_ui_id_name_t;

/** A look of the library by its own word: DGX_UI_LOOK_NAME(slider) is {"slider", &dgx_ui_look_slider}. */
#define DGX_UI_LOOK_NAME(word) {#word, &dgx_ui_look_##word}

/**
 * An action of a button with no code of the program's, listed among the handlers as any: DGX_UI_ACTION_NAME(back)
 * goes back a page (dgx_ui_page_back() of the tree's home), DGX_UI_ACTION_NAME(page) opens the page that is the
 * button's "ctx" (a tree of the contexts' table), DGX_UI_ACTION_NAME(command) sends the button's "ctx", a number, as a
 * message to the program's queue (dgx_ui_action_command(), dgx_ui_paint.h). A program carries only those it lists.
 */
#define DGX_UI_ACTION_NAME(word) {#word, dgx_ui_action_##word, DGX_UI_ACTION_CTX_##word}
enum { DGX_UI_ACTION_CTX_back = DGX_UI_CTX_OWN, DGX_UI_ACTION_CTX_page = DGX_UI_CTX_PAGE, DGX_UI_ACTION_CTX_command = DGX_UI_CTX_NUMBER_ONLY };
void dgx_ui_action_back(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);
void dgx_ui_action_page(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);

/** The tables of a load; a table may be NULL with its count 0. */
typedef struct dgx_ui_load_names_t {
    const dgx_ui_look_name_t    *looks;
    const dgx_ui_value_name_t   *values;
    const dgx_ui_picture_name_t *pictures;
    const dgx_ui_style_name_t   *styles;
    const dgx_ui_on_event_name_t      *handlers;
    const dgx_ui_take_name_t    *takes;
    const dgx_ui_context_name_t *contexts;
    const dgx_ui_id_name_t           *ids;
    uint16_t look_count, value_count, picture_count, style_count, handler_count, take_count, context_count, id_count;
    /** Called by dgx_ui_load_need() and dgx_ui_load(), in the task that owns the tree, before the description is read,
        every load: what the tables hold made ready, the pictures of files of DGX read into theirs (dgx_ui_c makes it). Cheap
        after its first call. NULL: nothing to make ready. */
    void (*start)(void);
} dgx_ui_load_names_t;

/** What a description takes: the bytes of the memory, aligned as a pointer; the nodes of the tree; its depth. And the
    tree's name, the description's "name", empty when it has none. */
typedef struct dgx_ui_load_need_t {
    size_t bytes;
    int    nodes;
    int    depth;
    char   name[24];
} dgx_ui_load_need_t;

/** What went wrong, dgx_ui_load_error_t::code. */
enum {
    DGX_UI_LOAD_OK,
    DGX_UI_LOAD_SYNTAX,    ///< not JSON, a string not well-formed UTF-8, or a value of the wrong type for its key
    DGX_UI_LOAD_VERSION,   ///< no "dgx-ui", or one that is not the integer 1
    DGX_UI_LOAD_KEY,       ///< a key unknown, or twice in one object (name: the key)
    DGX_UI_LOAD_KIND,      ///< no kind, or one unknown (name: the word)
    DGX_UI_LOAD_FIELD,     ///< a key of no meaning for the kind, a number for "ctx" its handler takes not (name: the key)
    DGX_UI_LOAD_RANGE,     ///< a number out of its field, a fraction, an exponent; pictures fewer than the widget reads (name: the picture)
    DGX_UI_LOAD_NAME_BAD,  ///< a name of a character not allowed, or longer than 23
    DGX_UI_LOAD_UNKNOWN,   ///< a name its table has not (name: the name)
    DGX_UI_LOAD_NO_LOOK,   ///< a widget with no look said, and the looks' table names none for its kind (name: the kind)
    DGX_UI_LOAD_NO_STYLE,  ///< a text and the styles' table empty
    DGX_UI_LOAD_TOO_DEEP,  ///< nested deeper than DGX_UI_LOAD_MAX_DEPTH
    DGX_UI_LOAD_MEMORY,    ///< the memory smaller than the need, or not aligned as a pointer
    DGX_UI_LOAD_NODES,     ///< dgx_ui_add() refused (no memory for a block of nodes): what was begun removed
    DGX_UI_LOAD_ID,        ///< an id of the table on a second widget, or a table of more than DGX_UI_LOAD_MAX_IDS (name: the id)
    DGX_UI_LOAD_MISSING,   ///< what must be said was not: an appearance's colour, a look's draw or its colour, a style's fonts; a chart's "data" or "series" (name: it)
};

/** An error: its code, where in the text (the byte), and the name or the key it is about, when there is one, its first
    23 bytes ending on a whole character. */
typedef struct dgx_ui_load_error_t {
    int  code;
    int  offset;
    char name[24];
} dgx_ui_load_error_t;

/**
 * @brief The description checked whole, and what it takes. False: an error, in err.
 */
bool dgx_ui_load_need(const char *json, size_t len, const dgx_ui_load_names_t *names, dgx_ui_load_need_t *need, dgx_ui_load_error_t *err);

/**
 * @brief The description's tree added under parent (-1: as the tree's root), its widgets laid in memory of size bytes.
 * @return The index of its widget at the top; -1 on an error, in err, the tree as it was.
 */
int dgx_ui_load(dgx_ui_t *ui, int parent, const char *json, size_t len, const dgx_ui_load_names_t *names, void *memory, size_t size, dgx_ui_load_error_t *err);

#ifdef __cplusplus
// @formatter:off
}
// @formatter:on
#endif
