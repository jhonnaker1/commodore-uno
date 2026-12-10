/* Sound effects for the Apple III, on its speaker: one bit, flipped by
   each touch of C030h, as on the Apple II. (It has a 6-bit DAC too,
   which UNO leaves alone.)

   The tunes are the ADAM port's, the Mac's (mac/src/macsound.c): MIDI
   note numbers and lengths in milliseconds. A note is a square wave from
   a3_square() (a3tone.s), a timed loop; interrupts are off, so its
   timing is the loop's. The speaker has one voice, so a chord is played
   as a fast arpeggio of its three notes.

   The table holds, for MIDI notes 36 to 96, the loop count between flips
   and the flips a second, twice the pitch. A flip takes 20 cycles a loop
   and 36 more, and the 6502 runs 1.509 million cycles a second with the
   screen on: both fitted to the pitches measured in milestone 3, the
   same in MAME and BMApple3. Made by:

     F = 1509000; f = 440 * 2 ** ((n - 69) / 12)
     half = round((F / (2 * f) - 36) / 20); flips = round(2 * f)

   A note blocks, as on the Apple II: keys pressed meanwhile wait in the
   keyboard's latch (the last one) until wait_vsync() reads it. */
#include "a3sound.h"
#include "a3hw.h"

#define LOW_NOTE 36
#define HIGH_NOTE 96

static const unsigned int half[HIGH_NOTE - LOW_NOTE + 1] = {
    575, 543, 512, 483, 456, 430, 406, 383,
    362, 341, 322, 304, 287, 270, 255, 241,
    227, 214, 202, 191, 180, 170, 160, 151,
    142, 134, 127, 119, 113, 106, 100, 94,
    89, 84, 79, 75, 70, 66, 62, 59,
    55, 52, 49, 46, 44, 41, 39, 36,
    34, 32, 30, 29, 27, 25, 24, 22,
    21, 20, 18, 17, 16
};

static const unsigned int flips[HIGH_NOTE - LOW_NOTE + 1] = {
    131, 139, 147, 156, 165, 175, 185, 196,
    208, 220, 233, 247, 262, 277, 294, 311,
    330, 349, 370, 392, 415, 440, 466, 494,
    523, 554, 587, 622, 659, 698, 740, 784,
    831, 880, 932, 988, 1047, 1109, 1175, 1245,
    1319, 1397, 1480, 1568, 1661, 1760, 1865, 1976,
    2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136,
    3322, 3520, 3729, 3951, 4186
};

/* Frames for a length in milliseconds, at least one. */
static unsigned char frames(unsigned int ms)
{
    unsigned int f = (ms * 6 + 50) / 100;
    return f ? (unsigned char)f : 1;
}

static unsigned char clamp(unsigned char midi)
{
    while (midi < LOW_NOTE) midi += 12;
    while (midi > HIGH_NOTE) midi -= 12;
    return (unsigned char)(midi - LOW_NOTE);
}

static void play(unsigned char i, unsigned int ms)
{
    unsigned int clicks = (unsigned int)((unsigned long)flips[i] * ms / 1000);
    if (clicks)
        a3_square(half[i], clicks);
}

void note(unsigned char midi, unsigned int ms)
{
    play(clamp(midi), ms);
}

/* The three notes in turn, 20 ms each, for MS. */
void chord(unsigned char a, unsigned char b, unsigned char c, unsigned int ms)
{
    unsigned char n[3], i = 0;
    n[0] = clamp(a);
    n[1] = clamp(b);
    n[2] = clamp(c);
    while (ms >= 20) {
        play(n[i], 20);
        ms -= 20;
        if (++i == 3) i = 0;
    }
}

void silence(unsigned int ms)
{
    unsigned char f = frames(ms);
    while (f--) wait_vsync();
}

void snd_init(void)
{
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
