/*
 * InfoNES Y1 Keymap
 * Rockbox Y1 port of InfoNES emulator
 *
 * Maps Y1 scroll wheel and buttons to NES controller inputs.
 * Based on masterplan section 4.1.
 */

#include "plugin.h"
#include "infones.h"

static const struct plugin_api *rb;

/* NES controller button bits (from InfoNES) */
#define NES_KEY_A       0x01
#define NES_KEY_B       0x02
#define NES_KEY_SELECT  0x04
#define NES_KEY_START   0x08
#define NES_KEY_UP      0x10
#define NES_KEY_DOWN    0x20
#define NES_KEY_LEFT    0x40
#define NES_KEY_RIGHT   0x80

/* Wheel -> D-pad mapping */
static int y1_read_input(void)
{
    int keys = 0;
    int btn = rb->button_get(false);

    /* D-Pad: Use wheel for left/right, center+wheel for up/down */
    if (btn & BUTTON_SCROLL_FWD)  keys |= NES_KEY_RIGHT;
    if (btn & BUTTON_SCROLL_BACK) keys |= NES_KEY_LEFT;

    /* Vertical: Long scroll segments or button combo */
    if (btn & BUTTON_SCROLL_FWD && btn & BUTTON_CENTER)  keys |= NES_KEY_DOWN;
    if (btn & BUTTON_SCROLL_BACK && btn & BUTTON_CENTER) keys |= NES_KEY_UP;

    /* Buttons */
    if (btn & BUTTON_CENTER)      keys |= NES_KEY_A;
    if (btn & BUTTON_MENU)        keys |= NES_KEY_B;
    if (btn & BUTTON_CENTER_LONG) keys |= NES_KEY_START;
    if (btn & BUTTON_PLAY)        keys |= NES_KEY_SELECT;

    return keys;
}

/* Export for InfoNES core */
int infones_read_input(void)
{
    return y1_read_input();
}
