/*
 * Two tasks, each with its own trees and paint, worked at once as two displays are: what the library keeps outside a
 * tree, the hooks its modules name at their first use and the flags of the warnings it gives once, is met by both with
 * no race. Built with ThreadSanitizer (run-test_tasks_race), which ends the run at the first race it sees. Each task,
 * round after round: its page made and painted, with a scrolling box of buttons and a scrolling box of no place (warned
 * once); a finger pressed on a button that repeats and held, then on a row and dragged; the focus moved into the box
 * and onto it; a key held by the buttons; a tick given and told; a page opened in the place named and closed by back; a
 * dropdown's list opened and its options set; a row removed; the trees freed. The first task's home has the user's idle,
 * one for the program, which comes and is woken by the input of both tasks.
 */
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "dgx_ui_dropdown.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"
#include "dgx_vscreen.h"
#include "fonts/TerminusTTFMedium12.h"

enum { WIDTH = 160, HEIGHT = 160, ROWS = 8, ROUNDS = 40 };

static const uint32_t              colors[4]  = {0x0000, 0xffff, 0x8410, 0xf800};
static const dgx_ui_font_variant_t variant[1] = {{.font = &TerminusTTFMedium12}};
static const dgx_ui_text_style_t   style      = {.fonts = variant, .count = 1};
static const dgx_ui_scroll_look_t  bar        = {.track = 2, .knob = 1, .focused = 3, .arrows = 1, .width = 4};
static const dgx_ui_look_t scroll_look = {.draw = dgx_ui_draw_scroll, .params = &bar, .fill = DGX_UI_PAPER, .behavior = &dgx_ui_scroll_behavior};
static const dgx_ui_widget_t page_root = {.kind = DGX_UI_BOX, .look = &dgx_ui_look_box};

/* a task's trees, paint and screen: nothing of one is the other's */
typedef struct {
    dgx_ui_t          home, page;
    dgx_ui_node_t     home_nodes[ROWS + 8], page_nodes[1];
    dgx_ui_widget_t   widgets[ROWS + 6];
    dgx_ui_textbox_t  boxes[ROWS + 2];
    char              texts[ROWS + 2][24];
    int32_t           offset, pick;
    int               scroller, rows[ROWS], place, dropdown;
    dgx_ui_tick_t     tick;
    dgx_ui_dropdown_t list;
    dgx_screen_t     *screen;
    dgx_ui_paint_t    paint;
    uint32_t          now;
    int               activated, ticked, rounds;
} task_t;

static task_t        tasks[2];
static dgx_ui_idle_t idle = {.after_ms = 500, .what = 7};

static void on_row(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    task_t *task = ctx;
    if (what == DGX_UI_EVENT_ACTIVATED) ++task->activated;
    if (what == DGX_UI_EVENT_TICK) ++task->ticked;
}

static int add_text(task_t *task, int parent, int k, dgx_ui_widget_t widget, const char *text)
{
    dgx_ui_textbox_init(&task->boxes[k], task->texts[k], sizeof task->texts[k], 1, &style);
    widget.text = &task->boxes[k];
    task->widgets[k + 4] = widget;
    const int i = dgx_ui_add(&task->home, parent, &task->widgets[k + 4]);
    dgx_ui_text_set(&task->home, i, text);
    return i;
}

/* home: a column of the scrolling box of ROWS buttons, the first repeating, a scrolling box of no place over a label,
   the box pages are placed on, a dropdown */
static void make(task_t *task)
{
    memset(&task->home_nodes, 0, sizeof task->home_nodes);
    task->offset = 0, task->pick = 1;
    dgx_ui_init(&task->home, task->home_nodes, ROWS + 8, 1);
    task->widgets[0] = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};
    dgx_ui_add(&task->home, -1, &task->widgets[0]);
    task->widgets[1] = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN | DGX_UI_SCROLL, .gap = 2, .want_h = 60, .value = &task->offset,
                                         .look = &scroll_look};
    task->scroller   = dgx_ui_add(&task->home, 0, &task->widgets[1]);
    for (int k = 0; k < ROWS; ++k) {
        char text[24];
        snprintf(text, sizeof text, "row %d", k);
        task->rows[k] = add_text(task, task->scroller, k, (dgx_ui_widget_t){.kind = DGX_UI_BUTTON, .flags = k ? 0 : DGX_UI_REPEAT, .want_h = 20,
                                                                            .look = &dgx_ui_look_button, .on_event = on_row, .ctx = task}, text);
    }
    task->widgets[2] = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN | DGX_UI_SCROLL, .want_h = 20, .look = &scroll_look};
    add_text(task, dgx_ui_add(&task->home, 0, &task->widgets[2]), ROWS, (dgx_ui_widget_t){.kind = DGX_UI_LABEL, .want_h = 40}, "no place");
    task->widgets[3] = (dgx_ui_widget_t){.kind = DGX_UI_BOX, .want_h = 30};
    task->place      = dgx_ui_add(&task->home, 0, &task->widgets[3]);
    task->dropdown   = add_text(task, 0, ROWS + 1, (dgx_ui_widget_t){.kind = DGX_UI_DROPDOWN, .value = &task->pick, .min = 1, .max = 3, .want_h = 16,
                                                                     .look = &dgx_ui_look_dropdown},
                                "Apple\nBanana\nCherry");
    dgx_ui_init(&task->page, task->page_nodes, 1, 1);
    dgx_ui_add(&task->page, -1, &page_root);
    dgx_ui_screen(&task->home, WIDTH, HEIGHT, 0);
}

