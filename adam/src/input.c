/* Keyboard and joystick input for the ADAM, from the key queue adamhw.c
   fills. The arrow keys (or the joystick) move the cursor, comma and
   period too, as on the Amiga; up or U draws, and RETURN, the space bar
   or fire plays. */
#include "input.h"
#include "adamhw.h"
#include "ui.h"

static unsigned char quick_select = IN_NONE;

unsigned char joy_state(void) {
    return 0;
}

static unsigned char from_key(unsigned char k) {
    switch (k) {
    case 0xA3: case ',': return IN_LEFT;
    case 0xA1: case '.': return IN_RIGHT;
    case 0xA0: case 'u': case 'U': return IN_UP;        /* draw */
    case 0xA2: return IN_DOWN;
    case ' ': case 0x0D: return IN_FIRE;
    default: break;
    }
    if (ui_mode() != UI_MODE_GAME) return 0;
    if (k >= '1' && k <= '9') quick_select = (unsigned char)(k - '1');
    else if (k == '0') quick_select = 9;
    else if (k >= 'a' && k <= 'j') quick_select = (unsigned char)(10 + (k - 'a'));
    else if (k >= 'A' && k <= 'J') quick_select = (unsigned char)(10 + (k - 'A'));
    return 0;
}

unsigned char joy_pressed(void) {
    unsigned char k;
    quick_select = IN_NONE;
    k = gfx_next_key();
    if (k) return from_key(k);
    return 0;
}

unsigned char joy_quick_select(void) {
    return quick_select;
}
