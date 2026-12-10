/* Full playable bitmap UNO for the Atari VBXE. Same turn logic as the
   text-mode VBXE port (main_vbxe.c), but rendered through the bitmap
   ui_bmp.c / vbxebmp.c layer. No hardware-sprite toss or blink cursor here
   -- the graphics UI redraws on change and shows selection via the
   lifted/highlighted card in the fanned hand (mirrors the X16 bitmap
   build). */
#include <stdlib.h>
#include "vbxebmp.h"
#include "atarisound.h"
#include "input.h"
#include "cards.h"
#include "game.h"
#include "ai.h"
#include "ui.h"

static GameState g;

static void pause_frames(unsigned int n) {
    while (n--) vbmp_wait_vsync();
}

static unsigned char human_has_legal_move(GameState *g) {
    Player *p = &g->players[0];
    unsigned char i;
    for (i = 0; i < p->count; i++)
        if (is_legal(g, p->hand[i])) return 1;
    return 0;
}

/* Returns 1 if the game just ended. */
static unsigned char handle_post_play_flags(GameState *g) {
    if (g->flag_win) { sfx_win(); return 1; }
    if (g->flag_skip != NONE) { ui_event_skip(g->flag_skip); sfx_skip(); pause_frames(70); }
    if (g->flag_reverse != NONE) { ui_event_reverse(g->flag_reverse); sfx_reverse(); pause_frames(60); }
    if (g->flag_draw_player != NONE) {
        ui_event_draw(g->flag_draw_player, g->flag_draw_count);
        sfx_draw_multi(g->flag_draw_count);
        pause_frames(80);
    }
    if (g->flag_uno_player != NONE) { ui_event_uno(g->flag_uno_player); sfx_uno(); pause_frames(80); }
    return 0;
}

static unsigned char human_challenge_prompt(GameState *g) {
    unsigned char sel = 0, pressed;
    ui_draw_challenge_prompt(g->wd4_victim, g->wd4_player, sel);
    for (;;) {
        vbmp_wait_vsync();
        pressed = joy_pressed();
        if ((pressed & IN_LEFT) || (pressed & IN_RIGHT)) {
            sel = !sel;
            ui_draw_challenge_prompt(g->wd4_victim, g->wd4_player, sel);
        }
        if (pressed & IN_FIRE) return sel;
    }
}

static unsigned char resolve_pending_wd4(GameState *g) {
    unsigned char challenged;
    if (g->wd4_victim == 0) challenged = human_challenge_prompt(g);
    else challenged = ai_should_challenge_wd4(g, g->wd4_victim);

    if (challenged) {
        unsigned char succeeded = !g->wd4_was_legal;
        resolve_wd4(g, challenged);
        ui_event_challenge_result(g->wd4_victim, g->wd4_player, succeeded);
        if (succeeded) sfx_challenge_success();
        else sfx_challenge_fail();
        ui_draw_opponents(g);
        ui_draw_hand(g, 0);
        pause_frames(90);
    } else {
        resolve_wd4(g, challenged);
    }
    ui_draw_opponents(g);
    ui_draw_table(g);
    ui_draw_hand(g, 0);
    return handle_post_play_flags(g);
}

static unsigned char after_play(GameState *g) {
    if (g->wd4_pending) return resolve_pending_wd4(g);
    return handle_post_play_flags(g);
}

static unsigned char human_pick_color(GameState *g) {
    unsigned char sel = 0, pressed;
    (void)g;
    ui_draw_color_picker(sel);
    for (;;) {
        vbmp_wait_vsync();
        pressed = joy_pressed();
        if (pressed & IN_RIGHT) { sel = (sel + 1) & 3; ui_draw_color_picker(sel); }
        if (pressed & IN_LEFT) { sel = (sel + 3) & 3; ui_draw_color_picker(sel); }
        if (pressed & IN_FIRE) { ui_clear_color_picker(); return sel; }
    }
}

/* Returns 1 if legal and played (game_over set via after_play), 0 if illegal. */
static unsigned char try_play(GameState *g, unsigned char idx, unsigned char *game_over) {
    Card c;
    unsigned char chosen;
    c = g->players[0].hand[idx];
    if (!is_legal(g, c)) { sfx_invalid(); ui_event_invalid(); return 0; }
    chosen = (c.color == COLOR_WILD) ? human_pick_color(g) : 0;
    play_card(g, idx, chosen);
    sfx_card_play();
    ui_draw_opponents(g);
    ui_draw_table(g);
    ui_draw_hand(g, 0);
    *game_over = after_play(g);
    return 1;
}

