/*
 * test_tcl.c <modules> <examples>: pages of dgx-ui written in the Tcl of DGX against the same pages of JSON.
 *
 * Each example of examples/ named here: its JSON loaded by dgx_ui_load() with the handlers of its C, and tcl/<name>.tcl,
 * compiled into <modules>/<name>.dgxt, made by the commands of dgx_ui_tcl.h, both on the appearance of its
 * <name>_look.json (fonts stood in), each tree drawn on a screen of 320 x 240 of its own for the whole run, as on a
 * display, and the two held pixel to pixel after every step: as made, and after each touch the example's own scenario
 * makes on both, the same place of the screen; and the script's variables, linked to C, held to the JSON's places.
 *
 * The thermostat: + pressed, whose -command writes the ring's -variable and a label by its path; the switch tapped,
 * whose -variable the finger writes, and a second on, at which both pages tell the heating off. The controls: the
 * switch, whose -command writes the status; the slider touched where its step rounds the value, whose -command takes
 * the value as its last word; the
 * timer's +; the radio On, the group of three sharing one -variable as the JSON's share one place. The menu: its tiles
 * of pictures, -image by the program's table, stood in; the tile Light, which opens the JSON's page by the action page
 * and the Tcl's toplevel by wm deiconify; on the page its switch and the radio Night; its <, which closes the one by
 * the action back and the other by wm withdraw. The fractions, tcl/fractions.json and tcl/fractions.tcl: scales by 0.5,
 * a ring and a dial with bands, progressbars of 0 to 1 and of 0 to 1000000, held to the same page in whole numbers.
 * The screen, tcl/screen.tcl, held to no page: the size winfo tells in points, and the page the script chose by it.
 * The window, tcl/window.tcl: what winfo tells of a widget before the tree is laid, laid, hidden and destroyed.
 * The chart, tcl/chart.tcl: a series given at once, by a list and by vectors the program lends, and what is refused.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "dgx_draw.h"
#include "dgx_tcl.h"
#include "dgx_tcl_vector.h"
#include "dgx_ui_appearance.h"
#include "dgx_ui_load.h"
#include "dgx_ui_chart.h"
#include "dgx_ui_tcl.h"
#include "dgx_ui_text.h"
#include "dgx_vector_tcl.h"
#include "dgx_vscreen.h"
#include "fonts/DejaVuSansBook32.h"
#include "fonts/TerminusTTFMedium12.h"

enum { WIDE = 320, HIGH = 240, NODES = 48 };

static const char *modules_dir, *examples_dir;

/* ---- the appearance, its fonts stood in ---- */

#define DRAW(word) DGX_UI_DRAW_NAME(word)
static const dgx_ui_draw_name_t draws[] = {DRAW(box),    DRAW(frame), DRAW(text),   DRAW(button), DRAW(picture_button), DRAW(switch),
                                           DRAW(slider), DRAW(radio), DRAW(choice), DRAW(ring),   DRAW(ring_dial), DRAW(level), DRAW(chart)};
static const dgx_ui_font_name_t fonts[] = {{"text", &TerminusTTFMedium12}, {"small", &TerminusTTFMedium12}, {"thermostat_mid", &DejaVuSansBook32}, {"dashboard_mid", &DejaVuSansBook32}, {"dashboard_large", &DejaVuSansBook32}};
static const dgx_ui_appearance_names_t appearance_names = {.draws = draws, .draw_count = sizeof draws / sizeof *draws, .fonts = fonts, .font_count = 5};

/* ---- the interpreter ---- */

static int script_errors;

static void output(void *arg, const char *text, size_t len)
{
    fwrite(text, 1, len, stdout);
}

static void failed(void *arg, const char *message, const char *file, int line, const char *info)
{
    fprintf(stderr, "tcl: %s, line %d:\n%s\n", file ? file : "?", line, info ? info : message);
    ++script_errors;
}

static void *read_file(const char *name, size_t *size)
{
    FILE *f = fopen(name, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    char *bytes = n >= 0 ? malloc((size_t)n + 1) : NULL;
    if (bytes && fread(bytes, 1, (size_t)n, f) != (size_t)n) free(bytes), bytes = NULL;
    fclose(f);
    if (bytes) bytes[n] = 0, *size = (size_t)n;
    return bytes;
}

/* ---- an example on both sides ---- */

typedef struct {
    char                    *module, *page, *look;
    size_t                   module_size, page_size, look_size;
    void                    *look_memory, *page_memory;
    dgx_ui_appearance_t      appearance;
    uint32_t                 colors[16];
    dgx_ui_node_t            json_nodes[NODES], tcl_nodes[NODES];
    dgx_ui_t                 json_ui, tcl_ui;
    dgx_tcl_memory_t         memory;
    dgx_tcl_t                tcl;
    dgx_tcl_unit_t           unit;
    dgx_ui_tcl_t             set;
    dgx_screen_t            *json_screen, *tcl_screen;
    dgx_ui_load_names_t      tables;
} both_t;

/* a second page of JSON of the example, loaded into a tree of its own on the same tables; its memory returned */
static void *load_page(both_t *b, const char *file, dgx_ui_t *tree)
{
    char path[512];
    size_t size;
    snprintf(path, sizeof path, "%s/%s", examples_dir, file);
    char *text = read_file(path, &size);
    if (!text) {
        fprintf(stderr, "test_tcl: %s cannot be read\n", path);
        ++check_failures;
        return NULL;
    }
    dgx_ui_load_need_t  need;
    dgx_ui_load_error_t err;
    void               *memory = NULL;
    CHECK(dgx_ui_load_need(text, size, &b->tables, &need, &err) && (memory = malloc(need.bytes)) != NULL);
    if (memory) CHECK(dgx_ui_load(tree, -1, text, size, &b->tables, memory, need.bytes, &err) == 0);
    free(text);
    return memory;
}

/* the example's files read, its appearance loaded and its JSON on the program's tables, the tables' looks and styles
   the appearance's; the pictures of the tables given to the commands of Tcl as well; its module of Tcl started. False
   when a file is missing */
static bool begin_files(both_t *b, const char *name, const char *module, const char *page_path, const char *look_path, dgx_ui_load_names_t tables)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%s.dgxt", modules_dir, module);
    b->module = read_file(path, &b->module_size);
    b->page   = read_file(page_path, &b->page_size);
    b->look   = read_file(look_path, &b->look_size);
    if (!b->module || !b->page || !b->look) {
        fprintf(stderr, "test_tcl: the files of %s cannot be read\n", name);
        return false;
    }
    dgx_ui_appearance_need_t look_need;
    dgx_ui_load_error_t      err;
    CHECK(dgx_ui_appearance_need(b->look, b->look_size, &appearance_names, &look_need, &err));
    b->look_memory = malloc(look_need.bytes);
    CHECK(dgx_ui_appearance_load(b->look, b->look_size, &appearance_names, b->look_memory, look_need.bytes, &b->appearance, &err));
    CHECK(b->appearance.color_count <= 16);
    dgx_screen_t *probe = dgx_vscreen_init(8, 8, 16, DgxScreenRGB);
    dgx_ui_appearance_pack(&b->appearance, dgx_ui_pack_screen, probe, b->colors);
    dgx_screen_destroy(&probe);

    tables.looks = b->appearance.looks, tables.look_count = b->appearance.look_count;
    tables.styles = b->appearance.styles, tables.style_count = b->appearance.style_count;
    b->tables = tables;
    dgx_ui_init(&b->json_ui, b->json_nodes, NODES, 1);
    dgx_ui_init(&b->tcl_ui, b->tcl_nodes, NODES, 1);
    dgx_ui_load_need_t page_need;
    CHECK(dgx_ui_load_need(b->page, b->page_size, &tables, &page_need, &err));
    b->page_memory = malloc(page_need.bytes);
    CHECK(dgx_ui_load(&b->json_ui, -1, b->page, b->page_size, &tables, b->page_memory, page_need.bytes, &err) == 0);

    b->memory                     = (dgx_tcl_memory_t)DGX_TCL_MEMORY_HEAP(256 * 1024);
    const dgx_tcl_config_t config = {.memory = &b->memory, .output = output, .error = failed};
    CHECK(dgx_tcl_init(&b->tcl, &config) == DGX_TCL_OK);
    CHECK(dgx_ui_tcl_begin(&b->set, &b->tcl, &b->tcl_ui, &b->appearance) == DGX_TCL_OK);
    dgx_ui_tcl_pictures(&b->set, tables.pictures, tables.picture_count);
    CHECK(dgx_tcl_load(&b->tcl, b->module, b->module_size, &b->unit) == DGX_TCL_OK);
    CHECK(dgx_tcl_start(&b->tcl, &b->unit, 0) == DGX_TCL_OK);
    return true;
}

