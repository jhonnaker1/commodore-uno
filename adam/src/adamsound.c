/* Sound effects for the ADAM, on its SN76489 (port FFh): three square
   wave voices and a noise voice, write-only, a byte at a time.

   The tunes are the Mac port's (mac/src/macsound.c), as the TRS-80 Model
   4 port plays them: MIDI note numbers and lengths in milliseconds. This
   chip has three voices where those machines have one, so UNO and the win
   end on a chord, as on the TI-99/4A, which has the same chip.

   A tone is a latch byte (voice, "frequency", the low 4 bits of a 10 bit
   divider) and a data byte (its high 6 bits); the chip divides its
   3.579545 MHz clock by 32 and by the divider, so the divider for a pitch
   is 111861 / Hz. Ten bits reach down to 109 Hz, about A2 (MIDI 45), so a
   lower note is played an octave up: only the "doesn't match" buzz has
   one. Volume is attenuation, 0 loudest and 15 off.

   Interrupts are off while UNO runs, so an effect plays and then the game
   goes on. Notes last whole frames (wait_vsync(), 60 a second), which
   also keeps the screen and the keyboard going while one plays. */
#include <stdint.h>
#include "adamsound.h"
#include "adamhw.h"

__sfr __at 0xFF PSG;

#define LOW_NOTE 45
#define HIGH_NOTE 96

/* round(111861 / (440 * 2^((n - 69) / 12))) for MIDI notes 45 to 96 */
static const uint16_t divider[HIGH_NOTE - LOW_NOTE + 1] = {
    1017, 960, 906, 855, 807, 762, 719, 679,
    641, 605, 571, 539, 508, 480, 453, 428,
    404, 381, 360, 339, 320, 302, 285, 269,
    254, 240, 226, 214, 202, 190, 180, 170,
    160, 151, 143, 135, 127, 120, 113, 107,
    101, 95, 90, 85, 80, 76, 71, 67,
    64, 60, 57, 53,
};

static void voice(uint8_t v, uint8_t midi, uint8_t atten) {
    uint16_t d;
    while (midi < LOW_NOTE) midi += 12;
    if (midi > HIGH_NOTE) midi = HIGH_NOTE;
    d = divider[midi - LOW_NOTE];
    PSG = 0x80 | (v << 5) | (d & 15);
    PSG = (d >> 4) & 63;
    PSG = 0x90 | (v << 5) | atten;
}

static void voice_off(uint8_t v) {
    PSG = 0x90 | (v << 5) | 15;
}

/* Frames for a length in milliseconds, at least one. */
static uint8_t frames(unsigned int ms) {
    unsigned int f = (ms * 6 + 50) / 100;
    return f ? (uint8_t)f : 1;
}

/* Hold the voices sounding for MS, fading a little as they go: a plucked
   sound rather than a buzz. */
static void hold(uint8_t nvoices, unsigned int ms) {
    uint8_t f = frames(ms), i, v, a;
    for (i = 0; i < f; i++) {
        wait_vsync();
        a = i < 8 ? i / 2 : 4;
        for (v = 0; v < nvoices; v++)
            PSG = 0x90 | (v << 5) | a;
    }
    for (v = 0; v < nvoices; v++)
        voice_off(v);
}

void note(unsigned char midi, unsigned int ms) {
    voice(0, midi, 0);
    hold(1, ms);
}

void chord(unsigned char a, unsigned char b, unsigned char c, unsigned int ms) {
    voice(0, a, 0);
    voice(1, b, 0);
    voice(2, c, 0);
    hold(3, ms);
}

void silence(unsigned int ms) {
    uint8_t f = frames(ms);
    while (f--) wait_vsync();
}

void snd_init(void) {
    PSG = 0x9F;
    PSG = 0xBF;
    PSG = 0xDF;
    PSG = 0xFF;
}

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
    chord(72, 76, 79, 160);
}

void sfx_win(void) {
    note(72, 90);
    note(76, 90);
    note(79, 90);
    note(84, 160);
    silence(60);
    note(79, 90);
    chord(72, 79, 84, 400);
}

void sfx_challenge_success(void) {
    note(74, 80);
    note(81, 140);
}

void sfx_challenge_fail(void) {
    note(62, 90);
    note(55, 180);
}
