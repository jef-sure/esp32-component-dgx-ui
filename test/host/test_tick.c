/*
 * The ticks of widgets, dgx_ui_tick(): told DGX_UI_EVENT_TICK by dgx_ui_time(), the first at the next step, then each
 * when its time comes; dgx_ui_wake() gives the next, the least of all; once after a stall, no burst. A tree with none:
 * nothing kept, no time asked. A widget removed: its tick let go, a widget put in its slot later not told. The same tick
 * given again moves to the widget given. A widget of a page over home ticks by home's dgx_ui_time(), and home's under it
 * too. An on_event() that removes its own widget at its tick. Refused: no widget there, a period of 0. A constant text
 * set: unchanged, and the tree's warning given once. A description's
 * "tick_ms" loaded: told as given; 0, past the most, and a string refused in the loader's words, every kind taking it.
 */
#include <string.h>

#include "check.h"
#include "dgx_ui.h"
#include "dgx_ui_load.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"

enum { MOST = 8 };

static int  told[MOST];  /* the ticks told, by the widget's tag */
static int  other_told;  /* anything else told */
static bool remove_self; /* the next tick of the widget of tag 3 removes it */

static void on_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) {
        ++other_told;
        return;
    }
    ++told[node->widget->tag];
    if (remove_self && node->widget->tag == 3) remove_self = false, dgx_ui_remove(ui, i);
}

static const dgx_ui_widget_t root_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN};
static const dgx_ui_widget_t a_w = {.kind = DGX_UI_BOX, .tag = 1, .on_event = on_event};
static const dgx_ui_widget_t b_w = {.kind = DGX_UI_BOX, .tag = 2, .on_event = on_event};
static const dgx_ui_widget_t c_w = {.kind = DGX_UI_BOX, .tag = 3, .on_event = on_event};
static const dgx_ui_widget_t d_w = {.kind = DGX_UI_BOX, .tag = 4, .on_event = on_event};

static uint32_t wake(const dgx_ui_t *ui, uint32_t now)
{
    return dgx_ui_wake(NULL, ui, now);
}

static int count_ticks(const dgx_ui_t *ui)
{
    int n = 0;
    for (const dgx_ui_tick_t *t = ui->ticks; t; t = t->next) ++n;
    return n;
}

static void handler_on(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_TICK) ++told[5];
}

static dgx_ui_t closed, *home_of_closed;
static void    *closed_memory;

static void on_close(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    dgx_ui_page_back(home_of_closed);
    dgx_ui_free(&closed);
    free(closed_memory), closed_memory = NULL;
}

static dgx_ui_tick_t again_tick;
static int           again_told;

static void on_again(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_TICK && ++again_told < 1000) dgx_ui_tick(ui, i, &again_tick, 100);
}
static const dgx_ui_widget_t again_w = {.kind = DGX_UI_BOX, .on_event = on_again};