static bool begin_of(both_t *b, const char *name, const char *module, dgx_ui_load_names_t tables)
{
    char page[512], look[512];
    snprintf(page, sizeof page, "%s/%s/main/%s.json", examples_dir, name, name);
    snprintf(look, sizeof look, "%s/%s/main/%s_look.json", examples_dir, name, name);
    return begin_files(b, name, module, page, look, tables);
}

/* the example's module, of its name */
static bool begin(both_t *b, const char *name, dgx_ui_load_names_t tables)
{
    return begin_of(b, name, name, tables);
}

static void end(both_t *b)
{
    dgx_screen_destroy(&b->json_screen), dgx_screen_destroy(&b->tcl_screen);
    dgx_ui_tcl_end(&b->set);
    dgx_tcl_deinit(&b->tcl);
    dgx_ui_free(&b->json_ui), dgx_ui_free(&b->tcl_ui);
    free(b->page_memory), free(b->look_memory), free(b->module), free(b->page), free(b->look);
}

static void drawn(dgx_ui_t *ui, dgx_screen_t *scr, const uint32_t *colors, int count, uint32_t now_ms)
{
    dgx_ui_paint_t paint = {.scr = scr, .colors = colors, .color_count = (uint16_t)count};
    dgx_ui_paint(ui, &paint, now_ms);
    dgx_ui_paint_free(&paint);
}

/* a pass of each tree on its screen, which keeps what the passes before drew: the pixels where the two differ, and in
   *inked those of the JSON's not of its corner's colour */
static int differ(both_t *b, uint32_t now_ms, int *inked)
{
    if (!b->json_screen) b->json_screen = dgx_vscreen_init(WIDE, HIGH, 16, DgxScreenRGB), b->tcl_screen = dgx_vscreen_init(WIDE, HIGH, 16, DgxScreenRGB);
    drawn(&b->json_ui, b->json_screen, b->colors, b->appearance.color_count, now_ms);
    drawn(&b->tcl_ui, b->tcl_screen, b->colors, b->appearance.color_count, now_ms);
    int off = 0, ink = 0;
    for (int y = 0; y < HIGH; ++y)
        for (int x = 0; x < WIDE; ++x)
            off += dgx_get_pixel(b->json_screen, x, y) != dgx_get_pixel(b->tcl_screen, x, y), ink += dgx_get_pixel(b->json_screen, x, y) != dgx_get_pixel(b->json_screen, 0, 0);
    if (inked) *inked = ink;
    if (off) fprintf(stderr, "  %d pixels differ at %u ms\n", off, (unsigned)now_ms);
    return off;
}

/* a tap on both trees at a point of the screen: down, then up */
static void tap_at(both_t *b, int x, int y, uint32_t ms)
{
    dgx_ui_t *both[2] = {&b->json_ui, &b->tcl_ui};
    for (int k = 0; k < 2; ++k) {
        dgx_ui_pointer(both[k], &(dgx_ui_pointer_t){.x = (int16_t)x, .y = (int16_t)y, .down = true, .pressed = true, .ms = ms});
        dgx_ui_pointer(both[k], &(dgx_ui_pointer_t){.x = (int16_t)x, .y = (int16_t)y, .released = true, .ms = ms + 50});
    }
}

/* the same in the middle of a widget of the JSON's tree */
static void tap(both_t *b, int json_node, uint32_t ms)
{
    const dgx_ui_node_t *n = dgx_ui_node(&b->json_ui, json_node);
    tap_at(b, n->x + n->w / 2, n->y + n->h / 2, ms);
}

static const char *text_of(dgx_ui_t *ui, int node)
{
    return dgx_ui_widget(ui, node)->text->buf;
}

/* ---- the thermostat, and the handlers of its thermostat.c ---- */

static int32_t thermo_wanted = 220, thermo_room = 215, thermo_on = 1;
static int     thermo_wanted_text, thermo_state, thermo_dial, thermo_on_switch;

static void degrees(dgx_ui_t *ui, int i, int32_t tenths)
{
    dgx_ui_text_printf(ui, i, "%s%d.%d°", tenths < 0 ? "-" : "", (int)(labs(tenths) / 10), (int)(labs(tenths) % 10));
}

