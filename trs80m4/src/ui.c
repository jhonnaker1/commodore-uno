/* The UNO screen for the TRS-80 Model 4: 80x24 characters, monochrome,
   with every card a reverse-video tile 7 wide and 4 tall, its suit's name
   on the top line and its value in the middle:

        RED          YELLOW       WILD

         5           SKIP          +4


   Layout:
     row  0       the three opponents; whoever's turn it is in reverse
     rows 2-5     the deck and the discard pile, with labels on row 6;
                  the colour to match and the play order beside them
     rows 8-9     two lines of messages (and the colour picker and the
                  challenge's Yes/No on the second)
     rows 11-16   the hand's first ten cards (the cursor's one row up), and
                  the key that plays each on row 16
     rows 17-22   the next ten, keys on row 22
     row 23       the keys */
#include <string.h>
#include "game.h"
#include "cards.h"
#include "ui.h"
#include "m4hw.h"

#define TILE_W 7
#define TILE_H 4

#define OPP_Y 0
#define TABLE_Y 2
#define DECK_X 4
#define DISCARD_X 16
#define LABEL_Y 6
#define INFO_X 30
#define MSG_Y1 8
#define MSG_Y2 9
#define HAND_X 1
#define HAND_STEP 8
#define HAND_Y1 12 /* the first row's tiles; the cursor's is a row up */
#define HAND_Y2 18
#define HELP_Y 23

static const char *const color_name[4] = {"RED", "YELLOW", "GREEN", "BLUE"};

static unsigned char mode = UI_MODE_PRESS;

static unsigned char hand_first;

unsigned char ui_hand_first(void) {
    return hand_first;
}

unsigned char ui_mode(void) {
    return mode;
}

/* ---- small helpers ---- */

/* unsigned to decimal, into buf (>= 6 bytes) */
static char *num(char *buf, unsigned int n) {
    char tmp[6];
    unsigned char i = 0, j = 0;
    do { tmp[i++] = (char)('0' + n % 10); n /= 10; } while (n && i < 5);
    while (i) buf[j++] = tmp[--i];
    buf[j] = 0;
    return buf;
}

static void player_name(char *out, unsigned char idx) {
    if (idx == 0) { strcpy(out, "You"); return; }
    strcpy(out, "CPU ");
    out[4] = (char)('0' + idx);
    out[5] = 0;
}

static void centered(unsigned char y, const char *s, unsigned char rev) {
    scr_puts((unsigned char)((SCR_W - strlen(s)) / 2), y, s, rev);
}

/* '1'-'9', '0', then 'A'-'J' for slots 0-19 (the slot keys). */
static char slot_key(unsigned char i) {
    if (i < 9) return (char)('1' + i);
    if (i == 9) return '0';
    return (char)('A' + (i - 10));
}

/* ---- cards ---- */

static const char *value_label(unsigned char v) {
    static char d[2];
    if (v <= 9) { d[0] = (char)('0' + v); d[1] = 0; return d; }
    switch (v) {
    case VAL_SKIP: return "SKIP";
    case VAL_REVERSE: return "REV";
    case VAL_DRAW2: return "+2";
    case VAL_WILD: return "W";
    default: return "+4";
    }
}

static void tile(unsigned char x, unsigned char y, unsigned char color, unsigned char value) {
    const char *v = value_label(value);
    scr_fill(x, y, TILE_W, TILE_H, ' ' | REV);
    scr_puts((unsigned char)(x + 1), y, color == COLOR_WILD ? "WILD" : color_name[color], 1);
    scr_puts((unsigned char)(x + (TILE_W - strlen(v) + 1) / 2), (unsigned char)(y + 2), v, 1);
}

static void card_back(unsigned char x, unsigned char y) {
    scr_fill(x, y, TILE_W, TILE_H, ' ' | REV);
    scr_puts((unsigned char)(x + 2), (unsigned char)(y + 1), "UNO", 1);
    scr_puts((unsigned char)(x + 1), (unsigned char)(y + 2), "-----", 1);
}

/* ---- screens ---- */

void ui_title_screen(void) {
    scr_clear_rows(0, SCR_H);
    scr_fill(28, 2, 24, 3, ' ' | REV);
    scr_puts(34, 3, "U   N   O", 1);
    centered(6, "1 player vs 3 CPU players", 0);
    tile(27, 8, COLOR_RED, 5);
    tile(36, 8, COLOR_YELLOW, 7);
    tile(45, 8, COLOR_WILD, VAL_WILD4);
    centered(14, "Pick a card with the arrow keys (or , and .) and press ENTER to play it.", 0);
    centered(15, "U (or the up arrow) draws. 1-9, 0 and A-J play the card in that slot.", 0);
    centered(16, "BREAK goes back to LS-DOS.", 0);
    centered(19, "Press ENTER to start", 1);
    mode = UI_MODE_PRESS;
}

