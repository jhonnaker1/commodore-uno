#ifndef ADAMSOUND_H
#define ADAMSOUND_H

/* Sound effects for the ADAM, on its SN76489 (adamsound.c). The same
   set as every port's, plus note(), chord() and silence() underneath. */

void note(unsigned char midi, unsigned int ms);
void chord(unsigned char a, unsigned char b, unsigned char c, unsigned int ms);
void silence(unsigned int ms);

void snd_init(void);
void sfx_card_play(void);
void sfx_invalid(void);
void sfx_draw(void);
void sfx_draw_multi(unsigned char count);
void sfx_skip(void);
void sfx_reverse(void);
void sfx_uno(void);
void sfx_win(void);
void sfx_challenge_success(void);
void sfx_challenge_fail(void);

#endif