/* the state in words and by the looks of the dial and of the temperature wanted, as thermostat.c shows it */
static const dgx_ui_appearance_t *thermo_appearance;
static dgx_ui_widget_t            thermo_dial_copy, thermo_text_copy;
static const dgx_ui_look_t *thermo_look(const char *name)
{
    for (int k = 0; k < thermo_appearance->look_count; ++k)
        if (strcmp(thermo_appearance->looks[k].name, name) == 0) return thermo_appearance->looks[k].look;
    CHECK(!"a look of the thermostat");
    return NULL;
}
static void thermo_show(dgx_ui_t *ui)
{
    const int does = !thermo_on || thermo_room == thermo_wanted ? 0 : thermo_room < thermo_wanted ? 1 : 2;
    dgx_ui_text_set(ui, thermo_state, !thermo_on ? "Off" : does == 1 ? "Heating" : does == 2 ? "Cooling" : "Idle");
    dgx_ui_set_look(ui, thermo_dial, thermo_look((const char *const[]){"dial_idle", "dial", "dial_cool"}[does]), &thermo_dial_copy);
    dgx_ui_set_look(ui, thermo_wanted_text, thermo_look((const char *const[]){"wanted_idle", "wanted", "wanted_cool"}[does]), &thermo_text_copy);
}
static void on_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what == DGX_UI_EVENT_CHANGED) thermo_show(ui);
}

static void wanted_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    degrees(ui, thermo_wanted_text, thermo_wanted);
    thermo_show(ui);
}

/* the key LESS on both trees, the focus where more() left it */
static void less(both_t *b, int json_node)
{
    dgx_ui_focus(&b->json_ui, json_node);
    CHECK(dgx_ui_key(&b->json_ui, DGX_UI_KEY_LESS) && dgx_ui_key(&b->tcl_ui, DGX_UI_KEY_LESS));
}

/* the key MORE on both trees, the focus on the widget of each in the middle of the JSON's node first */
static void more(both_t *b, int json_node)
{
    const dgx_ui_node_t *n = dgx_ui_node(&b->json_ui, json_node);
    dgx_ui_focus(&b->json_ui, json_node);
    dgx_ui_focus(&b->tcl_ui, dgx_ui_hit(&b->tcl_ui, n->x + n->w / 2, n->y + n->h / 2));
    CHECK(dgx_ui_key(&b->json_ui, DGX_UI_KEY_MORE) && dgx_ui_key(&b->tcl_ui, DGX_UI_KEY_MORE));
}

static void room_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    degrees(ui, i, thermo_room);
    degrees(ui, thermo_wanted_text, thermo_wanted);
    thermo_show(ui);
}

static void thermostat(void)
{
    static const dgx_ui_value_name_t    values[]   = {{"wanted", &thermo_wanted}, {"on", &thermo_on}};
    static const dgx_ui_on_event_name_t handlers[] = {{"room_tick", room_tick, DGX_UI_CTX_OWN}, {"wanted_changed", wanted_changed, DGX_UI_CTX_OWN}, {"on_changed", on_changed, DGX_UI_CTX_OWN}};
    static const dgx_ui_id_name_t       ids[]      = {
        {"wanted_text", &thermo_wanted_text}, {"state", &thermo_state}, {"dial", &thermo_dial}, {"on", &thermo_on_switch}};
    static both_t b;
    thermo_appearance = &b.appearance;
    if (!begin(&b, "thermostat", (dgx_ui_load_names_t){.values = values, .value_count = 2, .handlers = handlers, .handler_count = 3, .ids = ids, .id_count = 4})) {
        ++check_failures;
        return;
    }
    /* the script's variables in C, linked before it gives them values, to be held to the JSON's */
    static int32_t tcl_wanted, tcl_on;
    CHECK(dgx_tcl_link_int(&b.tcl, "wanted", &tcl_wanted) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "on", &tcl_on) == DGX_TCL_OK);
    /* run till the loop waits for the next second */
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == 1000);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000 && script_errors == 0);
    /* the dial a step up on both, as its + steps it: the JSON's handler at once, the Tcl's -command at the next step */
    more(&b, thermo_dial);
    CHECK(dgx_tcl_step(&b.tcl, 150, 100000) == 850);
    CHECK(thermo_wanted == 225 && tcl_wanted == 225 && script_errors == 0);
    CHECK(differ(&b, 200, NULL) == 0);
    /* down to the room's temperature and below it: idle, then cooling, each in its colour */
    for (int k = 0; k < 3; ++k) {
        less(&b, thermo_dial);
        dgx_tcl_step(&b.tcl, 210 + 10 * k, 100000);
        CHECK(differ(&b, 210 + 10 * k, NULL) == 0);
        CHECK(strcmp(text_of(&b.json_ui, thermo_state), k == 0 ? "Heating" : k == 1 ? "Idle" : "Cooling") == 0);
    }
    CHECK(thermo_wanted == 210 && tcl_wanted == 210 && thermo_dial_copy.look == thermo_look("dial_cool") && script_errors == 0);
    /* the switch, the thermostat off; a second on, both tell it */
    tap(&b, thermo_on_switch, 300);
    CHECK(thermo_on == 0 && tcl_on == 0);
    dgx_ui_time(&b.json_ui, 1000);
    CHECK(dgx_tcl_step(&b.tcl, 1000, 100000) == 1000);
    CHECK(strcmp(text_of(&b.json_ui, thermo_state), "Off") == 0 && script_errors == 0);
    CHECK(differ(&b, 1000, NULL) == 0);
    end(&b);
}

/* the thermostat whose page in Tcl is the JSON's itself, loaded by dgx-ui (page) and its widgets taken up (-id): + and
   the switch on both, a second; the same pixels, the script's procedure wanted_changed called with the value */
static void thermostat_json(void)
{
    static const dgx_ui_value_name_t    values[]   = {{"wanted", &thermo_wanted}, {"on", &thermo_on}};
    static const dgx_ui_on_event_name_t handlers[] = {{"room_tick", room_tick, DGX_UI_CTX_OWN}, {"wanted_changed", wanted_changed, DGX_UI_CTX_OWN}, {"on_changed", on_changed, DGX_UI_CTX_OWN}};
    static const dgx_ui_id_name_t       ids[]      = {
        {"wanted_text", &thermo_wanted_text}, {"state", &thermo_state}, {"dial", &thermo_dial}, {"on", &thermo_on_switch}};
    static both_t b;
    thermo_appearance = &b.appearance;
    thermo_wanted = 220, thermo_on = 1, thermo_room = 215;
    if (!begin_of(&b, "thermostat", "thermostat_json",
                  (dgx_ui_load_names_t){.values = values, .value_count = 2, .handlers = handlers, .handler_count = 3, .ids = ids, .id_count = 4})) {
        ++check_failures;
        return;
    }
    static int32_t tcl_wanted, tcl_on;
    CHECK(dgx_tcl_link_int(&b.tcl, "wanted", &tcl_wanted) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "on", &tcl_on) == DGX_TCL_OK);
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == 1000 && script_errors == 0);
    /* the page's widgets of ids taken up: the ring, the labels, + and -, the switch */
    CHECK(b.tcl_ui.count == b.json_ui.count);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000);
    more(&b, thermo_dial);
    CHECK(dgx_tcl_step(&b.tcl, 150, 100000) == 850);
    CHECK(thermo_wanted == 225 && tcl_wanted == 225 && script_errors == 0);
    CHECK(differ(&b, 200, NULL) == 0);
    /* down to the room's temperature and below it: idle, then cooling, each in its colour */
    for (int k = 0; k < 3; ++k) {
        less(&b, thermo_dial);
        dgx_tcl_step(&b.tcl, 210 + 10 * k, 100000);
        CHECK(differ(&b, 210 + 10 * k, NULL) == 0);
        CHECK(strcmp(text_of(&b.json_ui, thermo_state), k == 0 ? "Heating" : k == 1 ? "Idle" : "Cooling") == 0);
    }
    CHECK(thermo_wanted == 210 && tcl_wanted == 210 && thermo_dial_copy.look == thermo_look("dial_cool") && script_errors == 0);
    tap(&b, thermo_on_switch, 300);
    CHECK(thermo_on == 0 && tcl_on == 0);
    dgx_ui_time(&b.json_ui, 1000);
    CHECK(dgx_tcl_step(&b.tcl, 1000, 100000) == 1000);
    CHECK(strcmp(text_of(&b.json_ui, thermo_state), "Off") == 0 && script_errors == 0);
    CHECK(differ(&b, 1000, NULL) == 0);
    end(&b);
}

