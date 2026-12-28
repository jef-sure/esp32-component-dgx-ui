#include <stdio.h>

#include "boards_dgx_ui.h"
#include "dgx_vscreen.h"
#include "probe.h"      /* made from probe.json: probe_add() */
#include "probe_look.h" /* made from probe_look.json: probe_look_appearance */

/* bands: the loop on a screen in memory, drawn by the bands and ended by its first message; refused: the same on a
   screen of 1 bit, which they do not draw */
enum { TICK = 1 };

static bool ends(dgx_ui_t *ui, const dgx_ui_msg_t *msg, void *ctx)
{
    return false;
}

static bool drawn_by_bands(int bits)
{
    dgx_screen_t *scr = dgx_vscreen_init(320, 240, bits, DgxScreenRGB);
    if (!scr) return false;
    bool ran = dgx_ui_run(&(dgx_ui_run_t){.scr          = scr,
                                          .appearance   = &probe_look_appearance,
                                          .page         = probe_add,
                                          .tickers      = (const dgx_ui_run_ticker_t[]){{TICK, 100}},
                                          .ticker_count = 1,
                                          .message      = ends,
                                          .drawing      = &dgx_ui_drawing_bands});
    int  lit = 0;
    for (int y = 0; y < 240; ++y)
        for (int x = 0; x < 320; ++x) lit += dgx_get_pixel(scr, x, y) != 0;
    scr->destroy(&scr);
    return ran && lit > 0;
}

void app_main(void)
{
    const bool deep = drawn_by_bands(16), one_bit = drawn_by_bands(1);
    printf("bands: %s\nrefused: %s\n", deep ? "yes" : "no", one_bit ? "no" : "yes"), fflush(stdout);
    /* the page on the display of the board, its touch too: the loop of dgx-ui runs in this task */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance = &probe_look_appearance, .page = probe_add});
}
