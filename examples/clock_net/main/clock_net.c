#include <stdint.h>
#include <time.h>

#include "board_setup.h"
#include "clock_net.h" /* made from clock_net.json: declares clock_net_tick(), the value seconds and the ids */
#include "dgx_ui_text.h"

/* the second of the minute, which the bar under the time shows ("value": "seconds" of clock_net.json) */
int32_t seconds;

/* The label of the time, told every second by its "tick_ms": the time, the date and the second once the network has
   set the clock, and the state of the connection under them. Until then the time counts from the start. */
void clock_net_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    static const char *const days[]   = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char *const months[] = {"January", "February", "March",     "April",   "May",      "June",
                                         "July",    "August",   "September", "October", "November", "December"};
    if (what != DGX_UI_EVENT_TICK) return;
    const time_t now = time(NULL);
    struct tm    at;
    localtime_r(&now, &at);
    dgx_ui_text_printf(ui, i, "%02d:%02d", at.tm_hour, at.tm_min);
    seconds = at.tm_sec; /* the painter reads the value's place at the start of its next pass */
    if (board_setup_has_time()) dgx_ui_text_printf(ui, clock_net_date, "%s, %d %s", days[at.tm_wday], at.tm_mday, months[at.tm_mon]);
    dgx_ui_text_set(ui, clock_net_network, !board_setup_connected() ? "no network" : board_setup_has_time() ? "Wi-Fi" : "waiting for the time");
}
