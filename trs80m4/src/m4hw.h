#ifndef M4HW_H
#define M4HW_H

/* The Model 4 platform layer (m4hw.c): the 80x24 screen, the keyboard and
   the clock, all driven directly with interrupts off (see README.md).

   Every port's game loop calls wait_vsync() once a frame. Here it waits
   for the next clock tick (60 a second), copies the rows drawn since the
   last one to the screen, and scans the keyboard into a queue, so no key
   is missed and nothing is seen half drawn. */

#define SCR_W 80
#define SCR_H 24
#define REV 0x80 /* or'ed into a character: shown in reverse video */

void gfx_init(void);
void wait_vsync(void);

/* Keys pressed, oldest first; 0 when there are none. Letters come as
   lower case, digits as digits; ENTER '\r', the space bar ' ', and the
   arrow keys as 0x1C left, 0x1D right, 0x1E up, 0x1F down. BREAK never
   comes back: it ends the program (gfx_quit()). */
int gfx_next_key(void);
/* Drop the keys queued so far: called when the human is asked something,
   so a key pressed during a CPU turn can't answer it. */
void gfx_flush_input(void);

/* Back to LS-DOS: a clear screen, its own mode, interrupts on. */
void gfx_quit(void);

/* Drawing into the screen buffer; it reaches the screen at the next
   wait_vsync(). */
void scr_clear_rows(unsigned char y0, unsigned char y1); /* rows y0..y1-1 */
void scr_put(unsigned char x, unsigned char y, unsigned char ch);
void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char rev);
void scr_fill(unsigned char x, unsigned char y, unsigned char w, unsigned char h,
              unsigned char ch);

#endif
