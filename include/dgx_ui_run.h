#pragma once
/*
 * dgx_ui_run.h
 *
 *  The loop a program of one tree runs, ready: the colours of its appearance packed for the screen, its page added as
 *  the root, then the loop of the task that owns the tree: the messages of its queue given to the widgets and to the
 *  program, the time, the paint, the sleep till a message comes or a widget asks for a moment. With DGX-DI, the
 *  touch read at a tick and given to the tree; the buttons too, when the program gives a function that reads them.
 *  The program's tickers send their numbers to the same queue: a widget may catch a tick, as any message, and one
 *  no widget claims goes to the program's message(). All of it static inline: a program that does not call it pays
 *  nothing, and the touch is DGX-DI's only when DGX-DI is there, as in dgx_ui_di.h.
 *
 *      dgx_ui_run(&(dgx_ui_run_t){.scr = scr, .appearance = &day_appearance, .page = home_add,
 *                                 .tickers = (const dgx_ui_run_ticker_t[]){{CLOCK, 1000}}, .ticker_count = 1,
 *                                 .message = on_message});
 *
 *  A program that wants more than one tree, a popup of its own or another order of things writes the loop itself,
 *  as examples/thin_paint and examples/controls do: this one is that loop, once. examples/hello runs by it.
 *
 *  Copyright (c) 2026 Anton Petrusevich
 *      Author: Anton Petrusevich
 */

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "dgx_ui.h"
#include "dgx_ui_appearance.h"
#include "dgx_ui_di.h"
#include "dgx_ui_msg.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_ticker.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The widgets' nodes the loop keeps when the program says none, the queue's length, the ticks of the input. */
enum { DGX_UI_RUN_NODES = 64, DGX_UI_RUN_QUEUE = 8, DGX_UI_RUN_INPUT_MS = 15, DGX_UI_RUN_TICKERS = 8 };

/** The number of the loop's own tick of the input: a number of the program's is any other. */
#define DGX_UI_RUN_INPUT INT_MIN

#if __has_include("dgx_di.h")
typedef dgx_di_pointer_t     dgx_ui_run_pointer_t;  ///< DGX-DI's pointer, the touch
typedef dgx_ui_di_gestures_t dgx_ui_run_gestures_t; ///< the gestures of its touch that are the program's
#else
typedef void dgx_ui_run_pointer_t;  ///< no DGX-DI: no touch, the field left NULL
typedef void dgx_ui_run_gestures_t; ///< no DGX-DI: none
#endif

/** @brief A ticker of the program's: its number sent to the loop's queue every so many ms. */
typedef struct dgx_ui_run_ticker_t {
    int      what;      ///< the program's number of its message; not DGX_UI_RUN_INPUT
    uint32_t period_ms; ///< every so many ms
} dgx_ui_run_ticker_t;

