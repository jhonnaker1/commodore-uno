#ifndef ADAMHW_H
#define ADAMHW_H

/* The ADAM platform layer (adamhw.c): the screen, the keyboard and the
   hand controller, with interrupts off throughout.

   The screen is the TMS9928A in Graphics I, 32x24 characters. Drawing
   goes into a copy of the screen in RAM; wait_vsync(), which every
   port's game loop calls once a frame, waits for the frame to end and
   copies the rows changed since to the VDP while the beam is in the
   vertical blank, the time the VDP takes bytes as fast as the Z80 can
   send them. It also reads the keyboard (through EOS) and the joystick
   into one queue of keys, so none is missed.

   Colour: Graphics I has no per-cell colour. Each group of eight
   character codes has one foreground/background pair, so a card's colour
   is chosen by drawing it from that colour's copy of the few glyphs a
   card face needs, as the TI-99/4A port does (see adamhw.c). */

#define COLS 32
#define ROWS 24

/* Which copy of a glyph scr_put/scr_puts draw: */
#define COL_NORMAL 0    /* white text on the backdrop */
#define COL_RED 1
#define COL_YELLOW 2
#define COL_GREEN 3
#define COL_BLUE 4
#define COL_WILD 5
#define COL_SELECTED 6  /* the cursor: black on white */

void gfx_init(void);
void wait_vsync(void);

/* Keys, oldest first; 0 when there are none. The ADAM's own codes:
   letters and digits as typed, RETURN 0x0D, space ' ', and the arrow
   keys 0xA0 up, 0xA1 right, 0xA2 down, 0xA3 left. The joystick comes as
   the arrow codes and its (left) fire button as RETURN. */
unsigned char gfx_next_key(void);
/* Drop the keys queued so far: called when the human is asked something,
   so a key pressed during a CPU turn can't answer it. */
void gfx_flush_input(void);

void scr_clear(void);
void scr_put(unsigned char x, unsigned char y, char ch, unsigned char color);
void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char color);
void scr_put_num(unsigned char x, unsigned char y, unsigned int n);
void scr_fill_rect(unsigned char x, unsigned char y, unsigned char w, unsigned char h);

#endif