/* ---- the controls, and the handlers of controls_page.c ---- */

static int32_t ctl_light = 1, ctl_brightness = 70, ctl_mode = 1;
static int     ctl_minutes = 15;
static int     ctl_status, ctl_brightness_text, ctl_timer_text, ctl_light_switch, ctl_slider, ctl_more, ctl_on;

static void light_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    dgx_ui_text_printf(ui, ctl_status, "the light is %s", ctl_light ? "on" : "off");
}

static void brightness_changed(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_CHANGED) return;
    dgx_ui_text_printf(ui, ctl_brightness_text, "%d %%", (int)ctl_brightness);
    dgx_ui_text_printf(ui, ctl_status, "brightness %d %%", (int)ctl_brightness);
}

static void timer_step(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_ACTIVATED) return;
    const int stepped = ctl_minutes + (int)(intptr_t)ctx;
    ctl_minutes       = stepped < 1 ? 1 : stepped > 120 ? 120 : stepped;
    dgx_ui_text_printf(ui, ctl_timer_text, "%d min", ctl_minutes);
    dgx_ui_text_printf(ui, ctl_status, "the timer: %d min", ctl_minutes);
}

static void mode_chosen(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    static const char *const modes[] = {"Off", "Auto", "On"};
    if (what != DGX_UI_EVENT_CHANGED || ctl_mode < 0 || ctl_mode > 2) return;
    dgx_ui_text_printf(ui, ctl_status, "the mode: %s", modes[ctl_mode]);
}

static void controls(void)
{
    static const dgx_ui_value_name_t    values[]   = {{"light", &ctl_light}, {"brightness", &ctl_brightness}, {"mode", &ctl_mode}};
    static const dgx_ui_on_event_name_t handlers[] = {{"light_changed", light_changed, DGX_UI_CTX_OWN},
                                                      {"brightness_changed", brightness_changed, DGX_UI_CTX_OWN},
                                                      {"timer_step", timer_step, DGX_UI_CTX_NUMBER},
                                                      {"mode_chosen", mode_chosen, DGX_UI_CTX_OWN}};
    static const dgx_ui_id_name_t       ids[]      = {{"status", &ctl_status},     {"brightness_text", &ctl_brightness_text}, {"timer_text", &ctl_timer_text},
                                                      {"light", &ctl_light_switch}, {"brightness", &ctl_slider},               {"more", &ctl_more},
                                                      {"on", &ctl_on}};
    static both_t b;
    if (!begin(&b, "controls_page", (dgx_ui_load_names_t){.values = values, .value_count = 3, .handlers = handlers, .handler_count = 4, .ids = ids, .id_count = 7})) {
        ++check_failures;
        return;
    }
    static int32_t tcl_light, tcl_brightness, tcl_mode, tcl_minutes;
    CHECK(dgx_tcl_link_int(&b.tcl, "light", &tcl_light) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "brightness", &tcl_brightness) == DGX_TCL_OK &&
          dgx_tcl_link_int(&b.tcl, "mode", &tcl_mode) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "minutes", &tcl_minutes) == DGX_TCL_OK);
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == -1);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000 && script_errors == 0);
    /* the switch: the status tells the light off */
    tap(&b, ctl_light_switch, 100);
    dgx_tcl_step(&b.tcl, 150, 100000);
    CHECK(ctl_light == 0 && tcl_light == 0 && strcmp(text_of(&b.json_ui, ctl_status), "the light is off") == 0 && script_errors == 0);
    CHECK(differ(&b, 200, NULL) == 0);
    /* the slider touched at 37 % of its length, a value its step of 5 rounds: its value the -command's last word */
    const dgx_ui_node_t *slider = dgx_ui_node(&b.json_ui, ctl_slider);
    tap_at(&b, slider->x + slider->w * 37 / 100, slider->y + slider->h / 2, 300);
    dgx_tcl_step(&b.tcl, 350, 100000);
    CHECK(ctl_brightness != 70 && ctl_brightness % 5 == 0 && tcl_brightness == ctl_brightness && script_errors == 0);
    CHECK(differ(&b, 400, NULL) == 0);
    /* the timer's + */
    tap(&b, ctl_more, 500);
    dgx_tcl_step(&b.tcl, 550, 100000);
    CHECK(ctl_minutes == 16 && tcl_minutes == 16 && strcmp(text_of(&b.json_ui, ctl_status), "the timer: 16 min") == 0 && script_errors == 0);
    CHECK(differ(&b, 600, NULL) == 0);
    /* the radio On: the group of three, Auto drawn unchosen beside it */
    tap(&b, ctl_on, 700);
    dgx_tcl_step(&b.tcl, 750, 100000);
    CHECK(ctl_mode == 2 && tcl_mode == 2 && strcmp(text_of(&b.json_ui, ctl_status), "the mode: On") == 0 && script_errors == 0);
    CHECK(differ(&b, 800, NULL) == 0);
    end(&b);
}

/* ---- the dashboard, its chart, and the code of its dashboard.c ---- */

static int32_t             dash_voltage_level, dash_current_level, dash_today_level;
static int32_t             dash_power_tenths[60];
static dgx_ui_chart_data_t dash_power = {.values = {dash_power_tenths}, .count = 60, .mode = DGX_CHART_SWEEP};
static int32_t             dash_watts = 1800, dash_rising = 1, dash_volts = 2300, dash_today_mwh;
static int                 dash_power_text, dash_voltage_text, dash_current_text, dash_today_text, dash_graph;