/** @brief What the loop runs: the program's, every field but scr and page left 0 when it wants none. */
typedef struct dgx_ui_run_t {
    dgx_screen_t              *scr;         ///< the screen the tree is drawn on
    const dgx_ui_appearance_t *appearance;  ///< made by dgx_ui_appearance(): its colours packed for scr; NULL: colors
    const uint32_t            *colors;      ///< the painter's table, packed by the program, when no appearance
    int                        color_count; ///< its size
    int (*page)(dgx_ui_t *ui, int parent);  ///< made by dgx_ui_tree(), <name>_add: the page, added as the root
    int                        nodes;       ///< the widgets the tree may hold; 0: DGX_UI_RUN_NODES
    int                        unit;        ///< pixels a point; 0: 1
    int                        unit16;      ///< a point in sixteenths of a pixel, for a page that grows by a fraction with
                                            ///< its fonts in points (dgx_ui_init16()); 0: unit
    dgx_ui_run_pointer_t      *pointer;     ///< with DGX-DI, the touch read at each tick of the input; NULL: none
    int                        mm_w, mm_h;  ///< the display's size in mm, for the gestures of the touch
    uint32_t (*buttons)(void *ctx);         ///< the buttons held, DGX_UI_GAMEPAD_*, read at each tick; NULL: none
    uint32_t                   input_ms;    ///< the tick of the input; 0: DGX_UI_RUN_INPUT_MS
    const dgx_ui_run_ticker_t *tickers;     ///< the program's tickers, started with the loop
    int                        ticker_count; ///< at most DGX_UI_RUN_TICKERS
    /** After the page is added and before the first paint: the texts set, the program's own tickers started on the
        loop's queue, the queue given to the tasks that send to it. */
    void (*started)(dgx_ui_t *ui, QueueHandle_t queue, void *ctx);
    /** A message no widget claimed, a tick of the program's tickers too, in the loop's task, where a widget may be
        changed. false: the loop ends, and dgx_ui_run() returns. */
    bool (*message)(dgx_ui_t *ui, const dgx_ui_msg_t *msg, void *ctx);
    /** With DGX-DI, the gestures of the touch that are the program's: a swipe from an edge, a long press on no widget. */
    void (*gestures)(dgx_ui_t *ui, const dgx_ui_run_gestures_t *g, void *ctx);
    void *ctx;             ///< the program's, given to every function above
    int   queue_length;    ///< the messages the queue holds; 0: DGX_UI_RUN_QUEUE
} dgx_ui_run_t;