int main(void)
{
    dgx_ui_node_t nodes[16], page_nodes[4];
    dgx_ui_t      ui, page;

    /* a tree of no tick: nothing kept, no time asked */
    dgx_ui_init(&ui, nodes, 16, 1);
    const int root = dgx_ui_add(&ui, -1, &root_w), a = dgx_ui_add(&ui, root, &a_w), b = dgx_ui_add(&ui, root, &b_w);
    dgx_ui_time(&ui, 0);
    CHECK(!ui.ticks && wake(&ui, 0) == DGX_UI_WAKE_NONE);

    /* refused: no widget there, a period of 0 */
    dgx_ui_tick_t ta, tb, tc, td;
    CHECK(!dgx_ui_tick(&ui, 9, &ta, 1000) && !dgx_ui_tick(&ui, a, &ta, 0) && !ui.ticks);

    /* two ticks: told at the next step, then each when its time comes; the wait the least of them */
    CHECK(dgx_ui_tick(&ui, a, &ta, 1000) && dgx_ui_tick(&ui, b, &tb, 250) && count_ticks(&ui) == 2);
    CHECK(told[1] == 0 && told[2] == 0);
    dgx_ui_time(&ui, 100);
    CHECK(told[1] == 1 && told[2] == 1);
    CHECK(wake(&ui, 100) == 250 && wake(&ui, 300) == 50 && wake(&ui, 400) == 0);
    dgx_ui_time(&ui, 349);
    CHECK(told[1] == 1 && told[2] == 1);
    dgx_ui_time(&ui, 350);
    CHECK(told[2] == 2 && wake(&ui, 350) == 250);
    /* a stall past several periods: once, the next a period on */
    dgx_ui_time(&ui, 1700);
    CHECK(told[1] == 2 && told[2] == 3 && wake(&ui, 1700) == 250);
    CHECK(other_told == 0);

    /* a widget removed: its tick let go; one put in its slot later not told */
    dgx_ui_remove(&ui, a);
    CHECK(count_ticks(&ui) == 1);
    const int c = dgx_ui_add(&ui, root, &c_w);
    CHECK(c == a);
    ta.i = (int16_t)c; /* a tick held after its widget went: not told for the widget in its slot */
    ta.next = ui.ticks, ui.ticks = &ta;
    dgx_ui_time(&ui, 3000);
    CHECK(told[1] == 2 && told[3] == 0 && told[2] == 4);
    dgx_ui_remove(&ui, b); /* the pruning drops the stranger too */
    CHECK(count_ticks(&ui) == 0 && (dgx_ui_time(&ui, 3001), !ui.tick_waits) && wake(&ui, 3001) == DGX_UI_WAKE_NONE);

    /* the same tick given again moves to the widget given */
    CHECK(dgx_ui_tick(&ui, c, &tc, 500));
    const int d = dgx_ui_add(&ui, root, &d_w);
    CHECK(dgx_ui_tick(&ui, d, &tc, 500) && count_ticks(&ui) == 1);
    dgx_ui_time(&ui, 4000);
    CHECK(told[3] == 0 && told[4] == 1);

    /* a page over home: its widget ticks by home's dgx_ui_time(), and home's under it */
    dgx_ui_init(&page, page_nodes, 4, 1);
    const int proot = dgx_ui_add(&page, -1, &root_w), pc = dgx_ui_add(&page, proot, &c_w);
    CHECK(dgx_ui_tick(&page, pc, &td, 300));
    CHECK(dgx_ui_page_open(&ui, &page));
    dgx_ui_time(&ui, 4100);
    CHECK(told[3] == 1 && told[4] == 1 && wake(&ui, 4100) == 300);
    dgx_ui_time(&ui, 4500);
    CHECK(told[3] == 2 && told[4] == 2);
    /* its on_event() removes its own widget at its tick: nothing told after, the tick let go */
    remove_self = true;
    dgx_ui_time(&ui, 4800);
    CHECK(told[3] == 3 && (!dgx_ui_node(&page, pc) || !dgx_ui_node(&page, pc)->widget) && count_ticks(&page) == 0);
    dgx_ui_time(&ui, 5100);
    CHECK(told[3] == 3);
    dgx_ui_page_back(&ui);
    dgx_ui_free(&page);
    dgx_ui_free(&ui);
    CHECK(!ui.ticks && !ui.tick_waits);

    /* an on_event() that closes its loaded page and frees its memory at its tick: nothing of it read after. One that gives
       its tick anew at each: told once a step, no endless step. A period past the most refused */
    static const dgx_ui_on_event_name_t closing[]     = {{"close", on_close, DGX_UI_CTX_OWN}};
    static const dgx_ui_load_names_t    close_names   = {.handlers = closing, .handler_count = 1};
    const char *loaded = "{\"dgx-ui\": 1, \"tree\": {\"kind\": \"box\", \"on_event\": \"close\", \"tick_ms\": 100}}";
    dgx_ui_load_error_t close_err;
    dgx_ui_load_need_t  close_need;
    dgx_ui_init(&ui, nodes, 16, 1), dgx_ui_init(&closed, page_nodes, 4, 1), home_of_closed = &ui;
    dgx_ui_add(&ui, -1, &root_w);
    CHECK(dgx_ui_load_need(loaded, strlen(loaded), &close_names, &close_need, &close_err));
    closed_memory = malloc(close_need.bytes);
    CHECK(dgx_ui_load(&closed, -1, loaded, strlen(loaded), &close_names, closed_memory, close_need.bytes, &close_err) == 0 && dgx_ui_page_open(&ui, &closed));
    dgx_ui_time(&ui, 10);
    CHECK(!closed_memory && !ui.popup);
    dgx_ui_free(&ui);
    dgx_ui_init(&ui, nodes, 16, 1);
    CHECK(dgx_ui_tick(&ui, dgx_ui_add(&ui, -1, &again_w), &again_tick, 100));
    dgx_ui_time(&ui, 10);
    CHECK(again_told == 1);
    CHECK(!dgx_ui_tick(&ui, 0, &again_tick, 0x80000000u));
    dgx_ui_free(&ui);

    /* a text of a string constant set: nothing changes, and the tree says so once */
    static dgx_ui_textbox_t      constant = DGX_UI_TEXT_CONST("12:00", 1, NULL);
    static const dgx_ui_widget_t clock_w  = {.kind = DGX_UI_LABEL, .text = &constant};
    dgx_ui_init(&ui, nodes, 16, 1);
    const int clock = dgx_ui_add(&ui, -1, &clock_w);
    CHECK(!ui.told_constant && !dgx_ui_text_set(&ui, clock, "12:01") && ui.told_constant && !strcmp(constant.buf, "12:00"));
    dgx_ui_free(&ui);

    /* a description's "tick_ms": loaded and told; refused out of its range or of another type, every kind taking it */
    static const dgx_ui_on_event_name_t handlers[] = {{"beat", handler_on, DGX_UI_CTX_OWN}};
    static const dgx_ui_load_names_t    names      = {.handlers = handlers, .handler_count = 1};
    static uint8_t                      memory[1024] __attribute__((aligned(8)));
    const char *json = "{\"dgx-ui\": 1, \"tree\": {\"kind\": \"box\", \"children\": [{\"kind\": \"box\", \"on_event\": \"beat\", \"tick_ms\": 2000}]}}";
    dgx_ui_load_error_t err;
    dgx_ui_init(&ui, nodes, 16, 1);
    CHECK(dgx_ui_load(&ui, -1, json, strlen(json), &names, memory, sizeof memory, &err) == 0 && count_ticks(&ui) == 1);
    dgx_ui_time(&ui, 10);
    CHECK(told[5] == 1 && wake(&ui, 10) == 2000);
    dgx_ui_time(&ui, 2010);
    CHECK(told[5] == 2);
    dgx_ui_free(&ui);
    static const char *const refused[] = {"0", "2147483648", "-5", "\"1000\"", "1.5"};
    for (int k = 0; k < 5; ++k) {
        char text[160];
        snprintf(text, sizeof text, "{\"dgx-ui\": 1, \"tree\": {\"kind\": \"box\", \"tick_ms\": %s}}", refused[k]);
        dgx_ui_load_need_t need;
        CHECK(!dgx_ui_load_need(text, strlen(text), &names, &need, &err) && (err.code == DGX_UI_LOAD_RANGE || err.code == DGX_UI_LOAD_SYNTAX));
    }
    static const char *const kinds[] = {"box", "frame", "picture", "icon", "own"};
    for (int k = 0; k < 5; ++k) {
        char text[160];
        snprintf(text, sizeof text, "{\"dgx-ui\": 1, \"tree\": {\"kind\": \"%s\", \"look\": null, \"tick_ms\": 2147483647}}", kinds[k]);
        dgx_ui_load_need_t need;
        CHECK(dgx_ui_load_need(text, strlen(text), &names, &need, &err));
    }
    CHECK_DONE();
}
