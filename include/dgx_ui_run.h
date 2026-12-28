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
 *  With the Tcl of DGX, the scripts of the program's interpreter run in the same task, a step after the messages: the
 *  commands of dgx-ui begun in it with no tree, the tree being the loop's, and the events of the scripts sent through
 *  the loop's queue, so that an interrupt wakes it at once. The widgets the scripts make at their first step are the
 *  page when the program gives none:
 *
 *      static dgx_tcl_memory_t memory = DGX_TCL_MEMORY_HEAP(16 * 1024);
 *      static dgx_tcl_t        tcl;
 *      static dgx_tcl_unit_t   thermostat;
 *      static dgx_ui_tcl_t     page;
 *      dgx_tcl_config_t config = dgx_tcl_config_default(&memory);
 *      config.queue            = dgx_ui_tcl_queue(&page);              // the events of the scripts wake the loop
 *      dgx_tcl_init(&tcl, &config);
 *      dgx_ui_tcl_begin(&page, &tcl, NULL, NULL);                      // the loop's tree, the run's appearance
 *      dgx_tcl_load(&tcl, dgx_asset_thermostat, dgx_asset_thermostat_size, &thermostat);
 *      dgx_tcl_start(&tcl, &thermostat, 0);
 *      dgx_ui_run(&(dgx_ui_run_t){.scr = scr, .appearance = &thermostat_look_appearance, .tcl = &page});
 *
 *  Or the loop makes the interpreter itself, the standard runtime: a module of scripts compiled with the firmware
 *  (dgx_tcl_need() in main/CMakeLists.txt) is all the program, its page and its code, the C one call:
 *
 *      board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &thermostat_look_appearance,
 *                                       .module = dgx_asset_thermostat, .module_size = dgx_asset_thermostat_size});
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
#include "dgx_ui_bands.h"
#include "dgx_ui_di.h"
#include "dgx_ui_msg.h"
#include "dgx_ui_paint.h"
#include "dgx_ui_ticker.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#if __has_include("sdkconfig.h")
#include "sdkconfig.h"
#endif
#if CONFIG_DGX_ENABLE_TCL
#include "dgx_tcl.h"
#include "dgx_tcl_freertos.h"
#include "dgx_ui_post.h"
#include "dgx_ui_tcl.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** The widgets' nodes the loop keeps when the program says none, the queue's length, the ticks of the input. */
enum { DGX_UI_RUN_NODES = 64, DGX_UI_RUN_QUEUE = 8, DGX_UI_RUN_INPUT_MS = 15, DGX_UI_RUN_TICKERS = 8 };

/** The number of the loop's own tick of the input: a number of the program's is any other. */
#define DGX_UI_RUN_INPUT INT_MIN
/** The number of an event of the scripts sent to the loop's queue (dgx_ui_tcl_queue()): not one of the program's. */
#define DGX_UI_RUN_TCL (INT_MIN + 1)
/** The steps of the scripts at each turn of the loop (dgx_tcl_step()), and at most at the first, which makes the page;
    the KB of the common heap the interpreter of a module may hold when the program says none. */
