/*
 * dgx_ui_tcl.h
 *
 *  A page of dgx-ui written in the Tcl of DGX, as Tk writes its widgets: the commands of src/tcl/dgx_ui_cmds.tcmd. A
 *  box's children are made in its body, its last word; a widget the script speaks to has a path, its first word, and
 *  the path is then a command of the widget:
 *
 *      row -pad 12 -gap 8 {
 *          label -text Room
 *          label .room -text 21.5°
 *          button -text + -repeat -command {step 5}
 *      }
 *      .room configure -text 22.0°
 *
 *  The program gives the tree, which the script's first widget becomes the root of, and the appearance whose styles
 *  and looks -style and -look name:
 *
 *      static dgx_ui_tcl_t page_tcl;
 *      dgx_ui_tcl_begin(&page_tcl, &tcl, &ui, &look_appearance);   // before the module that makes the page starts
 *      ...
 *      dgx_ui_tcl_end(&page_tcl);                                  // the tree emptied, before dgx_tcl_deinit()
 *
 *  Each widget lives in memory of its own, taken by malloc() when the script makes it and freed when it is destroyed
 *  or the page ends. A widget's -variable is a global variable of the scripts: the script writes it and the widget
 *  shows it at the next paint, the finger writes it and its -command runs.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "dgx_tcl.h"
#include "dgx_ui.h"
#include "dgx_ui_appearance.h"
#include "dgx_ui_load.h"
#include "dgx_ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The boxes whose bodies may run one inside another. */
#define DGX_UI_TCL_DEPTH 16

typedef struct dgx_ui_tcl_t dgx_ui_tcl_t;

/** A global variable of the scripts that widgets show: the place of their value, which all of them share, as the radios
    of a group share theirs. The set's own. */
typedef struct dgx_ui_tcl_binding_t {
    struct dgx_ui_tcl_binding_t *next;
    dgx_ui_tcl_t                *set;
    dgx_tcl_var_t                var;   ///< kept and watched while a widget shows it
    int32_t                      value; ///< where the widgets' value points; of a fraction the nearest whole number
    float                        number; ///< the variable's value as it is, for the widgets that count steps
    bool                         known; ///< the variable has a number: without one a mark of it is not shown
    int                          users; ///< the widgets that show it
    char                         name[]; ///< its name, without a leading ::
} dgx_ui_tcl_binding_t;

/** The numbers of a scale or a progressbar, -from, -to and -resolution, and how its value counts them. The set's own. */
typedef struct dgx_ui_tcl_steps_t dgx_ui_tcl_steps_t;

/** A widget a script made: what the tree points to, and what the commands keep of it. The set's own. */
typedef struct dgx_ui_tcl_widget_t {
    dgx_ui_widget_t             widget;   ///< first: the tree's pointer to it is the record's
    dgx_ui_textbox_t            box;      ///< its text box, of a widget with a text
    char                       *text;     ///< the bytes of the text box, box.size of them
    int32_t                     offset;   ///< a scrolling box's offset
    dgx_ui_tcl_binding_t       *binding;  ///< -variable; NULL when none
    dgx_ui_tcl_steps_t         *steps;    ///< a scale's or a progressbar's numbers; NULL for any other
    dgx_tcl_value_t             command;  ///< -command, a script or a callback kept; the empty string when none
    char                       *path;     ///< its path, NULL when it has none
    void                       *chart;    ///< a chart's values, series and names, one block; NULL for any other
    dgx_ui_tcl_t               *set;
    dgx_ui_t                   *ui;       ///< the tree it is in: the program's, or a toplevel's
    dgx_ui_t                   *page;     ///< a toplevel's own tree, a page opened over the program's; NULL for a widget
    struct dgx_ui_tcl_widget_t *next;     ///< the set's widgets, the last made first
    int16_t                     node;     ///< its index in the tree
    bool                        commanded; ///< it has a -command
    bool                        calls_back; ///< its -command is a callback, run with the value as its last word
    bool                        named;    ///< its path is the interpreter's, not let go yet
    bool                        doomed;   ///< under a widget being destroyed
    bool                        taking;   ///< being taken up from a page of JSON (-id), while its options are written
} dgx_ui_tcl_widget_t;

/** A page of JSON the command page loaded: its memory, the places of its values and where its ids lie. The set's own. */
typedef struct dgx_ui_tcl_page_t dgx_ui_tcl_page_t;

/** The commands of a tree: begun by dgx_ui_tcl_begin(), its members the set's own. */
struct dgx_ui_tcl_t {
    dgx_tcl_t                 *tcl;
    dgx_ui_t                  *ui;
    const dgx_ui_appearance_t *appearance;
    dgx_ui_tcl_widget_t       *open[DGX_UI_TCL_DEPTH]; ///< the boxes whose bodies run, the innermost last; NULL: destroyed meanwhile
    int                        depth;
    dgx_ui_tcl_widget_t       *all;
    dgx_ui_tcl_binding_t      *bindings;
    const dgx_ui_picture_name_t *pictures; ///< what -image names, dgx_ui_tcl_pictures()
    int                        picture_count;
    dgx_ui_tcl_page_t         *pages;    ///< the pages of JSON loaded, the last first
    dgx_tcl_queue_t            events;   ///< the queue of the scripts' events in the loop of dgx_ui_run(): dgx_ui_tcl_queue()
    int16_t                    pointer_x, pointer_y; ///< where the finger is, in pixels of the screen: dgx_ui_tcl_pointer()
    bool                       pointer_down;         ///< it is on the screen
    void *volatile             loop;     ///< that loop's queue while it runs; NULL: an event is lost
};

/**
 * @brief The commands added to the interpreter, to make widgets in the tree ui, styled by the appearance. Run by
 * dgx_ui_run() (its member tcl), ui and appearance may be NULL: the tree is the loop's, and so is the appearance when
 * none is given.
 *
 * @return DGX_TCL_OK, or DGX_TCL_ERROR when the interpreter would not take them (the function of errors of its
 *         configuration tells why).
 */
dgx_tcl_status_t dgx_ui_tcl_begin(dgx_ui_tcl_t *set, dgx_tcl_t *tcl, dgx_ui_t *ui, const dgx_ui_appearance_t *appearance);

/** @brief The pictures -image names, by their names: the table of the program's, as a page's description names them
    (dgx_ui_load.h). It must live as long as the set. */
void dgx_ui_tcl_pictures(dgx_ui_tcl_t *set, const dgx_ui_picture_name_t *pictures, int count);

/** @brief Where the finger is, in pixels of the screen, for winfo pointerx and pointery, and whether it is down.
    dgx_ui_run() tells it; a program with a loop of its own does beside dgx_ui_pointer(), in the task of the scripts. */
void dgx_ui_tcl_pointer(dgx_ui_tcl_t *set, int x, int y, bool down);

/** @brief The widgets the scripts made taken out of the tree and freed, their paths and variables let go. Before
    dgx_tcl_deinit(). */
void dgx_ui_tcl_end(dgx_ui_tcl_t *set);

/** @brief The release of the type of widgets: the interpreter let go of a widget's path. The widget stays in its tree. */
void dgx_ui_tcl_widget_free(dgx_ui_tcl_widget_t *w);

#ifdef __cplusplus
}
#endif
