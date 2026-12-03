#include <stdint.h>

#include "dgx_ui_dropdown.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "settings.h" /* made from settings.json: declares setting_changed(), the values and the ids */

/* The five values the rows show ("value" of settings.json), with their first values: the finger writes them, and what
   is kept in flash replaces them at the start. */
int32_t brightness = 70; /* a program sets the backlight of its display from it */
int32_t sound      = 1;  /* a program mutes its sounds while it is 0 */
int32_t clicks     = 0;  /* a program clicks at every touch while it is 1 */
int32_t language   = 0;  /* 0 English, 1 Deutsch, 2 Français: a program takes its texts in it */
int32_t dim        = 1;  /* 0 never, 1 after 1 min, 2 after 5 min: a program dims its display after so long untouched */

/* each value by its key in the flash's namespace "settings", and its widget's index, which the page's ids set */
static const struct {
    const char *key;
    int32_t    *value;
    const int  *widget;
} kept[] = {{"brightness", &brightness, &settings_brightness}, {"sound", &sound, &settings_sound}, {"clicks", &clicks, &settings_clicks},
            {"language", &language, &settings_language},       {"dim", &dim, &settings_dim}};
enum { KEPT_COUNT = sizeof kept / sizeof *kept };

static nvs_handle_t      store;    /* the namespace "settings", open while values can be kept */
static bool              keeping;  /* false: no flash for them, the values live until the restart */
static dgx_ui_dropdown_t dropdown; /* the list a dropdown opens: one serves both */

/* Before the page is first drawn (.started of main.c): NVS set up, a flash of an older format or full erased and set up
   again, and each value kept there read in place of its first. With no NVS the first values stay. */
void settings_started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    keeping = err == ESP_OK && nvs_open("settings", NVS_READWRITE, &store) == ESP_OK;
    for (int k = 0; keeping && k < KEPT_COUNT; ++k) nvs_get_i32(store, kept[k].key, kept[k].value); /* one not kept stays */
}

/* Every control of the rows: a dropdown clicked opens its list; a value the finger changed is kept in flash. */
void setting_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_ACTIVATED && (i == settings_language || i == settings_dim)) dgx_ui_dropdown_open(ui, i, &dropdown, NULL, NULL);
    if (what != DGX_UI_EVENT_CHANGED || !keeping) return;
    for (int k = 0; k < KEPT_COUNT; ++k)
        if (i == *kept[k].widget && nvs_set_i32(store, kept[k].key, *kept[k].value) == ESP_OK) nvs_commit(store);
}
