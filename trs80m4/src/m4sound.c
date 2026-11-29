/* Sound effects for the TRS-80 Model 4, on its one-bit speaker (OUT 90h).

   A note is a square wave from tone() in tone.s, which counts T-states:
   each half wave takes 26 * delay + 65 of them. The table below is half a
   wave of each MIDI note from C2 (36) to C7 (96), in T-states at the
   Model 4's 4.05504 MHz: round(4055040 / (2 * 440 * 2^((n - 69) / 12))).

   Interrupts are off while UNO runs, so the speaker can't be driven in the
   background: an effect plays, then the game goes on, as on the PET and
   the ZX Spectrum. The tunes are the Mac port's (mac/src/macsound.c), MIDI
   note numbers and lengths in milliseconds. */
#include <stdint.h>
#include "m4sound.h"

void tone(uint16_t halves, uint16_t delay); /* tone.s */
void rest(uint16_t halves, uint16_t delay);

#define LOW_NOTE 36
#define HIGH_NOTE 96
#define T_PER_MS 4055U /* T-states a millisecond, near enough */

static const uint16_t half_wave[HIGH_NOTE - LOW_NOTE + 1] = {
    30999, 29259, 27617, 26067, 24604, 23223, 21919, 20689,
    19528, 18432, 17397, 16421, 15499, 14629, 13808, 13033,
    12302, 11611, 10960, 10345, 9764, 9216, 8699, 8211,
    7750, 7315, 6904, 6517, 6151, 5806, 5480, 5172,
    4882, 4608, 4349, 4105, 3875, 3657, 3452, 3258,
    3075, 2903, 2740, 2586, 2441, 2304, 2175, 2053,
    1937, 1829, 1726, 1629, 1538, 1451, 1370, 1293,
    1221, 1152, 1087, 1026, 969
};

static uint16_t delay_for(uint16_t t) {
    return t > 65 + 26 ? (uint16_t)((t - 65) / 26) : 1;
}

void note(unsigned char midi, unsigned int ms) {
    uint16_t t;
    if (midi < LOW_NOTE) midi = LOW_NOTE;
    if (midi > HIGH_NOTE) midi = HIGH_NOTE;
    t = half_wave[midi - LOW_NOTE];
    tone((uint16_t)((uint32_t)ms * T_PER_MS / t), delay_for(t));
}

void silence(unsigned int ms) {
    /* half waves of a millisecond each */
    rest(ms, delay_for(T_PER_MS));
}

void snd_init(void) {}

void sfx_card_play(void) {
    note(84, 40);
}

void sfx_invalid(void) {
    note(43, 90);
    silence(30);
    note(40, 140);
}

void sfx_draw(void) {
    note(72, 35);
}

void sfx_draw_multi(unsigned char count) {
    unsigned char i;
    if (count > 6) count = 6;
    for (i = 0; i < count; i++) {
        note(67, 45);
        silence(35);
    }
}

void sfx_skip(void) {
    note(76, 60);
    note(64, 80);
}

void sfx_reverse(void) {
    note(64, 50);
    note(71, 50);
    note(64, 70);
}

void sfx_uno(void) {
    note(72, 70);
    note(76, 70);
    note(79, 110);
}

void sfx_win(void) {
    note(72, 90);
    note(76, 90);
    note(79, 90);
    note(84, 160);
    silence(60);
    note(79, 90);
    note(84, 300);
}

void sfx_challenge_success(void) {
    note(74, 80);
    note(81, 140);
}

void sfx_challenge_fail(void) {
    note(62, 90);
    note(55, 180);
}