static void finger(task_t *task, int i, int dy, bool down, bool pressed, bool released)
{
    const dgx_ui_node_t *node = dgx_ui_node(&task->home, i);
    dgx_ui_pointer(&task->home, &(dgx_ui_pointer_t){.x = (int16_t)(node->x + node->w / 2), .y = (int16_t)(node->y + node->h / 2 + dy), .down = down,
                                                    .pressed = pressed, .released = released, .ms = task->now});
}

static void paint(task_t *task)
{
    dgx_ui_paint(&task->home, &task->paint, task->now);
}

static void round_of(task_t *task)
{
    make(task);
    if (task == &tasks[0]) dgx_ui_idle(&task->home, &idle, task->now);
    paint(task);
    finger(task, task->rows[0], 0, true, true, false);
    task->now += 1000, dgx_ui_time(&task->home, task->now); /* the button repeats */
    finger(task, task->rows[0], 0, false, false, true);
    finger(task, task->rows[1], 0, true, true, false);
    finger(task, task->rows[1], -12, true, false, false); /* up first: the box takes the press */
    finger(task, task->rows[1], -12, false, false, true);
    dgx_ui_focus(&task->home, task->rows[ROWS - 1]); /* the box brings it into its view */
    dgx_ui_focus(&task->home, task->scroller);      /* a widget under it takes the focus: refused */
    dgx_ui_buttons(&task->home, 1u << 1, task->now);
    task->now += 1000, dgx_ui_time(&task->home, task->now); /* the key held repeats */
    dgx_ui_buttons(&task->home, 0, task->now);
    dgx_ui_tick(&task->home, task->rows[2], &task->tick, 10);
    task->now += 20, dgx_ui_time(&task->home, task->now);
    dgx_ui_page_place(&task->home, task->place);
    dgx_ui_page_open(&task->home, &task->page);
    paint(task);
    dgx_ui_key(&task->home, DGX_UI_KEY_BACK);
    dgx_ui_dropdown_open(&task->home, task->dropdown, &task->list, NULL, NULL);
    dgx_ui_text_set(&task->home, task->dropdown, "One\nTwo\nThree"); /* the list open hears of it */
    paint(task);
    dgx_ui_key(&task->home, DGX_UI_KEY_BACK);
    dgx_ui_remove(&task->home, task->rows[2]); /* its tick let go */
    paint(task);
    task->now += 1000, dgx_ui_time(&task->home, task->now); /* the idle comes, at home */
    dgx_ui_key(&task->home, DGX_UI_KEY_NEXT);               /* and is woken, from either task */
    task->now += 10, dgx_ui_time(&task->home, task->now);
    if (task == &tasks[0]) (void)dgx_ui_idle_for(&idle, task->now), dgx_ui_idle(&task->home, NULL, task->now); /* home's loop's */
    dgx_ui_free(&task->page), dgx_ui_free(&task->home);
    ++task->rounds;
}

static void *work(void *arg)
{
    task_t *task = arg;
    for (int round = 0; round < ROUNDS; ++round) round_of(task);
    return NULL;
}

int main(void)
{
    for (int k = 0; k < 2; ++k) {
        tasks[k].screen = dgx_vscreen_init(WIDTH, HEIGHT, 16, DgxScreenRGB);
        tasks[k].paint  = (dgx_ui_paint_t){.scr = tasks[k].screen, .colors = colors, .color_count = 4};
        tasks[k].now    = 1000;
    }
    pthread_t threads[2];
    for (int k = 0; k < 2; ++k) pthread_create(&threads[k], NULL, work, &tasks[k]);
    for (int k = 0; k < 2; ++k) pthread_join(threads[k], NULL);
    for (int k = 0; k < 2; ++k) {
        CHECK(tasks[k].rounds == ROUNDS);
        CHECK(tasks[k].activated >= 2 * ROUNDS); /* the repeating button told at its press and again when held */
        CHECK(tasks[k].ticked >= ROUNDS);
        dgx_ui_paint_free(&tasks[k].paint), tasks[k].screen->destroy(&tasks[k].screen);
    }
    CHECK_DONE();
}