static int32_t dash_percent(int32_t value, int32_t least, int32_t most)
{
    return value <= least ? 0 : value >= most ? 100 : (value - least) * 100 / (most - least);
}

static void dashboard_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    if (what != DGX_UI_EVENT_TICK) return;
    dash_watts += dash_rising * 170, dash_rising = dash_watts >= 4200 ? -1 : dash_watts <= 600 ? 1 : dash_rising;
    dash_volts = 2300 + (dash_watts % 70) - 35;
    dash_today_mwh += dash_watts * 1000 / 3600;
    const int32_t amps = dash_watts * 100 / dash_volts;
    dgx_ui_text_printf(ui, dash_power_text, "%d.%02d", (int)(dash_watts / 1000), (int)(dash_watts % 1000 / 10));
    dgx_ui_text_printf(ui, dash_voltage_text, "%d.%d", (int)(dash_volts / 10), (int)(dash_volts % 10));
    dgx_ui_text_printf(ui, dash_current_text, "%d.%d", (int)(amps / 10), (int)(amps % 10));
    dgx_ui_text_printf(ui, dash_today_text, "%d.%02d", (int)(dash_today_mwh / 1000000), (int)(dash_today_mwh % 1000000 / 10000));
    dash_voltage_level = dash_percent(dash_volts, 2100, 2500), dash_current_level = dash_percent(amps, 0, 200);
    dash_today_level   = dash_percent(dash_today_mwh / 1000, 0, 10000);
    dgx_ui_chart_push(&dash_power, (const int32_t[]){dash_watts / 100});
}

/* the dashboard: the chart of the JSON over the program's values, the script's over its own, pushed a second at a time
   past the end of the sweep; the same pixels at every second. Then the chart's own errors, each caught */
static void dashboard(void)
{
    static const dgx_ui_value_name_t    values[]   = {{"voltage_level", &dash_voltage_level}, {"current_level", &dash_current_level}, {"today_level", &dash_today_level}};
    static const dgx_ui_on_event_name_t handlers[] = {{"dashboard_tick", dashboard_tick, DGX_UI_CTX_OWN}};
    static const dgx_ui_context_name_t  contexts[] = {{"power", &dash_power, false}};
    static const dgx_ui_id_name_t       ids[]      = {{"power", &dash_power_text}, {"voltage", &dash_voltage_text}, {"current", &dash_current_text},
                                                      {"today", &dash_today_text}, {"graph", &dash_graph}};
    for (int k = 0; k < 60; ++k) dash_power_tenths[k] = DGX_CHART_GAP;
    static both_t b;
    if (!begin(&b, "dashboard", (dgx_ui_load_names_t){.values = values, .value_count = 3, .handlers = handlers, .handler_count = 1, .contexts = contexts,
                                                       .context_count = 1, .ids = ids, .id_count = 5})) {
        ++check_failures;
        return;
    }
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == 1000);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000 && script_errors == 0);
    for (uint32_t ms = 1000; ms <= 64000; ms += 1000) {
        dgx_ui_time(&b.json_ui, ms);
        CHECK(dgx_tcl_step(&b.tcl, ms, 100000) == 1000);
        if (ms % 7000 == 0 || ms > 58000) CHECK(differ(&b, ms, NULL) == 0 && script_errors == 0);
    }
    CHECK(dash_power.next == 4 && dash_power.version > 60); /* 64 values: round the end, the next at place 4 */
    end(&b);
}

/* the dashboard whose page in Tcl is the JSON's itself, loaded by dgx-ui (page) and its widgets taken up (-id), its chart
   by chart -id with its values' sixty places: the same pixels at every second, past the end of the sweep. Then what
   chart -id refuses */
static void dashboard_json(void)
{
    static const dgx_ui_value_name_t    values[]   = {{"voltage_level", &dash_voltage_level}, {"current_level", &dash_current_level}, {"today_level", &dash_today_level}};
    static const dgx_ui_on_event_name_t handlers[] = {{"dashboard_tick", dashboard_tick, DGX_UI_CTX_OWN}};
    static const dgx_ui_context_name_t  contexts[] = {{"power", &dash_power, false}};
    static const dgx_ui_id_name_t       ids[]      = {{"power", &dash_power_text}, {"voltage", &dash_voltage_text}, {"current", &dash_current_text},
                                                      {"today", &dash_today_text}, {"graph", &dash_graph}};
    /* the program of C begun again, as the first run of the dashboard left it */
    dash_watts = 1800, dash_rising = 1, dash_volts = 2300, dash_today_mwh = 0, dash_voltage_level = dash_current_level = dash_today_level = 0;
    for (int k = 0; k < 60; ++k) dash_power_tenths[k] = DGX_CHART_GAP;
    dash_power = (dgx_ui_chart_data_t){.values = {dash_power_tenths}, .count = 60, .mode = DGX_CHART_SWEEP};
    static both_t b;
    if (!begin_of(&b, "dashboard", "dashboard_json", (dgx_ui_load_names_t){.values = values, .value_count = 3, .handlers = handlers, .handler_count = 1,
                                                                          .contexts = contexts, .context_count = 1, .ids = ids, .id_count = 5})) {
        ++check_failures;
        return;
    }
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == 1000);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000 && script_errors == 0);
    for (uint32_t ms = 1000; ms <= 64000; ms += 1000) {
        dgx_ui_time(&b.json_ui, ms);
        CHECK(dgx_tcl_step(&b.tcl, ms, 100000) == 1000);
        if (ms % 7000 == 0 || ms > 58000) CHECK(differ(&b, ms, NULL) == 0 && script_errors == 0);
    }
    end(&b);
}

/* ---- the menu, its tiles of pictures and the page Light ---- */

/* the tiles' pictures stood in: 1 bit, 8 x 8, a pattern of each */
static const uint8_t     tile_bits[6][8] = {{0x3c, 0x42, 0x99, 0xa1, 0xa1, 0x99, 0x42, 0x3c}, {0x18, 0x3c, 0x7e, 0x7e, 0x3c, 0x18, 0x18, 0x3c},
                                            {0x10, 0x28, 0x28, 0x28, 0x38, 0x7c, 0x7c, 0x38}, {0x0f, 0x09, 0x09, 0x09, 0x79, 0xf9, 0xf7, 0x60},
                                            {0x7e, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x7e}, {0x18, 0x5a, 0x3c, 0xe7, 0xe7, 0x3c, 0x5a, 0x18}};
static const dgx_image_t tile_images[6] = {{.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[0]},
                                           {.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[1]},
                                           {.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[2]},
                                           {.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[3]},
                                           {.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[4]},
                                           {.width = 8, .height = 8, .format = DGX_IMAGE_1BPP, .data = tile_bits[5]}};
