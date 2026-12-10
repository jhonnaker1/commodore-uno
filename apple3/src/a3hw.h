/* UNO for the Apple III: the hardware, bare metal (no SOS), in a3hw.c.

   The screen is 40 column colour text: each character cell has its own
   foreground and background, from sixteen colours, so a card is a solid
   tile in its colour. The 128 characters are UNO's own (a3font.h): the
   Apple III has no character ROM.

   wait_vsync(), which the game loop calls once a frame, waits for the
   next vertical blank, and reads the keyboard while it waits into a
   queue of keys, so none pressed while the game is busy is missed.
   Interrupts stay off throughout. */
#ifndef A3HW_H
#define A3HW_H

#define COLS 40
#define ROWS 24

/* The text colours (the Apple III's own order, not the Apple II's). It
   has no red: UNO's red cards are orange. */
enum {
    A3_BLACK, A3_MAGENTA, A3_DKBLUE, A3_PURPLE, A3_DKGREEN, A3_GREY1,
    A3_MEDBLUE, A3_LTBLUE, A3_BROWN, A3_ORANGE, A3_GREY2, A3_PINK,
    A3_GREEN, A3_YELLOW, A3_AQUA, A3_WHITE
};

/* What scr_put and scr_puts draw in: */
#define COL_NORMAL 0    /* white text on black */
#define COL_RED 1       /* the card colours: a tile of that colour */
#define COL_YELLOW 2
#define COL_GREEN 3
#define COL_BLUE 4
#define COL_WILD 5      /* the four colours, a cell each */
#define COL_SELECTED 6  /* the cursor: black on white */
#define COL_TITLE 7     /* yellow text */
#define COL_DIM 8       /* grey text */

void gfx_init(void);
void wait_vsync(void);

/* Keys, oldest first; 0 when there are none. The Apple III's codes:
   letters and digits as typed, RETURN 0Dh, ESCAPE 1Bh, space ' ', and the
   arrows 08h left, 15h right, 0Bh up, 0Ah down. */
unsigned char gfx_next_key(void);
/* Drop the keys queued so far: called when the human is asked something,
   so a key pressed during a CPU turn can't answer it. */
void gfx_flush_input(void);

void scr_clear(void);
void scr_put(unsigned char x, unsigned char y, char ch, unsigned char color);
void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char color);
void scr_put_num(unsigned char x, unsigned char y, unsigned int n);
void scr_fill_rect(unsigned char x, unsigned char y, unsigned char w, unsigned char h);

/* Underneath: character C (below 80h shows inverse) at X, Y in FG on BG. */
void a3_put(unsigned char x, unsigned char y, unsigned char c,
            unsigned char fg, unsigned char bg);
void a3_text(unsigned char x, unsigned char y, const char *s,
             unsigned char fg, unsigned char bg);
unsigned char a3_key(void);
unsigned char a3_mods(void);
unsigned char a3_buttons(void);

/* Click the speaker COUNT times, DELAY loops of 5 cycles apart. */
void __fastcall__ a3_tone(unsigned char delay, unsigned int count);
/* A square wave: CLICKS flips, HALF loops of 20 cycles apart (a3tone.s). */
void __fastcall__ a3_square(unsigned int half, unsigned int clicks);

#endif