enum { DGX_UI_RUN_TCL_STEPS = 1000, DGX_UI_RUN_TCL_FIRST_STEPS = 100000, DGX_UI_RUN_MODULE_KB = 16 };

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
    /** With the Tcl of DGX: the commands of dgx-ui begun in the program's interpreter (dgx_ui_tcl_begin()), its tree NULL
        and its appearance NULL or given, whose scripts run in this task, a step after the messages and before the
        paint, their events through the queue its configuration took from dgx_ui_tcl_queue(). With no page, the widgets
        they make at their first step are the page, the first of them the root. The loop ends them (dgx_ui_tcl_end())
        before it returns; the interpreter is the program's to end then. NULL: none. */
    struct dgx_ui_tcl_t *tcl;
    /** With the Tcl of DGX and no tcl: a module of scripts compiled with the firmware (dgx_tcl_need(), its
        dgx_asset_<name>), which the loop runs in an interpreter it makes itself, as it runs the program's with tcl: the
        configuration of dgx_tcl_config_default(), the commands of dgx-ui on the loop's tree and the appearance, and the
        sets of DGX's commands the module calls; ended and freed when the loop ends. A module that cannot be loaded,
        or makes no page, is told in the log, and nothing runs. NULL: none. */
    const void                   *module;
    size_t                        module_size;
    int                           module_kb; ///< the KB of the common heap its interpreter may hold, twice as many on a computer of 64 bits; 0: DGX_UI_RUN_MODULE_KB
    const struct dgx_ui_picture_name_t *pictures; ///< what -image of the module's buttons names (dgx_ui_tcl_pictures())
    int                           picture_count;
    /** How the tree is drawn: &dgx_ui_drawing_bands, in memory and sent by the bands of DGX, as a display with one frame
        buffer, or with no copy of its picture, asks for. The display that cannot be drawn so, or no memory for the
        pieces: told in the log, and nothing runs. NULL: straight on the screen, dgx_ui_paint(). */
    const dgx_ui_drawing_t       *drawing;
} dgx_ui_run_t;

#if CONFIG_DGX_ENABLE_TCL
/** The put of the queue of the scripts' events: each event a message of the loop's queue, from an interrupt or a task.
    Not in IRAM: an interrupt of ESP_INTR_FLAG_IRAM does not call it. */
static inline bool dgx_ui_run_tcl_put(void *arg, uint32_t event, int32_t value)
{
    QueueHandle_t q = (QueueHandle_t)((dgx_ui_tcl_t *)arg)->loop;
    if (!q) return false;
    const int32_t pair[2] = {(int32_t)event, value};
    if (xPortInIsrContext()) {
        BaseType_t woken = pdFALSE;
        const bool sent  = dgx_ui_post_from_isr(q, DGX_UI_RUN_TCL, pair, sizeof pair, &woken);
        portYIELD_FROM_ISR(woken); /* with its argument: the port of the computer takes no other form */
        return sent;
    }
    return dgx_ui_post(q, DGX_UI_RUN_TCL, pair, sizeof pair);
}

/** @brief The queue of events of the interpreter whose scripts dgx_ui_run() runs, its configuration's queue, set before
    dgx_tcl_init(): the events go to the loop's queue while the loop runs, and are lost before and after it. */
static inline dgx_tcl_queue_t *dgx_ui_tcl_queue(dgx_ui_tcl_t *set)
{
    set->events.put = dgx_ui_run_tcl_put;
    set->events.arg = set;
    set->loop       = NULL;
    return &set->events;
}
#endif