static const dgx_ui_picture_t tile_pictures[6] = {{.image = &tile_images[0]}, {.image = &tile_images[1]}, {.image = &tile_images[2]},
                                                  {.image = &tile_images[3]}, {.image = &tile_images[4]}, {.image = &tile_images[5]}};

static int32_t menu_ceiling = 1, menu_ceiling_level = 70, menu_scene = 1;
static int     menu_tile_light, menu_back, menu_ceiling_switch, menu_night;
static dgx_ui_t json_light;

static void menu(void)
{
    static const dgx_ui_picture_name_t  pictures[] = {{"clock", &tile_pictures[0], 0}, {"light", &tile_pictures[1], 0}, {"climate", &tile_pictures[2], 0},
                                                      {"music", &tile_pictures[3], 0}, {"timer", &tile_pictures[4], 0}, {"settings", &tile_pictures[5], 0}};
    static const dgx_ui_on_event_name_t handlers[] = {DGX_UI_ACTION_NAME(page), DGX_UI_ACTION_NAME(back)};
    static const dgx_ui_context_name_t  contexts[] = {{"light", &json_light, true}};
    static const dgx_ui_value_name_t    values[]   = {{"ceiling", &menu_ceiling}, {"ceiling_level", &menu_ceiling_level}, {"scene", &menu_scene}};
    static both_t b;
    if (!begin(&b, "menu", (dgx_ui_load_names_t){.pictures = pictures, .picture_count = 6, .handlers = handlers, .handler_count = 2, .contexts = contexts,
                                                .context_count = 1, .values = values, .value_count = 3})) {
        ++check_failures;
        return;
    }
    dgx_ui_init(&json_light, NULL, 0, 1);
    void *light_memory = load_page(&b, "menu/main/light.json", &json_light);
    static int32_t tcl_ceiling, tcl_scene;
    CHECK(dgx_tcl_link_int(&b.tcl, "ceiling", &tcl_ceiling) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "scene", &tcl_scene) == DGX_TCL_OK);
    CHECK(dgx_tcl_step(&b.tcl, 0, 100000) == -1 && script_errors == 0);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000);
    /* the tile Light: the JSON's action opens its page, the Tcl's -command its toplevel */
    for (int k = 0; k < NODES; ++k) {
        const dgx_ui_widget_t *w = dgx_ui_node(&b.json_ui, k) ? dgx_ui_node(&b.json_ui, k)->widget : NULL;
        if (w && w->picture == &tile_pictures[1]) menu_tile_light = k;
    }
    tap(&b, menu_tile_light, 100);
    dgx_tcl_step(&b.tcl, 150, 100000);
    CHECK(json_light.under == &b.json_ui && script_errors == 0);
    CHECK(differ(&b, 200, NULL) == 0);
    /* on the page: the switch Ceiling, then the radio Night */
    for (int k = 0; k < NODES; ++k) {
        const dgx_ui_node_t *n = dgx_ui_node(&json_light, k);
        if (!n || !n->widget) continue;
        if (n->widget->kind == DGX_UI_SWITCH) menu_ceiling_switch = k;
        if (n->widget->kind == DGX_UI_RADIO && n->widget->step == 2) menu_night = k;
        if (n->widget->kind == DGX_UI_BUTTON) menu_back = k;
    }
    const dgx_ui_node_t *n = dgx_ui_node(&json_light, menu_ceiling_switch);
    tap_at(&b, n->x + n->w / 2, n->y + n->h / 2, 300);
    dgx_tcl_step(&b.tcl, 350, 100000);
    CHECK(menu_ceiling == 0 && tcl_ceiling == 0 && script_errors == 0);
    CHECK(differ(&b, 400, NULL) == 0);
    n = dgx_ui_node(&json_light, menu_night);
    tap_at(&b, n->x + n->w / 2, n->y + n->h / 2, 500);
    dgx_tcl_step(&b.tcl, 550, 100000);
    CHECK(menu_scene == 2 && tcl_scene == 2 && script_errors == 0);
    CHECK(differ(&b, 600, NULL) == 0);
    /* <: both pages closed, the tiles again */
    n = dgx_ui_node(&json_light, menu_back);
    tap_at(&b, n->x + n->w / 2, n->y + n->h / 2, 700);
    dgx_tcl_step(&b.tcl, 750, 100000);
    CHECK(json_light.under == NULL && script_errors == 0);
    CHECK(differ(&b, 800, NULL) == 0);
    end(&b);
    dgx_ui_free(&json_light);
    free(light_memory);
}

/* ---- numbers that are fractions ---- */

static int32_t whole_wanted = 215, whole_room = 235, whole_part = 45, whole_bytes = 45, whole_outside = 187;
static int     whole_slider, whole_dial;

static void fractions(void)
{
    static const dgx_ui_value_name_t values[] = {{"wanted", &whole_wanted}, {"room", &whole_room}, {"part", &whole_part}, {"bytes", &whole_bytes}, {"outside", &whole_outside}};
    static const dgx_ui_id_name_t    ids[]    = {{"slider", &whole_slider}, {"dial", &whole_dial}};
    static both_t b;
    if (!begin_files(&b, "fractions", "fractions", "tcl/fractions.json", "tcl/fractions_look.json",
                     (dgx_ui_load_names_t){.values = values, .value_count = 5, .ids = ids, .id_count = 2})) {
        ++check_failures;
        return;
    }
    /* what the script found wrong, the value of the whole page after a touch, for the script to compare, and how many
       times its -command ran */
    static int32_t wrong, tenths, moves;
    CHECK(dgx_tcl_link_int(&b.tcl, "wrong", &wrong) == DGX_TCL_OK && dgx_tcl_link_int(&b.tcl, "tenths_now", &tenths) == DGX_TCL_OK &&
          dgx_tcl_link_int(&b.tcl, "moves", &moves) == DGX_TCL_OK);
    CHECK(dgx_tcl_step(&b.tcl, 0, 1000000) == 3000); /* the script's first after */
    CHECK(wrong == 0 && script_errors == 0);
    /* wanted, room, outside, part and bytes held for the widgets there; what those destroyed showed let go, a mark's too */
    int held = 0;
    for (const dgx_ui_tcl_binding_t *shown = b.set.bindings; shown; shown = shown->next) ++held;
    CHECK(held == 5);
    int inked;
    CHECK(differ(&b, 0, &inked) == 0 && inked > 2000);
    /* the dial a step up by the key */
    more(&b, whole_dial);
    tenths = whole_wanted;
    dgx_tcl_step(&b.tcl, 50, 100000);
    CHECK(whole_wanted == 220 && moves == 1);
    CHECK(differ(&b, 100, NULL) == 0);
    /* the slider touched along its length: the same step on both, the dial after it in the band of the value */
    const dgx_ui_node_t *slider = dgx_ui_node(&b.json_ui, whole_slider);
    for (int k = 0; k <= 20; ++k) {
        const uint32_t ms     = 200u + 100u * (uint32_t)k;
        const int32_t  before = whole_wanted, moved = moves;
        tap_at(&b, slider->x + (slider->w - 1) * k / 20, slider->y + slider->h / 2, ms);
        tenths = whole_wanted;
        dgx_tcl_step(&b.tcl, ms + 60, 100000);
        CHECK(moves == moved + (whole_wanted != before));
        CHECK(differ(&b, ms + 70, NULL) == 0);
    }
    CHECK(whole_wanted == 310 && wrong == 0 && script_errors == 0);
    /* the mark of the dial alone moved: by the script at these times, here by hand */
    static const int32_t marks[] = {253, 990, DGX_UI_NO_MARK, 161};
    for (uint32_t k = 0; k < 4; ++k) {
        const int before = differ(&b, 2990 + 100 * k, NULL);
        whole_outside = marks[k];
        dgx_tcl_step(&b.tcl, 3000 + 100 * k, 100000);
        CHECK(before == 0 && differ(&b, 3010 + 100 * k, NULL) == 0);
    }
    CHECK(script_errors == 0);
    end(&b);
}

