#ifndef M4SOUND_H
#define M4SOUND_H

/* Sound effects for the TRS-80 Model 4, on its speaker (m4sound.c).
   Same set as every port's, plus note() and silence() underneath. */

void note(unsigned char midi, unsigned int ms);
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