/** @brief The time of the loop, in ms. */
static inline uint32_t dgx_ui_run_now(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/**
 * @brief The program's tree run on its screen in the calling task: the page added, the loop until message() says
 * false. The tickers stopped, the messages left in the queue done with, the memory given back, then it returns.
 * @return false: nothing run, as no screen or page was given, the memory was short, the page had no room in the
 * nodes, or the screen cannot be drawn the way drawing asks (the log says which); true: the loop ran and ended.
 */
static inline bool dgx_ui_run(const dgx_ui_run_t *run)
{
    static const char *TAG = "dgx_ui_run";
#if CONFIG_DGX_ENABLE_TCL
    const bool scripts_page = run && (run->tcl || run->module) && !run->page; /* the page the scripts make */
#else
    const bool scripts_page = false;
#endif
    if (!run || !run->scr || (!run->page && !scripts_page) || run->ticker_count < 0 || run->ticker_count > DGX_UI_RUN_TICKERS ||
        (run->ticker_count && !run->tickers)) {
        ESP_LOGE(TAG, "a screen, a page or scripts, and at most %d tickers", DGX_UI_RUN_TICKERS);
        return false;
    }
    const int      count  = run->nodes > 0 ? run->nodes : DGX_UI_RUN_NODES;
    const int      shades = run->appearance ? run->appearance->color_count : run->color_count;
    dgx_ui_node_t *nodes  = (dgx_ui_node_t *)calloc((size_t)count, sizeof(dgx_ui_node_t));
    uint32_t      *packed = run->appearance ? (uint32_t *)calloc((size_t)(shades > 0 ? shades : 1), sizeof(uint32_t)) : NULL;
    QueueHandle_t  queue  = xQueueCreate(run->queue_length > 0 ? run->queue_length : DGX_UI_RUN_QUEUE, sizeof(dgx_ui_msg_t));
    dgx_ui_t       ui;
    bool           ran = false;
#if CONFIG_DGX_ENABLE_TCL
    /* the interpreter of a module, the loop's own: its memory, its record, the module, the commands of dgx-ui */
    typedef struct {
        dgx_tcl_memory_t memory;
        dgx_tcl_t        tcl;
        dgx_tcl_unit_t   unit;
        dgx_ui_tcl_t     set;
    } runtime_t;
    runtime_t           *runtime = NULL;
    struct dgx_ui_tcl_t *scripts = run ? run->tcl : NULL; /* the scripts the loop runs: the program's, or the module's */
    bool                 begun   = scripts != NULL;
#endif
    if (!nodes || (run->appearance && !packed) || !queue) {
        ESP_LOGE(TAG, "no memory for %d nodes, the colours and the queue", count);
        goto out;
    }
    if (run->appearance) dgx_ui_appearance_pack(run->appearance, dgx_ui_pack_screen, run->scr, packed);
    if (run->unit16 > 0) dgx_ui_init16(&ui, nodes, count, run->unit16);
    else dgx_ui_init(&ui, nodes, count, run->unit > 0 ? run->unit : 1);
    if (run->mm_w > 0 && run->mm_h > 0) dgx_ui_screen_mm(run->mm_w, run->mm_h); /* what a finger reaches */
    if (run->drawing) {
        const esp_err_t started = run->drawing->start(run->scr);
        if (started != ESP_OK) {
            /* not drawn straight instead: on a display made for the bands that tears, or is not seen at all */
            ESP_LOGE(TAG, "the screen cannot be drawn the way asked for: %s", esp_err_to_name(started));
            goto freed;
        }
    }
#if CONFIG_DGX_ENABLE_TCL
    if (!scripts && run->module) {
        /* the standard runtime: the module in an interpreter of the loop's own */
        runtime = (runtime_t *)calloc(1, sizeof *runtime);
        if (!runtime) {
            ESP_LOGE(TAG, "no memory for the interpreter of the module");
            goto freed;
        }
        runtime->memory.alloc   = dgx_tcl_heap_alloc, runtime->memory.free = dgx_tcl_heap_free; /* the common heap, as DGX_TCL_MEMORY_HEAP() */
        /* KB of a chip: on a computer of 64 bits a value and a pointer take twice as much, and so does the limit */
        runtime->memory.limit   = (size_t)(run->module_kb > 0 ? run->module_kb : DGX_UI_RUN_MODULE_KB) * 1024 * (sizeof(void *) / 4);
        dgx_tcl_config_t config = dgx_tcl_config_default(&runtime->memory);
        config.queue             = dgx_ui_tcl_queue(&runtime->set);
        if (dgx_tcl_init(&runtime->tcl, &config) != DGX_TCL_OK) {
            ESP_LOGE(TAG, "the interpreter of the module did not start");
            free(runtime), runtime = NULL;
            goto freed;
        }
        scripts = &runtime->set;
        if (dgx_ui_tcl_begin(scripts, &runtime->tcl, NULL, run->appearance) != DGX_TCL_OK) {
            ESP_LOGE(TAG, "the commands of dgx-ui were not added to the interpreter of the module");
            goto freed;
        }
        begun = true;
        if (run->pictures) dgx_ui_tcl_pictures(scripts, run->pictures, run->picture_count);
        if (dgx_tcl_load(&runtime->tcl, run->module, run->module_size, &runtime->unit) != DGX_TCL_OK ||
            dgx_tcl_start(&runtime->tcl, &runtime->unit, 0) != DGX_TCL_OK) {
            ESP_LOGE(TAG, "the module was not loaded and started: the log of tcl says why");
            goto freed;
        }
    }
    if (scripts) {
        scripts->ui   = &ui;
        scripts->loop = queue;
        if (!scripts->appearance) scripts->appearance = run->appearance;
        dgx_ui_screen(&ui, run->scr->width, run->scr->height, 0); /* what winfo tells them; the painter tells the turn too */
    }
    if (scripts_page) {
        /* the page made by the scripts: their first step, until each of them pauses or ends */
        for (int32_t turns = DGX_UI_RUN_TCL_FIRST_STEPS / DGX_UI_RUN_TCL_STEPS;
             turns-- > 0 && dgx_tcl_step(scripts->tcl, dgx_ui_run_now(), DGX_UI_RUN_TCL_STEPS) == 0;) {
        }
        if (ui.count <= 0) {
            ESP_LOGE(TAG, "the scripts made no widget at their first step");
            goto freed;
        }
    } else
#endif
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
#if CONFIG_DGX_ENABLE_TCL
                        if (scripts) {
                            int        x = 0, y = 0;
                            const bool down = dgx_di_pointer_first(run->pointer, &x, &y);
                            dgx_ui_tcl_pointer(scripts, x, y, down);
                        }
#endif
                        dgx_ui_di_gestures_t g;
                        dgx_ui_di_pointer(&ui, run->pointer, &touch, now, &g);
                        if (run->gestures && (g.edge || g.swipe || g.long_press)) run->gestures(&ui, &g, run->ctx);
                    }
#endif
                    if (run->buttons) dgx_ui_buttons(&ui, run->buttons(run->ctx), now);
                } else if (msg.what == DGX_UI_RUN_TCL) {
#if CONFIG_DGX_ENABLE_TCL
                    /* an event of the scripts; 0 only wakes the loop, for the messages of their ring */
                    int32_t pair[2];
                    if (scripts && dgx_ui_msg_copy(&msg, DGX_UI_RUN_TCL, pair, sizeof pair) == ESP_OK && pair[0])
                        dgx_tcl_post(scripts->tcl, (uint32_t)pair[0], pair[1]);
#endif
                } else if (!dgx_ui_take(&ui, &msg) && run->message) going = run->message(&ui, &msg, run->ctx);
                dgx_ui_msg_done(&msg); /* once, whatever handled it: a ticker sends its next tick after */
            }
            if (!going) break;
            const uint32_t now     = dgx_ui_run_now();
            int32_t        due = -1; /* the ms until a script is due; 0: one is still ready; -1: none waits */