#define CHECK_TOLD(expected) \
    do { \
        if (strcmp(told, expected)) fprintf(stderr, "told %s\n", told); \
        CHECK(!strcmp(told, expected)); \
    } while (0)

/* what winfo tells of a screen of width x height pixels at a point of so many sixteenths of a pixel, no screen told when
   width is 0, in points and in millimetres, and whether the script's page stacks down */
static void screen(int width, int height, int sixteenths, int wide, int high, int wide_mm, int high_mm, bool down)
{
    char   path[512];
    size_t size = 0;
    snprintf(path, sizeof path, "%s/screen.dgxt", modules_dir);
    char *module = read_file(path, &size);
    CHECK(module != NULL);
    if (!module) return;
    dgx_ui_node_t nodes[4];
    dgx_ui_t      ui;
    dgx_ui_init16(&ui, nodes, 4, sixteenths);
    if (width) dgx_ui_screen(&ui, width, height, 0);
    dgx_tcl_memory_t       memory = DGX_TCL_MEMORY_HEAP(256 * 1024);
    const dgx_tcl_config_t config = {.memory = &memory, .output = output, .error = failed};
    dgx_tcl_t              tcl;
    dgx_tcl_unit_t         unit;
    dgx_ui_tcl_t           set;
    int32_t                told_wide = -1, told_high = -1, told_wide_mm = -1, told_high_mm = -1, by_widget = -1, refused = -1;
    CHECK(dgx_tcl_init(&tcl, &config) == DGX_TCL_OK && dgx_ui_tcl_begin(&set, &tcl, &ui, NULL) == DGX_TCL_OK);
    CHECK(dgx_tcl_link_int(&tcl, "wide", &told_wide) == DGX_TCL_OK && dgx_tcl_link_int(&tcl, "high", &told_high) == DGX_TCL_OK);
    CHECK(dgx_tcl_link_int(&tcl, "wide_mm", &told_wide_mm) == DGX_TCL_OK && dgx_tcl_link_int(&tcl, "high_mm", &told_high_mm) == DGX_TCL_OK);
    CHECK(dgx_tcl_link_int(&tcl, "by_widget", &by_widget) == DGX_TCL_OK && dgx_tcl_link_int(&tcl, "refused", &refused) == DGX_TCL_OK);
    CHECK(dgx_tcl_load(&tcl, module, size, &unit) == DGX_TCL_OK && dgx_tcl_start(&tcl, &unit, 0) == DGX_TCL_OK);
    dgx_tcl_step(&tcl, 0, 100000);
    CHECK(script_errors == 0 && told_wide == wide && told_high == high);
    CHECK(told_wide_mm == wide_mm && told_high_mm == high_mm && by_widget == wide && refused == 1);
    CHECK(ui.count == 2 && ((dgx_ui_node(&ui, 0)->widget->flags & DGX_UI_COLUMN) != 0) == down);
    dgx_ui_tcl_end(&set);
    dgx_tcl_deinit(&tcl);
    dgx_ui_free(&ui);
    free(module);
}

