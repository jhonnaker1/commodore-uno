/* Keyboard input for the TRS-80 Model 4, from the key queue m4hw.c
   fills. The arrow keys move the cursor (or comma and period, as on the
   Amiga), up or U draws, and ENTER or the space bar plays. */
#include "input.h"
#include "m4hw.h"
#include "ui.h"

static unsigned char quick_select = IN_NONE;

unsigned char joy_state(void) {
    return 0;
}

static unsigned char from_key(int k) {
    switch (k) {
    case 0x1C: case ',': return IN_LEFT;
    case 0x1D: case '.': return IN_RIGHT;
    case 0x1E: case 'u': return IN_UP;        /* draw */
    case 0x1F: return IN_DOWN;
    case ' ': case '\r': return IN_FIRE;
    default: break;
    }
    if (ui_mode() != UI_MODE_GAME) return 0;
    if (k >= '1' && k <= '9') quick_select = (unsigned char)(ui_hand_first() + (k - '1'));
    else if (k == '0') quick_select = (unsigned char)(ui_hand_first() + 9);
    else if (k >= 'a' && k <= 'j') quick_select = (unsigned char)(ui_hand_first() + 10 + (k - 'a'));
    return 0;
}

unsigned char joy_pressed(void) {
    int k;
    quick_select = IN_NONE;
    k = gfx_next_key();
    if (k) return from_key(k);
    return 0;
}

unsigned char joy_quick_select(void) {
    return quick_select;
}