#if CONFIG_DGX_ENABLE_TCL
            if (scripts && begun) due = dgx_tcl_step(scripts->tcl, now, DGX_UI_RUN_TCL_STEPS);
#endif
            dgx_ui_time(&ui, now);
            if (run->drawing) run->drawing->paint(&ui, &paint, now);
            else dgx_ui_paint(&ui, &paint, now);
            /* asleep until a message comes, or until the moment a widget or a script asks for: a tick at least, none
               while a script is still ready */
            uint32_t ms = dgx_ui_wake(&paint, &ui, now);
            if (due >= 0 && (ms == DGX_UI_WAKE_NONE || (uint32_t)due < ms)) ms = (uint32_t)due;
            wait = due == 0 ? 0 : ms == DGX_UI_WAKE_NONE ? portMAX_DELAY : pdMS_TO_TICKS(ms) > 0 ? pdMS_TO_TICKS(ms) : 1;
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
#if CONFIG_DGX_ENABLE_TCL
    if (scripts && begun) {
        scripts->loop = NULL; /* the events lost from now on */
        dgx_ui_tcl_end(scripts);
    }
    if (runtime) { /* the module's interpreter ended and freed */
        dgx_tcl_deinit(&runtime->tcl);
        free(runtime);
    }
#endif
    if (run->drawing) run->drawing->stop(run->scr);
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
