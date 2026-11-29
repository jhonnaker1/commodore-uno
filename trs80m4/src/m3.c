/* Milestone 3 calibration: known notes for measuring in a recording.
   A4 (440 Hz), A5 (880 Hz), E2 (82.4 Hz) and C7 (2093 Hz), half a second
   each with a quarter second of silence after each; then the game's
   card, draw and "doesn't match" effects, once alone and once after the
   game's own start-up and thirty frames of its loop, to compare. */
#include "m4sound.h"
#include "m4hw.h"

static void effects(void) {
    sfx_card_play(); silence(400);
    sfx_draw(); silence(400);
    sfx_invalid(); silence(400);
}

void main(void) {
    unsigned char i;
    __asm__("di");
    note(69, 500); silence(250);
    note(81, 500); silence(250);
    note(40, 500); silence(250);
    note(96, 500); silence(250);
    effects();
    gfx_init();
    for (i = 0; i < 30; i++) wait_vsync();
    effects();
    __asm__("ei");
}
