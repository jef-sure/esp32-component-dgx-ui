#include <stdint.h>
#include <time.h>

#include "clock.h" /* made from clock.json: declares clock_tick(), clock_date, and the value seconds */
#include "dgx_ui_text.h"

/* the second of the minute, which the bar under the time shows ("value": "seconds" of clock.json) */
int32_t seconds;

/* The label of the time, told every second by its "tick_ms": the time, the date and the second. The time is the
   system's, which counts from 00:00 of the first of January 1970 until SNTP or a clock chip sets it. */
void clock_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    static const char *const days[]   = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char *const months[] = {"January", "February", "March",     "April",   "May",      "June",
                                         "July",    "August",   "September", "October", "November", "December"};
    if (what != DGX_UI_EVENT_TICK) return;
    const time_t now = time(NULL);
    struct tm    at;
    localtime_r(&now, &at);
    dgx_ui_text_printf(ui, i, "%02d:%02d", at.tm_hour, at.tm_min);
    dgx_ui_text_printf(ui, clock_date, "%s, %d %s", days[at.tm_wday], at.tm_mday, months[at.tm_mon]);
    seconds = at.tm_sec; /* the painter reads the value's place at the start of its next pass */
}