static unsigned char human_turn(GameState *g) {
    unsigned char cursor = 0, redraw = 1, pressed, qs, over, idx, chosen;
    Card drawn;
    for (;;) {
        if (redraw) {
            ui_draw_opponents(g);
            ui_draw_table(g);
            ui_draw_hand(g, cursor);
            if (human_has_legal_move(g)) ui_message("YOUR TURN", "L/R, FIRE, UP, OR A KEY");
            else ui_message("YOUR TURN", "NO PLAYABLE CARD - UP TO DRAW");
            redraw = 0;
        }
        vbmp_wait_vsync();
        pressed = joy_pressed();
        qs = joy_quick_select();
        if (qs != IN_NONE) qs = (unsigned char)(qs + ui_hand_first()); /* keys count from the first card shown */
        if (pressed & IN_RIGHT) { if (cursor + 1 < g->players[0].count) cursor++; redraw = 1; }
        if (pressed & IN_LEFT) { if (cursor > 0) cursor--; redraw = 1; }
        if (pressed & IN_UP) {
            drawn = draw_card(g, 0);
            if (drawn.color != NONE) sfx_draw();
            ui_event_drew_one(0, drawn.color != NONE);
            ui_draw_opponents(g);
            ui_draw_hand(g, g->players[0].count - 1);
            pause_frames(40);
            if (is_legal(g, drawn)) {
                idx = g->players[0].count - 1;
                chosen = (drawn.color == COLOR_WILD) ? human_pick_color(g) : 0;
                play_card(g, idx, chosen);
                sfx_card_play();
                ui_draw_opponents(g);
                ui_draw_table(g);
                ui_draw_hand(g, 0);
                return after_play(g);
            }
            end_turn_no_play(g);
            return 0;
        }
        if (qs != IN_NONE && qs < g->players[0].count) {
            cursor = qs;
            if (try_play(g, cursor, &over)) return over;
            redraw = 1;
        } else if (pressed & IN_FIRE) {
            if (try_play(g, cursor, &over)) return over;
            redraw = 1;
        }
    }
}

static unsigned char cpu_turn(GameState *g, unsigned char idx) {
    unsigned char hand_idx, chosen;
    Card drawn, c;

    ui_draw_opponents(g);
    ui_draw_table(g);
    ui_draw_hand(g, 0);
    ui_event_thinking(idx);
    pause_frames(45);

    hand_idx = ai_choose_card(g, idx);
    if (hand_idx == NONE) {
        drawn = draw_card(g, idx);
        if (drawn.color != NONE) sfx_draw();
        ui_event_drew_one(idx, drawn.color != NONE);
        ui_draw_opponents(g);
        pause_frames(40);
        if (is_legal(g, drawn)) {
            hand_idx = g->players[idx].count - 1;
            chosen = (drawn.color == COLOR_WILD) ? ai_choose_color(g, idx) : 0;
            play_card(g, hand_idx, chosen);
            sfx_card_play();
        } else {
            end_turn_no_play(g);
            return 0;
        }
    } else {
        c = g->players[idx].hand[hand_idx];
        chosen = (c.color == COLOR_WILD) ? ai_choose_color(g, idx) : 0;
        play_card(g, hand_idx, chosen);
        sfx_card_play();
    }
    ui_draw_opponents(g);
    ui_draw_table(g);
    return after_play(g);
}

static unsigned int seed_from_wait(void) {
    unsigned int counter = 0;
    for (;;) {
        vbmp_wait_vsync();
        counter++;
        if (joy_pressed() & IN_FIRE) break;
    }
    return counter;
}

int main(void) {
    unsigned char game_over, human_won;
    unsigned char status;

    /* Probe before the UI touches anything: ui_title_screen() calls
       vbmp_init() itself every round, but by then there is no way left to
       report a missing board -- the bitmap layer is the only output this
       build has. Reported through the stock OS screen editor instead. */
    status = vbmp_init();
    if (status != VBXE_OK) {
        vbmp_report_missing(status);
        return 1;
    }

    snd_init();

    for (;;) {
        ui_title_screen();       /* enters graphics mode + draws title */
        srand(seed_from_wait());

        game_new(&g);
        game_over = 0;
        ui_draw_frame();
        ui_draw_opponents(&g);
        ui_draw_table(&g);
        ui_draw_hand(&g, 0);

        while (!game_over) {
            if (g.current_player == 0) game_over = human_turn(&g);
            else game_over = cpu_turn(&g, g.current_player);
        }

        human_won = (g.winner == 0) ? 1 : 0;
        ui_game_over_screen(human_won, g.winner);
        for (;;) {
            vbmp_wait_vsync();
            if (joy_pressed() & IN_FIRE) break;
        }
    }
    return 0;
}
