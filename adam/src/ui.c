/* The UNO screens for the ADAM, 32x24: the TI-99/4A port's (same video
   chip, same width), the cards solid colour tiles "[R5]" drawn from the
   colour ranges (adamhw.c), with a white slot key beside each.

   The ADAM has cursor keys, so the help says arrows and RETURN; the
   hand is four rows of six, a row apart, and scrolls past twenty. */
#include "ui.h"
#include "adamhw.h"

#define TITLE_Y 0
#define OPP_Y 2
#define TABLE_Y 4
#define MSG_Y1 7
#define MSG_Y2 8
#define HAND_LABEL_Y 10
#define HAND_Y 12
#define HAND_ROWS 4

#define CARDS_PER_ROW 6
#define CARD_W 5

static unsigned char mode = UI_MODE_PRESS;

unsigned char ui_mode(void) {
    return mode;
}

static char color_letter(unsigned char color, unsigned char color_override) {
    if (color == COLOR_WILD) {
        if (color_override == NONE) return '?';
        color = color_override;
    }
    switch (color) {
        case COLOR_RED: return 'R';
        case COLOR_YELLOW: return 'Y';
        case COLOR_GREEN: return 'G';
        default: return 'B';
    }
}

static unsigned char card_color(unsigned char color, unsigned char color_override) {
    if (color == COLOR_WILD) {
        if (color_override == NONE) return COL_WILD;
        color = color_override;
    }
    switch (color) {
        case COLOR_RED: return COL_RED;
        case COLOR_YELLOW: return COL_YELLOW;
        case COLOR_GREEN: return COL_GREEN;
        default: return COL_BLUE;
    }
}

/* '1'-'9', '0', then 'A'-'J' for the twenty cards shown (the quick-play
   keys). */
static char label_char(unsigned char idx) {
    if (idx < 9) return (char)('1' + idx);
    if (idx == 9) return '0';
    return (char)('A' + (idx - 10));
}

static char value_char(Card c) {
    if (c.value <= 9) return (char)('0' + c.value);
    if (c.value == VAL_SKIP) return 'S';
    if (c.value == VAL_REVERSE) return 'V';
    if (c.value == VAL_DRAW2) return 'D';
    if (c.value == VAL_WILD) return 'W';
    return 'F';
}

/* The four-cell card face, [ suit value ], all from one colour range. */
static void draw_tile(unsigned char x, unsigned char y, char suit, char val,
                      unsigned char col) {
    scr_put(x, y, '[', col);
    scr_put((unsigned char)(x + 1), y, suit, col);
    scr_put((unsigned char)(x + 2), y, val, col);
    scr_put((unsigned char)(x + 3), y, ']', col);
}

void ui_title_screen(void) {
    scr_clear();
    scr_puts(13, 1, "U N O", COL_NORMAL);
    scr_puts(6, 3, "FOR THE COLECO ADAM", COL_NORMAL);
    scr_puts(4, 5, "1 PLAYER VS 3 COMPUTERS", COL_NORMAL);

    scr_puts(1, 8, "ARROWS    PICK A CARD", COL_NORMAL);
    scr_puts(1, 9, "RETURN    PLAY OR CONFIRM", COL_NORMAL);
    scr_puts(1, 10, "U OR UP   DRAW A CARD", COL_NORMAL);
    scr_puts(1, 11, "1-9 0 A-J PLAY THAT CARD", COL_NORMAL);
    scr_puts(1, 12, "OR THE JOYSTICK AND FIRE", COL_NORMAL);

    scr_puts(1, 14, "CARDS ARE COLOR TILES:", COL_NORMAL);
    draw_tile(1, 16, 'R', '5', COL_RED);
    scr_puts(6, 16, "RED", COL_NORMAL);
    draw_tile(13, 16, 'Y', 'S', COL_YELLOW);
    scr_puts(18, 16, "YELLOW", COL_NORMAL);
    draw_tile(1, 17, 'G', 'V', COL_GREEN);
    scr_puts(6, 17, "GREEN", COL_NORMAL);
    draw_tile(13, 17, 'B', 'D', COL_BLUE);
    scr_puts(18, 17, "BLUE", COL_NORMAL);
    draw_tile(1, 18, '?', 'W', COL_WILD);
    scr_puts(6, 18, "WILD", COL_NORMAL);

    scr_puts(1, 20, "S=SKIP V=REVERSE D=DRAW 2", COL_NORMAL);
    scr_puts(1, 21, "W=WILD F=WILD DRAW 4", COL_NORMAL);
    scr_puts(5, 23, "PRESS RETURN TO START", COL_NORMAL);
    mode = UI_MODE_PRESS;
}

void ui_draw_frame(void) {
    scr_clear();
    scr_puts(9, TITLE_Y, "*** U N O ***", COL_NORMAL);
    mode = UI_MODE_GAME;
}

