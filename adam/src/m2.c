/* Milestone 2 test: a 25 card hand, to see the hand scroll past twenty
   cards, which a game rarely gets to. The game's own screen code and
   input (ui.c, input.c, adamhw.c); the arrow keys move the cursor. */
#include "adamhw.h"
#include "input.h"
#include "ui.h"

static GameState g;

void main(void) {
    unsigned char i, cursor = 0, pressed;

    gfx_init();
    for (i = 0; i < 25; i++) {
        g.players[0].hand[i].color = i % 5;
        g.players[0].hand[i].value = i % 15;
    }
    g.players[0].count = 25;
    for (i = 1; i < 4; i++)
        g.players[i].count = 7;
    g.top_card.color = COLOR_RED;
    g.top_card.value = 5;
    g.top_color = COLOR_RED;
    g.direction = 1;
    g.draw_count = 50;

    ui_draw_frame();
    ui_draw_opponents(&g);
    ui_draw_table(&g);
    ui_message("HAND SCROLL TEST", "ARROWS MOVE THE CURSOR");
    ui_draw_hand(&g, cursor);
    for (;;) {
        wait_vsync();
        pressed = joy_pressed();
        if ((pressed & IN_RIGHT) && cursor + 1 < g.players[0].count) cursor++;
        else if ((pressed & IN_LEFT) && cursor > 0) cursor--;
        else continue;
        ui_draw_hand(&g, cursor);
    }
}
