/*
 * A chart from a description, dgx_ui_load(): "data", a context of the program's values, and "series", their list, on a
 * widget of "own". The series laid with their names and units copied into the load's memory, the widget's value the
 * values' version and its own the chart; the need counted as the load lays. Refused: series with no data and data with
 * no series, a "value" beside them, either on another kind, a page's tree as the values, no series or more than
 * DGX_UI_CHART_MOST, a key of a series unknown or twice, a kind unknown, decimals past 9, a string of the wrong type.
 * And a ring's "mark", the other thing "own" holds: a value by its name, on the widget's range; refused beside a chart,
 * on another kind, and by a name the values have not.
 */
#include <string.h>

#include "check.h"
#include "dgx_ui_chart.h"
#include "dgx_ui_load.h"
#include "dgx_ui_paint.h"

static int32_t             temperature[8], rain[8], other;
static dgx_ui_chart_data_t day = DGX_UI_CHART_DATA(8, temperature, rain);
static dgx_ui_node_t       page_nodes[2];
static dgx_ui_t            page;

static const dgx_ui_look_name_t    looks[]    = {DGX_UI_LOOK_NAME(chart), DGX_UI_LOOK_NAME(ring)};
static const dgx_ui_value_name_t   values[]   = {{"other", &other}};
static const dgx_ui_context_name_t contexts[] = {{"day", &day, false}, {"settings", &page, true}};
static const dgx_ui_load_names_t   names      = {.looks = looks, .look_count = 2, .values = values, .value_count = 1, .contexts = contexts, .context_count = 2};

static dgx_ui_node_t nodes[8];
static dgx_ui_t      tree;
static uint8_t       room[2048] __attribute__((aligned(8)));

/* the description loaded: the root's index, or -1 with the error's code in *code and its name in name */
static int load(const char *json, int *code, char name[24])
{
    dgx_ui_load_need_t  need;
    dgx_ui_load_error_t err  = {0};
    *code                    = 0;
    if (!dgx_ui_load_need(json, strlen(json), &names, &need, &err)) {
        *code = err.code, memcpy(name, err.name, 24);
        return -1;
    }
    dgx_ui_init(&tree, nodes, 8, 1);
    const int root = dgx_ui_load(&tree, -1, json, strlen(json), &names, room, need.bytes, &err);
    if (root < 0) *code = err.code, memcpy(name, err.name, 24);
    return root;
}

static bool refused(const char *json, int code, const char *name)
{
    int  got;
    char said[24] = "";
    if (load(json, &got, said) >= 0) {
        dgx_ui_free(&tree);
        return false;
    }
    return got == code && (!name || strcmp(said, name) == 0);
}

#define TOP(widget) "{\"dgx-ui\": 1, \"tree\": " widget "}"

int main(void)
{
    dgx_ui_init(&page, page_nodes, 2, 1);
    int  code;
    char name[24];
    const int root = load(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"step\": 6, \"min\": -50, \"max\": 400,"
                              " \"series\": [{\"name\": \"Temp \\u00b0\", \"kind\": \"curve\", \"area\": true, \"decimals\": 1, \"unit\": \"\\u00b0\"},"
                              " {\"kind\": \"bars\", \"right\": true, \"hidden\": false}, {\"name\": \"Wind\", \"hidden\": true}]}"),
                         &code, name);
    CHECK(root >= 0);
    const dgx_ui_widget_t *w = dgx_ui_widget(&tree, root);
    const dgx_ui_chart_t  *c = w->own;
    CHECK(w->kind == DGX_UI_OWN && w->look == &dgx_ui_look_chart && w->value == &day.version && w->step == 6 && w->min == -50 && w->max == 400);
    CHECK(c && c->data == &day && c->series_count == 3);
    CHECK(strcmp(c->series[0].name, "Temp \xc2\xb0") == 0 && c->series[0].kind == DGX_CHART_CURVE && c->series[0].flags == DGX_CHART_AREA &&
          c->series[0].decimals == 1 && strcmp(c->series[0].unit, "\xc2\xb0") == 0);
    CHECK(c->series[1].name == NULL && c->series[1].unit == NULL && c->series[1].kind == DGX_CHART_BARS && c->series[1].flags == DGX_CHART_RIGHT);
    CHECK(strcmp(c->series[2].name, "Wind") == 0 && c->series[2].kind == DGX_CHART_LINE && c->series[2].flags == DGX_CHART_HIDDEN);
    /* laid in the load's memory, not pointing into the text */
    CHECK((const uint8_t *)c >= room && (const uint8_t *)c < room + sizeof room && (const uint8_t *)c->series[0].name < room + sizeof room);
    dgx_ui_free(&tree);

    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"series\": [{}]}"), DGX_UI_LOAD_MISSING, "data"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\"}"), DGX_UI_LOAD_MISSING, "series"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"value\": \"other\", \"series\": [{}]}"), DGX_UI_LOAD_FIELD, "value"));
    CHECK(refused(TOP("{\"kind\": \"box\", \"data\": \"day\", \"series\": [{}]}"), DGX_UI_LOAD_FIELD, NULL));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"settings\", \"series\": [{}]}"), DGX_UI_LOAD_FIELD, "data"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"night\", \"series\": [{}]}"), DGX_UI_LOAD_UNKNOWN, "night"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": []}"), DGX_UI_LOAD_RANGE, "series"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{}, {}, {}, {}, {}]}"), DGX_UI_LOAD_RANGE, "series"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"colour\": 1}]}"), DGX_UI_LOAD_KEY, "colour"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"name\": \"a\", \"name\": \"b\"}]}"), DGX_UI_LOAD_KEY, "name"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"kind\": \"pie\"}]}"), DGX_UI_LOAD_RANGE, "pie"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"decimals\": 10}]}"), DGX_UI_LOAD_RANGE, NULL));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"name\": 5}]}"), DGX_UI_LOAD_SYNTAX, NULL));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": [{\"area\": 1}]}"), DGX_UI_LOAD_SYNTAX, NULL));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"series\": {}}"), DGX_UI_LOAD_SYNTAX, NULL));
    const int ring = load(TOP("{\"kind\": \"own\", \"look\": \"ring\", \"flags\": [\"stretch\"], \"mark\": \"other\", \"min\": 10, \"max\": 20}"), &code, name);
    CHECK(ring >= 0);
    w = dgx_ui_widget(&tree, ring);
    const dgx_ui_mark_t *mark = w->own;
    CHECK(w->flags == (DGX_UI_STRETCH | DGX_UI_MARKED) && !w->value && mark && mark->value == &other && mark->min == mark->max);
    CHECK((const uint8_t *)mark >= room && (const uint8_t *)(mark + 1) <= room + sizeof room);
    other = 15;
    CHECK(dgx_ui_mark_of(dgx_ui_node(&tree, ring)) == 1 + 32767 / 2);
    dgx_ui_free(&tree);
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"chart\", \"data\": \"day\", \"mark\": \"other\", \"series\": [{}]}"), DGX_UI_LOAD_FIELD, "mark"));
    CHECK(refused(TOP("{\"kind\": \"slider\", \"look\": \"ring\", \"mark\": \"other\"}"), DGX_UI_LOAD_FIELD, "mark"));
    CHECK(refused(TOP("{\"kind\": \"own\", \"look\": \"ring\", \"mark\": \"nobody\"}"), DGX_UI_LOAD_UNKNOWN, "nobody"));
    dgx_ui_free(&page);
    CHECK_DONE();
}