void ui_draw_opponents(GameState *g) {
    unsigned char opp, x;
    scr_fill_rect(0, OPP_Y, COLS, 1);
    for (opp = 1; opp <= 3; opp++) {
        x = (unsigned char)(1 + (opp - 1) * 10);
        scr_puts(x, OPP_Y, "CPU", COL_NORMAL);
        scr_put((unsigned char)(x + 3), OPP_Y, (char)('0' + opp), COL_NORMAL);
        scr_put((unsigned char)(x + 4), OPP_Y, ':', COL_NORMAL);
        scr_put_num((unsigned char)(x + 5), OPP_Y, g->players[opp].count);
        scr_put((unsigned char)(x + 8), OPP_Y,
                g->current_player == opp ? '<' : ' ', COL_NORMAL);
    }
}

void ui_draw_table(GameState *g) {
    static const char *names[4] = {"RED", "YELLOW", "GREEN", "BLUE"};
    unsigned char col = card_color(g->top_card.color, g->top_color);
    scr_fill_rect(0, TABLE_Y, COLS, 2);

    scr_puts(1, TABLE_Y, "DRAW PILE:", COL_NORMAL);
    scr_put_num(12, TABLE_Y, g->draw_count);
    scr_puts(18, TABLE_Y, "TOP:", COL_NORMAL);
    draw_tile(23, TABLE_Y,
              color_letter(g->top_card.color, g->top_color),
              value_char(g->top_card), col);

    scr_puts(1, TABLE_Y + 1, "COLOR:", COL_NORMAL);
    /* a tile in the colour, then its name in white: the colour ranges
       hold only the card glyphs */
    draw_tile(8, TABLE_Y + 1, color_letter(g->top_color, NONE), ' ', col);
    scr_puts(13, TABLE_Y + 1, names[g->top_color], COL_NORMAL);
    scr_puts(24, TABLE_Y + 1, g->direction > 0 ? "->" : "<-", COL_NORMAL);
}

/* Past HAND_VISIBLE cards the hand scrolls: the window follows the
   cursor, and stays where it is while the cursor is inside it, so a card's
   slot key (which counts from the first card shown) doesn't change under
   the player. Returns how many cards to draw from hand_first. */
static unsigned char hand_first;

unsigned char ui_hand_first(void) {
    return hand_first;
}

static unsigned char hand_window(unsigned char count, unsigned char cursor) {
    unsigned char first = hand_first;
    if (count <= HAND_VISIBLE) {
        hand_first = 0;
        return count;
    }
    if (cursor < first) first = cursor;
    else if (cursor >= first + HAND_VISIBLE)
        first = (unsigned char)(cursor - (HAND_VISIBLE - 1));
    if (first > count - HAND_VISIBLE)
        first = (unsigned char)(count - HAND_VISIBLE);
    hand_first = first;
    return HAND_VISIBLE;
}

void ui_draw_hand(GameState *g, unsigned char cursor) {
    Player *p = &g->players[0];
    unsigned char i, x, y, n, idx, col;

    scr_fill_rect(0, HAND_LABEL_Y, COLS, 1);
    scr_puts(1, HAND_LABEL_Y, "YOUR HAND:", COL_NORMAL);
    scr_put_num(12, HAND_LABEL_Y, p->count);

    n = hand_window(p->count, cursor);

    scr_fill_rect(0, HAND_Y, COLS, HAND_ROWS * 2 - 1);
    for (i = 0; i < n; i++) {
        idx = (unsigned char)(hand_first + i);
        col = (idx == cursor) ? COL_SELECTED : card_color(p->hand[idx].color, NONE);
        x = (unsigned char)(1 + (i % CARDS_PER_ROW) * CARD_W);
        y = (unsigned char)(HAND_Y + (i / CARDS_PER_ROW) * 2);
        /* the slot keys count from the first card shown */
        scr_put(x, y, label_char(i), COL_NORMAL);
        draw_tile((unsigned char)(x + 1), y,
                  color_letter(p->hand[idx].color, NONE),
                  value_char(p->hand[idx]), col);
    }
    /* more cards than fit: arrows say which way they are */
    if (hand_first > 0) scr_put(0, HAND_Y, '<', COL_NORMAL);
    if (hand_first + n < p->count) scr_put(COLS - 1, HAND_Y + (HAND_ROWS - 1) * 2, '>', COL_NORMAL);
    mode = UI_MODE_GAME;
}

void ui_message(const char *line1, const char *line2) {
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    if (line1) scr_puts(1, MSG_Y1, line1, COL_NORMAL);
    if (line2) scr_puts(1, MSG_Y2, line2, COL_NORMAL);
}

/* Four colour tiles; the chosen one in the cursor's colours. */
void ui_draw_color_picker(unsigned char selected) {
    static const char letters[4] = {'R', 'Y', 'G', 'B'};
    static const unsigned char cols[4] = {COL_RED, COL_YELLOW, COL_GREEN, COL_BLUE};
    unsigned char i, x;

    scr_fill_rect(0, MSG_Y1, COLS, 2);
    scr_puts(1, MSG_Y1, "CHOOSE A COLOR, THEN RETURN:", COL_NORMAL);
    for (i = 0; i < 4; i++) {
        x = (unsigned char)(2 + i * 7);
        draw_tile(x, MSG_Y2, letters[i], ' ',
                  (selected == i) ? COL_SELECTED : cols[i]);
    }
    mode = UI_MODE_PICKER;
}

