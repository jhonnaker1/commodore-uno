#ifndef UI_H
#define UI_H

#include "game.h"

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

/* Screen-cell positions used to aim the card-toss sprite animation. */
void ui_hand_card_pos(unsigned char index, unsigned char *col, unsigned char *row);
void ui_draw_pile_pos(unsigned char *col, unsigned char *row);
void ui_top_card_pos(unsigned char *col, unsigned char *row);
void ui_opponent_pos(unsigned char idx, unsigned char *col, unsigned char *row);
unsigned char ui_suit_color(unsigned char color);

/* Toggles just the "[" "]" bracket cells around the selection cursor,
   without touching the rest of the hand grid (cheap enough to call twice a
   second without any visible redraw flicker). */
void ui_blink_cursor(unsigned char cursor, unsigned char on);

/* Small palette flourish for the win screen (cycles the border color). */
void ui_win_flourish_step(unsigned char step);

#endif
