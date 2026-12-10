/* Milestone 3 test: the sound, to measure in an emulator's recording.
   Half a second each of A4 (440 Hz), A5 (880), A2 (110), C2 (65, the
   lowest the table has) and C7 (2093), a second apart; then a C major
   chord; then every effect, a second apart. */
#include "a3hw.h"
#include "a3sound.h"

static void gap(void) {
    silence(1000);
}

void main(void) {
    gfx_init();
    snd_init();
    scr_puts(1, 1, "UNO FOR THE APPLE III", COL_NORMAL);
    scr_puts(1, 2, "MILESTONE 3 SOUND TEST", COL_NORMAL);
    wait_vsync();
    gap();
    note(69, 500); gap();
    note(81, 500); gap();
    note(45, 500); gap();
    note(36, 500); gap();
    note(96, 500); gap();
    chord(72, 76, 79, 500); gap();
    sfx_card_play(); gap();
    sfx_invalid(); gap();
    sfx_draw(); gap();
    sfx_draw_multi(4); gap();
    sfx_skip(); gap();
    sfx_reverse(); gap();
    sfx_uno(); gap();
    sfx_win(); gap();
    sfx_challenge_success(); gap();
    sfx_challenge_fail();
    scr_puts(1, 4, "DONE", COL_NORMAL);
    for (;;) wait_vsync();
}