void ui_draw_frame(void) {
    scr_clear_rows(0, SCR_H);
    scr_puts(0, HELP_Y, "Arrows or , . pick   ENTER plays   U draws   1-9 0 A-J play a slot   BREAK quits", 0);
    mode = UI_MODE_GAME;
}

void ui_draw_opponents(GameState *g) {
    unsigned char opp;
    scr_clear_rows(OPP_Y, OPP_Y + 1);
    for (opp = 1; opp <= 3; opp++) {
        char line[26], n[6];
        unsigned char x = (unsigned char)(2 + (opp - 1) * 26);
        unsigned char lit = g->current_player == opp;
        strcpy(line, " ");
        player_name(line + 1, opp);
        strcat(line, ": ");
        strcat(line, num(n, g->players[opp].count));
        strcat(line, g->players[opp].count == 1 ? " card " : " cards ");
        if (lit) scr_fill(x, OPP_Y, 22, 1, ' ' | REV);
        scr_puts(x, OPP_Y, line, lit);
    }
}

void ui_draw_table(GameState *g) {
    char buf[24], n[6];
    scr_clear_rows(TABLE_Y, LABEL_Y + 1);
    card_back(DECK_X, TABLE_Y);
    tile(DISCARD_X, TABLE_Y, g->top_card.color, g->top_card.value);
    strcpy(buf, "Deck (");
    strcat(buf, num(n, g->draw_count));
    strcat(buf, ")");
    scr_puts(DECK_X - 1, LABEL_Y, buf, 0);
    scr_puts(DISCARD_X, LABEL_Y, "Discard", 0);

    scr_puts(INFO_X, TABLE_Y, "Colour to match:", 0);
    strcpy(buf, " ");
    strcat(buf, color_name[g->top_color]);
    strcat(buf, " ");
    scr_puts(INFO_X + 17, TABLE_Y, buf, 1);
    scr_puts(INFO_X, TABLE_Y + 2,
             g->direction > 0 ? "Play order: forward" : "Play order: reversed", 0);
}

void ui_draw_hand(GameState *g, unsigned char cursor) {
    Player *p = &g->players[0];
    unsigned char i, first = 0, n;

    /* Past twenty cards the hand scrolls, and the window stays where it
       is while the cursor is in it, so a card picked by its slot key
       (which counts from the window's first card) doesn't move. */
    first = hand_first;
    if (cursor < first) first = cursor;
    else if (cursor >= first + HAND_VISIBLE)
        first = (unsigned char)(cursor - (HAND_VISIBLE - 1));
    if (p->count <= HAND_VISIBLE) first = 0;
    else if (first > p->count - HAND_VISIBLE)
        first = (unsigned char)(p->count - HAND_VISIBLE);
    n = (unsigned char)(p->count - first);
    if (n > HAND_VISIBLE) n = HAND_VISIBLE;
    hand_first = first;

    scr_clear_rows(HAND_Y1 - 1, HELP_Y);
    for (i = 0; i < n; i++) {
        unsigned char idx = (unsigned char)(first + i);
        unsigned char x = (unsigned char)(HAND_X + (i % 10) * HAND_STEP);
        unsigned char y = (unsigned char)(i < 10 ? HAND_Y1 : HAND_Y2);
        unsigned char key = (unsigned char)(y + TILE_H);
        char k[4];
        if (idx == cursor) y--;
        tile(x, y, p->hand[idx].color, p->hand[idx].value);
        if (idx == cursor) {
            k[0] = '['; k[1] = slot_key(i); k[2] = ']'; k[3] = 0;
            scr_puts((unsigned char)(x + 2), key, k, 1);
        } else {
            k[0] = slot_key(i); k[1] = 0;
            scr_puts((unsigned char)(x + 3), key, k, 0);
        }
    }
    /* more cards than fit: arrows at the sides say which way they are */
    if (first > 0) scr_put(0, HAND_Y1 + 1, '<');
    if (first + n < p->count) scr_put(SCR_W - 1, HAND_Y1 + 1, '>');
    mode = UI_MODE_GAME;
}