/* the values of a chart's series given at once: a list, vectors the program lends, and what is refused */
static void chart_values(void)
{
    char   path[512];
    size_t size = 0;
    snprintf(path, sizeof path, "%s/chart.dgxt", modules_dir);
    char *module = read_file(path, &size);
    CHECK(module != NULL);
    if (!module) return;
    static float    float_values[4] = {-1.75f, 2e10f, NAN, 7.5f};
    static uint8_t  byte_values[4]  = {0, 127, 128, 255};
    static int16_t  row_values[6]   = {-300, 2, -1, 3, 400, -1};
    static int32_t  one_value[1]    = {42};
    static uint16_t color_values[4];
    static dgx_tcl_vector_t floats = DGX_TCL_VECTOR(DGX_TCL_VECTOR_FLOAT, float_values, 4), bytes = DGX_TCL_VECTOR(DGX_TCL_VECTOR_UINT8, byte_values, 4),
                            single = DGX_TCL_VECTOR(DGX_TCL_VECTOR_INT32, one_value, 1), colors = DGX_TCL_VECTOR(DGX_TCL_VECTOR_RGB565, color_values, 4);
    /* two columns of a vector of rows of three */
    static dgx_tcl_vector_t columns = {.data = row_values, .count = 4, .width = 2, .height = 2, .stride = 3, .kind = DGX_TCL_VECTOR_INT16};
    dgx_ui_node_t nodes[8];
    dgx_ui_t      ui;
    dgx_ui_init16(&ui, nodes, 8, 16);
    dgx_ui_screen(&ui, 320, 240, 0);
    dgx_tcl_memory_t       memory = DGX_TCL_MEMORY_HEAP(256 * 1024);
    const dgx_tcl_config_t config = {.memory = &memory, .output = output, .error = failed};
    dgx_tcl_t              tcl;
    dgx_tcl_unit_t         unit;
    dgx_ui_tcl_t           set;
    int32_t                told = -1;
    CHECK(dgx_tcl_init(&tcl, &config) == DGX_TCL_OK && dgx_ui_tcl_begin(&set, &tcl, &ui, NULL) == DGX_TCL_OK);
    CHECK(dgx_tcl_add_commands(&tcl, &dgx_tcl_vector_commands, NULL) == DGX_TCL_OK && dgx_tcl_link_int(&tcl, "told", &told) == DGX_TCL_OK);
    static const struct {
        const char       *name;
        dgx_tcl_vector_t *vector;
    } lent[] = {{"&floats", &floats}, {"&bytes", &bytes}, {"&columns", &columns}, {"&single", &single}, {"&colors", &colors}};
    for (size_t k = 0; k < sizeof lent / sizeof *lent; ++k)
        CHECK(dgx_tcl_ref_add(&tcl, lent[k].name, &dgx_tcl_vector_vector_type, lent[k].vector) == DGX_TCL_OK);
    CHECK(dgx_tcl_load(&tcl, module, size, &unit) == DGX_TCL_OK && dgx_tcl_start(&tcl, &unit, 0) == DGX_TCL_OK);
    dgx_tcl_step(&tcl, 0, 100000);
    CHECK(script_errors == 0 && set.all != NULL);
    dgx_ui_chart_data_t *shift = NULL, *sweep = NULL, *one = NULL;
    for (dgx_ui_tcl_widget_t *w = set.all; w; w = w->next) {
        const dgx_ui_chart_t *chart = w->widget.own;
        if (!chart) continue;
        *(chart->series_count == 2 ? &shift : chart->data->count == 1 ? &one : &sweep) = chart->data;
    }
    CHECK(shift && sweep && one);
    if (shift && sweep && one) {
#define PLACES(data, series, a, b, c, d) \
    ((data)->values[series][(data)->first] == (a) && (data)->values[series][((data)->first + 1) % 4] == (b) && \
     (data)->values[series][((data)->first + 2) % 4] == (c) && (data)->values[series][((data)->first + 3) % 4] == (d))
        CHECK(PLACES(shift, 0, 2, DGX_CHART_GAP, 4, 5) && shift->first == 1);
        CHECK(PLACES(shift, 1, DGX_CHART_GAP, DGX_CHART_GAP, DGX_CHART_GAP, 50));
        CHECK(PLACES(sweep, 0, 10, 20, 30, 40));
        const int32_t version = shift->version;
        dgx_tcl_step(&tcl, 20, 100000);
        CHECK(PLACES(shift, 0, -1, INT32_MAX, DGX_CHART_GAP, 7) && shift->version == version + 2 && shift->changed_count == 4);
        CHECK(PLACES(shift, 1, 0, 127, 128, 255));
        CHECK(PLACES(sweep, 0, -300, 2, 3, 400));
        CHECK(one->values[0][0] == 42);
        dgx_tcl_step(&tcl, 40, 100000);
        dgx_tcl_step(&tcl, 60, 100000);
        CHECK(PLACES(sweep, 0, 50, 90, 130, 170));
        CHECK(told == 7 && script_errors == 0 && shift->version == version + 2 && PLACES(shift, 0, -1, INT32_MAX, DGX_CHART_GAP, 7));
#undef PLACES
    }
    dgx_ui_tcl_end(&set);
    dgx_tcl_deinit(&tcl);
    dgx_ui_free(&ui);
    free(module);
}

/* what winfo tells of the widgets of a tree at a point of a pixel and a half */
static void window(void)
{
    char   path[512];
    size_t size = 0;
    snprintf(path, sizeof path, "%s/window.dgxt", modules_dir);
    char *module = read_file(path, &size);
    CHECK(module != NULL);
    if (!module) return;
    dgx_ui_node_t nodes[8];
    dgx_ui_t      ui;
    dgx_ui_init16(&ui, nodes, 8, 24);
    dgx_ui_screen(&ui, 480, 360, 0);
    dgx_tcl_memory_t       memory = DGX_TCL_MEMORY_HEAP(256 * 1024);
    const dgx_tcl_config_t config = {.memory = &memory, .output = output, .error = failed};
    dgx_tcl_t              tcl;
    dgx_tcl_unit_t         unit;
    dgx_ui_tcl_t           set;
    char                   told[160] = "";
    CHECK(dgx_tcl_init(&tcl, &config) == DGX_TCL_OK && dgx_ui_tcl_begin(&set, &tcl, &ui, NULL) == DGX_TCL_OK);
    CHECK(dgx_tcl_link_str(&tcl, "told", told, sizeof told) == DGX_TCL_OK);
    CHECK(dgx_tcl_load(&tcl, module, size, &unit) == DGX_TCL_OK && dgx_tcl_start(&tcl, &unit, 0) == DGX_TCL_OK);
    /* not laid yet: 1, as Tk; the page not open: neither it is shown nor what is in it, though that is mapped */
    dgx_tcl_step(&tcl, 0, 100000);
    CHECK_TOLD("1 1 1 1 1 1 1 11 11 11 00 10 0 0 0 0 -1 -1");
    dgx_ui_layout(&ui);
    dgx_ui_tcl_pointer(&set, 150, 61, true); /* the finger down, and up before the next step */
    dgx_tcl_step(&tcl, 20, 100000);
    dgx_ui_tcl_pointer(&set, 150, 61, false);
    CHECK_TOLD("51 20 40 1 1 320 240 11 11 11 00 10 10 10 71 5 100 40");
    /* the box hidden: what is in it is mapped and not seen. The page open */
    dgx_ui_layout(&ui);
    for (dgx_ui_tcl_widget_t *w = set.all; w; w = w->next)
        if (w->page) CHECK(dgx_ui_layout(w->page));
    dgx_tcl_step(&tcl, 40, 100000);
    CHECK_TOLD("51 20 40 70 320 320 240 11 11 10 11 11 10 10 71 5 -1 -1");
    /* the page closed, the box destroyed */
    dgx_tcl_step(&tcl, 60, 100000);
    CHECK_TOLD("00 1 1 1 0 0 0 1 {bad window path name \".inside\"}");
    CHECK(script_errors == 0);
    dgx_ui_tcl_end(&set);
    dgx_tcl_deinit(&tcl);
    dgx_ui_free(&ui);
    free(module);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: test_tcl <directory of the modules> <examples>\n");
        return 2;
    }
    modules_dir = argv[1], examples_dir = argv[2];
    thermostat();
    thermostat_json();
    controls();
    dashboard();
    dashboard_json();
    menu();
    fractions();
    screen(320, 240, 16, 320, 240, 0, 0, false); /* no millimetres told yet */
    dgx_ui_screen_mm(49, 73);
    screen(320, 480, 16, 320, 480, 49, 73, true);
    screen(800, 1280, 40, 320, 512, 49, 73, true);
    screen(480, 320, 24, 320, 213, 73, 49, false); /* the whole points that fit; the display told standing, the screen lies */
    screen(0, 0, 16, 0, 0, 49, 73, false);         /* no screen told yet: the millimetres as they were told */
    window();
    chart_values();
    CHECK_DONE();
}
