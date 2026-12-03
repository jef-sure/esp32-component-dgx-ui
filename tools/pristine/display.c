/*
 * The display of a program with no boards, which the builder writes beside its page: on the computer a window of DGX of
 * the screen the page was made for; on the chip yours to set up, its bus, its driver and its pins, as dgx-ui's
 * examples/hello sets up the ILI9341 of a CYD. boards gives a board's display, its touch too, in one line.
 */
#include <stddef.h>

#include "dgx_screen.h"

#ifdef DGX_HOST_WINDOW
#include "dgx_host_screen.h"
dgx_screen_t *display_init(void)
{
    return dgx_host_screen_init(@WIDTH@, @HEIGHT@, 16, NULL);
}
#else
dgx_screen_t *display_init(void)
{
    return NULL; /* the display of your board: dgx-ui's examples/hello shows one */
}
#endif