void ui_clear_color_picker(void) {
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    mode = UI_MODE_GAME;
}

static unsigned char player_label(unsigned char x, unsigned char row, unsigned char idx) {
    if (idx == 0) {
        scr_puts(x, row, "YOU", COL_NORMAL);
        return (unsigned char)(x + 4);
    }
    scr_puts(x, row, "CPU", COL_NORMAL);
    scr_put((unsigned char)(x + 3), row, (char)('0' + idx), COL_NORMAL);
    return (unsigned char)(x + 5);
}

void ui_event_skip(unsigned char idx) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, idx);
    scr_puts(x, MSG_Y1, idx == 0 ? "LOSE A TURN" : "IS SKIPPED", COL_NORMAL);
}

void ui_event_reverse(unsigned char idx) {
    (void)idx;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    scr_puts(1, MSG_Y1, "REVERSE! ORDER FLIPPED", COL_NORMAL);
}

void ui_event_draw(unsigned char idx, unsigned char count) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, idx);
    scr_puts(x, MSG_Y1, idx == 0 ? "MUST DRAW" : "DRAWS", COL_NORMAL);
    scr_put_num((unsigned char)(x + (idx == 0 ? 10 : 6)), MSG_Y1, count);
}

void ui_event_uno(unsigned char idx) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y2, COLS, 1);
    x = player_label(1, MSG_Y2, idx);
    scr_puts(x, MSG_Y2, "UNO! ONE CARD LEFT!", COL_NORMAL);
}

void ui_event_invalid(void) {
    scr_fill_rect(0, MSG_Y2, COLS, 1);
    scr_puts(1, MSG_Y2, "THAT CARD DOES NOT MATCH!", COL_NORMAL);
}

void ui_event_drew_one(unsigned char idx, unsigned char got) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, idx);
    scr_puts(x, MSG_Y1, !got ? "COULD NOT DRAW" : idx == 0 ? "DREW A CARD" : "HAS NO MATCH, DREW", COL_NORMAL);
}

void ui_event_thinking(unsigned char idx) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, idx);
    scr_puts(x, MSG_Y1, "IS THINKING...", COL_NORMAL);
}

void ui_draw_challenge_prompt(unsigned char victim, unsigned char player,
                              unsigned char selected_yes) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, player);
    scr_puts(x, MSG_Y1, "PLAYED WILD DRAW 4", COL_NORMAL);
    x = player_label(1, MSG_Y2, victim);
    scr_puts(x, MSG_Y2, "CHALLENGE?", COL_NORMAL);
    x = (unsigned char)(x + 11);
    scr_put(x, MSG_Y2, selected_yes ? '[' : ' ', COL_NORMAL);
    scr_puts((unsigned char)(x + 1), MSG_Y2, "YES", COL_NORMAL);
    scr_put((unsigned char)(x + 4), MSG_Y2, selected_yes ? ']' : ' ', COL_NORMAL);
    scr_put((unsigned char)(x + 6), MSG_Y2, !selected_yes ? '[' : ' ', COL_NORMAL);
    scr_puts((unsigned char)(x + 7), MSG_Y2, "NO", COL_NORMAL);
    scr_put((unsigned char)(x + 9), MSG_Y2, !selected_yes ? ']' : ' ', COL_NORMAL);
    mode = UI_MODE_CHALLENGE;
}

void ui_event_challenge_result(unsigned char victim, unsigned char player,
                               unsigned char succeeded) {
    unsigned char x;
    scr_fill_rect(0, MSG_Y1, COLS, 2);
    x = player_label(1, MSG_Y1, victim);
    scr_puts(x, MSG_Y1, victim == 0 ? "CHALLENGE!" : "CHALLENGES!", COL_NORMAL);
    if (succeeded) {
        x = player_label(1, MSG_Y2, player);
        scr_puts(x, MSG_Y2, player == 0 ? "HAD A MATCH - DRAW 4" : "HAD A MATCH - DRAWS 4", COL_NORMAL);
    } else {
        x = player_label(1, MSG_Y2, victim);
        scr_puts(x, MSG_Y2, victim == 0 ? "WERE WRONG - DRAW 6" : "WAS WRONG - DRAWS 6",
                 COL_NORMAL);
    }
    mode = UI_MODE_GAME;
}

void ui_game_over_screen(unsigned char human_won, unsigned char winner_idx) {
    scr_clear();
    if (human_won) {
        scr_puts(12, 8, "YOU WIN!", COL_NORMAL);
        scr_puts(3, 10, "GREAT GAME, UNO CHAMPION.", COL_NORMAL);
    } else {
        scr_puts(11, 8, "GAME OVER", COL_NORMAL);
        scr_puts(12, 10, "CPU", COL_NORMAL);
        scr_put(15, 10, (char)('0' + winner_idx), COL_NORMAL);
        scr_puts(17, 10, "WINS", COL_NORMAL);
        scr_puts(5, 12, "BETTER LUCK NEXT HAND", COL_NORMAL);
    }
    scr_puts(3, 20, "PRESS RETURN TO PLAY AGAIN", COL_NORMAL);
    mode = UI_MODE_PRESS;
}
