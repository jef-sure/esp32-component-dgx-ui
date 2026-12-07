#include <stdlib.h>
#include <time.h>

#include "board_setup.h"
#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "clock_net.h"      /* made from clock_net.json: clock_net_add() */
#include "clock_net_look.h" /* made from clock_net_look.json: clock_net_look_appearance */
#include "dgx_fonts.h" /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */
#include "dgx_ui_run.h"

void app_main(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); /* the time zone: Berlin */
    tzset();
    /* the display, then its touch, before the first picture */
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    board_touch_t touch;
    const bool    touched = board_touch_start(&display, &touch);
    /* Wi-Fi: with no network kept, a QR code on the display for the phone, and a restart once it gave one; with one,
       a connection in the background and the clock set from the network */
    board_setup_start(&(board_setup_t){.name = "CLOCK", .pop = "morphing", .screen = board_dgx_screen(&display)});
    /* the page and the loop of dgx-ui in this task */
    dgx_ui_run(&(dgx_ui_run_t){.scr        = board_dgx_screen(&display),
                               .appearance = &clock_net_look_appearance,
                               .page       = clock_net_add,
                               .pointer    = touched ? board_dgx_di_pointer(&touch) : NULL,
                               .mm_w       = display.mm_w,
                               .mm_h       = display.mm_h,
                               .unit16     = DGX_FONTS_SCALE16}); /* grown with its fonts in pt, as DGX made them */
}