/** @brief The time of the loop, in ms. */
static inline uint32_t dgx_ui_run_now(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/**
 * @brief The program's tree run on its screen in the calling task: the page added, the loop until message() says
 * false. The tickers stopped, the messages left in the queue done with, the memory given back, then it returns.
 * @return false: nothing run, as no screen or page was given, the memory was short, or the page had no room in the
 * nodes (the log says which); true: the loop ran and ended.
 */
static inline bool dgx_ui_run(const dgx_ui_run_t *run)
{
    static const char *TAG = "dgx_ui_run";
    if (!run || !run->scr || !run->page || run->ticker_count < 0 || run->ticker_count > DGX_UI_RUN_TICKERS ||
        (run->ticker_count && !run->tickers)) {
        ESP_LOGE(TAG, "a screen, a page and at most %d tickers", DGX_UI_RUN_TICKERS);
        return false;
    }
    const int      count  = run->nodes > 0 ? run->nodes : DGX_UI_RUN_NODES;
    const int      shades = run->appearance ? run->appearance->color_count : run->color_count;
    dgx_ui_node_t *nodes  = (dgx_ui_node_t *)calloc((size_t)count, sizeof(dgx_ui_node_t));
    uint32_t      *packed = run->appearance ? (uint32_t *)calloc((size_t)(shades > 0 ? shades : 1), sizeof(uint32_t)) : NULL;
    QueueHandle_t  queue  = xQueueCreate(run->queue_length > 0 ? run->queue_length : DGX_UI_RUN_QUEUE, sizeof(dgx_ui_msg_t));
    dgx_ui_t       ui;
    bool           ran = false;
    if (!nodes || (run->appearance && !packed) || !queue) {
        ESP_LOGE(TAG, "no memory for %d nodes, the colours and the queue", count);
        goto out;
    }
    if (run->appearance) dgx_ui_appearance_pack(run->appearance, dgx_ui_pack_screen, run->scr, packed);
    if (run->unit16 > 0) dgx_ui_init16(&ui, nodes, count, run->unit16);
    else dgx_ui_init(&ui, nodes, count, run->unit > 0 ? run->unit : 1);
    if (run->page(&ui, -1) < 0) {
        ESP_LOGE(TAG, "the page has no room in %d nodes: give .nodes more", count);
        goto freed;
    }
    {
        dgx_ui_paint_t paint; /* zeroed by memset(), as C++ asks of an initializer every member */
        memset(&paint, 0, sizeof paint);
        paint.scr         = run->scr;
        paint.colors      = run->appearance ? packed : run->colors;
        paint.color_count = (uint16_t)shades;
#if __has_include("dgx_di.h")
        dgx_di_touch_t touch;
        memset(&touch, 0, sizeof touch);
        if (run->pointer) dgx_di_touch_display(&touch, run->scr, run->mm_w, run->mm_h);
#endif
        dgx_ui_ticker_t input, tickers[DGX_UI_RUN_TICKERS];
        memset(&input, 0, sizeof input), memset(tickers, 0, sizeof tickers);
        const bool reads = run->pointer || run->buttons;
        if (reads && !dgx_ui_ticker_start(&input, queue, DGX_UI_RUN_INPUT, run->input_ms ? run->input_ms : (uint32_t)DGX_UI_RUN_INPUT_MS))
            ESP_LOGE(TAG, "no timer for the input: the touch and the buttons are not read");
        if (run->started) run->started(&ui, queue, run->ctx);
        for (int k = 0; k < run->ticker_count; ++k)
            if (!dgx_ui_ticker_start(&tickers[k], queue, run->tickers[k].what, run->tickers[k].period_ms))
                ESP_LOGE(TAG, "no timer for the ticker %d", run->tickers[k].what);
        ran = true;
        TickType_t wait = 0;
        for (bool going = true; going;) {
            dgx_ui_msg_t msg;
            while (going && xQueueReceive(queue, &msg, wait) == pdTRUE) {
                wait = 0;
                if (msg.what == DGX_UI_RUN_INPUT) {
                    /* the touch and the buttons, read at a tick of the input: the first finger to the tree, the gestures
                       of the program's to it */
                    const uint32_t now = dgx_ui_run_now();
#ifdef DGX_HOST_WINDOW
                    vTaskDelay(0); /* the window of DGX reads the mouse and the keys in the waits of the program */
#endif
#if __has_include("dgx_di.h")
                    if (run->pointer) {
                        dgx_di_pointer_read(run->pointer, now);
                        dgx_ui_di_gestures_t g;
                        dgx_ui_di_pointer(&ui, run->pointer, &touch, now, &g);
                        if (run->gestures && (g.edge || g.swipe || g.long_press)) run->gestures(&ui, &g, run->ctx);
                    }
#endif
                    if (run->buttons) dgx_ui_buttons(&ui, run->buttons(run->ctx), now);
                } else if (!dgx_ui_take(&ui, &msg) && run->message) going = run->message(&ui, &msg, run->ctx);
                dgx_ui_msg_done(&msg); /* once, whatever handled it: a ticker sends its next tick after */
            }
            if (!going) break;
            const uint32_t now = dgx_ui_run_now();
            dgx_ui_time(&ui, now);
            dgx_ui_paint(&ui, &paint, now);
            /* asleep until a message comes, or until the moment a widget asks for: a tick at least */
            const uint32_t ms = dgx_ui_wake(&paint, &ui, now);
            wait              = ms == DGX_UI_WAKE_NONE ? portMAX_DELAY : pdMS_TO_TICKS(ms) > 0 ? pdMS_TO_TICKS(ms) : 1;
        }
        /* the end: the tickers stopped, and what is in the queue done with, a tick on its way among it */
        if (reads) dgx_ui_ticker_stop(&input);
        for (int k = 0; k < run->ticker_count; ++k) dgx_ui_ticker_stop(&tickers[k]);
        for (bool left = true; left;) {
            dgx_ui_msg_t msg;
            while (xQueueReceive(queue, &msg, pdMS_TO_TICKS(10)) == pdTRUE) dgx_ui_msg_done(&msg);
            left = input.on_its_way;
            for (int k = 0; k < run->ticker_count; ++k) left = left || tickers[k].on_its_way;
        }
        dgx_ui_paint_free(&paint);
    }
freed:
    dgx_ui_free(&ui);
out:
    if (queue) vQueueDelete(queue);
    free(packed);
    free(nodes);
    return ran;
}

#ifdef __cplusplus
}
#endif
