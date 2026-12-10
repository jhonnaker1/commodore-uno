#ifndef UI_H
#define UI_H

#include "game.h"

/* One fanned row. At 20 cards the fan tightens to an 11-pixel step and
   still fits across the 256-pixel screen, so unlike the Amiga build there
   is no need for a second row. */
#define HAND_VISIBLE 20

void ui_title_screen(void);
void ui_draw_frame(void);
void ui_draw_opponents(GameState *g);
void ui_draw_table(GameState *g);
void ui_draw_hand(GameState *g, unsigned char cursor);
/* The hand's index of the first card ui_draw_hand() drew: past
   HAND_VISIBLE cards the hand scrolls, and slot keys count from here. */
unsigned char ui_hand_first(void);
void ui_message(const char *line1, const char *line2);
void ui_draw_color_picker(unsigned char selected);
void ui_clear_color_picker(void);
void ui_game_over_screen(unsigned char human_won, unsigned char winner_idx);
void ui_draw_challenge_prompt(unsigned char victim, unsigned char player, unsigned char selected_yes);
void ui_event_challenge_result(unsigned char victim, unsigned char player, unsigned char succeeded);

void ui_event_skip(unsigned char idx);
void ui_event_reverse(unsigned char idx);
void ui_event_draw(unsigned char idx, unsigned char count);
void ui_event_uno(unsigned char idx);
void ui_event_invalid(void);
/* got is 0 when no card came: the hand is full or both piles are empty */
void ui_event_drew_one(unsigned char idx, unsigned char got);
void ui_event_thinking(unsigned char idx);

#endif