void ui_message(const char *line1, const char *line2) {
    scr_clear_rows(MSG_Y1, MSG_Y2 + 1);
    if (line1) scr_puts(1, MSG_Y1, line1, 0);
    if (line2) scr_puts(1, MSG_Y2, line2, 0);
}

/* The colour picker: four choices on the second message line. */
void ui_draw_color_picker(unsigned char selected) {
    unsigned char i;
    scr_clear_rows(MSG_Y1, MSG_Y2 + 1);
    scr_puts(1, MSG_Y1, "Choose a colour (left and right, then ENTER):", 0);
    for (i = 0; i < 4; i++) {
        char b[10];
        strcpy(b, " ");
        strcat(b, color_name[i]);
        strcat(b, " ");
        scr_puts((unsigned char)(1 + i * 12), MSG_Y2, b, i == selected);
    }
    mode = UI_MODE_PICKER;
}

void ui_clear_color_picker(void) {
    scr_clear_rows(MSG_Y1, MSG_Y2 + 1);
    mode = UI_MODE_GAME;
}

void ui_game_over_screen(unsigned char human_won, unsigned char winner_idx) {
    char line[24];
    scr_clear_rows(0, SCR_H);
    if (human_won) {
        scr_fill(28, 6, 24, 3, ' ' | REV);
        scr_puts(36, 7, "You win!", 1);
        centered(11, "Great game, champion.", 0);
    } else {
        player_name(line, winner_idx);
        strcat(line, " wins");
        scr_fill(28, 6, 24, 3, ' ' | REV);
        scr_puts((unsigned char)(40 - strlen(line) / 2), 7, line, 1);
        centered(11, "Better luck next hand.", 0);
    }
    centered(15, "Press ENTER to play again", 1);
    mode = UI_MODE_PRESS;
}

/* ---- events and prompts ---- */

void ui_draw_challenge_prompt(unsigned char victim, unsigned char player, unsigned char selected_yes) {
    char line[48];
    scr_clear_rows(MSG_Y1, MSG_Y2 + 1);
    player_name(line, player);
    strcat(line, " played a Wild Draw Four");
    scr_puts(1, MSG_Y1, line, 0);
    player_name(line, victim);
    strcat(line, victim == 0 ? ", challenge it?" : " may challenge");
    scr_puts(1, MSG_Y2, line, 0);
    scr_puts(40, MSG_Y2, " Yes ", selected_yes);
    scr_puts(47, MSG_Y2, " No ", !selected_yes);
    mode = UI_MODE_CHALLENGE;
}

void ui_event_challenge_result(unsigned char victim, unsigned char player, unsigned char succeeded) {
    char a[48];
    char b[48];
    player_name(a, victim);
    strcat(a, victim == 0 ? " challenge!" : " challenges!");
    if (succeeded) {
        player_name(b, player);
        strcat(b, player == 0 ? " had a match and draw 4" : " had a match and draws 4");
    } else {
        player_name(b, victim);
        strcat(b, victim == 0 ? " were wrong and draw 6" : " was wrong and draws 6");
    }
    mode = UI_MODE_GAME;
    ui_message(a, b);
}

static void event1(unsigned char idx, const char *rest) {
    char line[48];
    player_name(line, idx);
    strcat(line, rest);
    ui_message(line, NULL);
}

void ui_event_skip(unsigned char idx) {
    event1(idx, idx == 0 ? " lose a turn" : " is skipped");
}

void ui_event_reverse(unsigned char idx) {
    (void)idx;
    ui_message("Reverse! The play order flips.", NULL);
}

void ui_event_draw(unsigned char idx, unsigned char count) {
    char rest[24], n[6];
    strcpy(rest, idx == 0 ? " must draw " : " draws ");
    strcat(rest, num(n, count));
    event1(idx, rest);
}

void ui_event_uno(unsigned char idx) {
    char line[48];
    scr_clear_rows(MSG_Y2, MSG_Y2 + 1);
    player_name(line, idx);
    strcat(line, idx == 0 ? " have UNO! One card left!" : " has UNO! One card left!");
    scr_puts(1, MSG_Y2, line, 1);
}

void ui_event_invalid(void) {
    scr_clear_rows(MSG_Y2, MSG_Y2 + 1);
    scr_puts(1, MSG_Y2, "That card doesn't match - pick another, or draw.", 0);
}

void ui_event_drew_one(unsigned char idx, unsigned char got) {
    event1(idx, got ? " drew a card" : " could not draw");
}

void ui_event_thinking(unsigned char idx) {
    event1(idx, " is thinking...");
}
