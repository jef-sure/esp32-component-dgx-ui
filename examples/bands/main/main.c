#include <string.h>

#include "bands.h"      /* made from bands.json: bands_add(), its ids and values */
#include "bands_look.h" /* made from bands_look.json: bands_look_appearance */
#include "boards.h"
#include "boards_dgx.h"
#include "dgx_bands.h"
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */
#include "dgx_ui_paint.h"
#include "dgx_ui_text.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#if CONFIG_BOARD_TOUCH
#include "boards_dgx_di.h"
#include "dgx_ui_di.h"
#endif

static const char TAG[] = "bands";

void bands_move(int64_t t_us); /* bands.c */

static dgx_ui_t      ui;
static dgx_ui_node_t nodes[16];
static dgx_ui_paint_t paint;
static uint32_t      colors[16];

/* told by dgx_ui_paint_changes() for every place of the page that is to be drawn: marked for the next frame */
static void changed(void *ctx, dgx_ui_rect_t r)
{
    dgx_bands_mark((dgx_screen_t *)ctx, r.x, r.y, r.w, r.h);
}

/* A frame by bands: what changed marked, then drawn piece by piece as DGX hands the pieces out and sends them. The time
   the slowest piece took to draw, in us */
static int32_t frame_by_bands(dgx_screen_t *scr, uint32_t now)
{
    int32_t slowest = 0;
    dgx_ui_paint_changes(&ui, &paint, now, changed, scr);
    if (!dgx_bands_begin(scr)) return 0;
    dgx_band_t band;
    while (dgx_bands_next(scr, &band)) {
        const int64_t from = esp_timer_get_time();
        dgx_ui_paint_area_to(&ui, &paint, band.scr, NULL, band.x, band.y, band.w, band.h);
        const int32_t took = (int32_t)(esp_timer_get_time() - from);
        if (took > slowest) slowest = took;
    }
    return slowest;
}

void app_main(void)
{
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    dgx_screen_t *scr = board_dgx_screen(&display);

    /* the memory for the pieces; with none, or on a display of another depth, the page is drawn straight on the screen */
    const bool can = dgx_bands_start(scr) == ESP_OK;
    if (!can) ESP_LOGW(TAG, "no bands on this display: the page is drawn straight on it");

    dgx_ui_appearance_pack(&bands_look_appearance, dgx_ui_pack_screen, scr, colors);
    dgx_ui_init16(&ui, nodes, sizeof nodes / sizeof *nodes, DGX_FONTS_SCALE16);
    if (bands_add(&ui, -1) < 0) return;
    paint = (dgx_ui_paint_t){.scr = scr, .colors = colors, .color_count = bands_look_appearance.color_count};

#if CONFIG_BOARD_TOUCH
    board_touch_t     panel;
    dgx_di_pointer_t *pointer = board_touch_start(&display, &panel) ? board_dgx_di_pointer(&panel) : NULL;
    dgx_di_touch_t    touch;
    memset(&touch, 0, sizeof touch);
    if (pointer) dgx_di_touch_display(&touch, scr, display.mm_w, display.mm_h);
#endif

    int32_t frames = 0, slowest = 0;
    int64_t second = esp_timer_get_time();
    for (;;) {
        const uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
#if CONFIG_BOARD_TOUCH
        if (pointer) {
            dgx_ui_di_gestures_t gestures;
            dgx_di_pointer_read(pointer, now);
            dgx_ui_di_pointer(&ui, pointer, &touch, now, &gestures);
        }
#endif
        dgx_ui_time(&ui, now);
        if (can && by_bands) {
            bands_move(dgx_bands_shown_us(scr)); /* to where things are when the frame is seen; asked before the marks */
            const int32_t took = frame_by_bands(scr, now);
            if (took > slowest) slowest = took;
        } else {
            bands_move(esp_timer_get_time());
            dgx_ui_paint(&ui, &paint, now);
        }
        ++frames;

        const int64_t passed = esp_timer_get_time() - second;
        if (passed >= 1000000) {
            const int rate = (int)((frames * 1000000LL + passed / 2) / passed);
            dgx_ui_text_printf(&ui, bands_rate, "%d", rate);
            if (can && by_bands) dgx_ui_text_printf(&ui, bands_slowest, "piece %d.%02d ms", (int)(slowest / 1000), (int)(slowest % 1000 / 10));
            else dgx_ui_text_set(&ui, bands_slowest, "straight");
            ESP_LOGI(TAG, "%d frames a second, the slowest piece %d us", rate, (int)slowest);
            frames = 0, slowest = 0, second = esp_timer_get_time();
        }
        vTaskDelay(1); /* the idle task's turn, and the window's on a computer */
    }
}
