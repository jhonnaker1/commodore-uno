/* The Model 4 platform layer (see m4hw.h and README.md).

   Hardware, as SDLTRS emulates it (src/trs_io.c, trs_memory.c,
   trs_sdl_keyboard.c):
   - OUT 84h: bit 7 video page, bit 3 reverse video, bit 2 the 80x24
     screen, bits 1-0 the memory map: 2 shows the keyboard at F400h and the
     screen at F800h, 3 is all RAM, as LS-DOS runs.
   - The keyboard is a matrix of eight rows read at F400h + (1 << row), a
     bit a key: row 0 @ A-G, 1 H-O, 2 P-W, 3 X Y Z, 4 0-7, 5 8 9 : ; , - . /,
     6 ENTER CLEAR BREAK up down left right space, 7 the shifts, CTRL, CAPS
     and F1-F3.
   - IN E0h bit 2 low: a clock tick is waiting; IN ECh acknowledges it. */
#include <stdint.h>
#include <string.h>
#include "m4hw.h"

__sfr __at 0x84 OPREG;
__sfr __at 0xE0 IRQ_LATCH;
__sfr __at 0xEC TIMER_ACK;

#define VIDEO ((volatile uint8_t *)0xF800)
#define KBD ((volatile uint8_t *)0xF400)

#define MODE 0x8C /* video page, reverse video, 80x24 */
#define MAP_IO 0x02
#define MAP_RAM 0x03

static uint8_t screen[SCR_W * SCR_H];
static uint8_t dirty_top = SCR_H, dirty_bot;

static void mark(uint8_t y0, uint8_t y1) {
    if (y0 < dirty_top) dirty_top = y0;
    if (y1 > dirty_bot) dirty_bot = y1;
}

/* ---- keyboard ---- */

/* What each key gives gfx_next_key(), by row and bit; 0 = nothing. */
static const char keymap[8][8] = {
    {'@', 'a', 'b', 'c', 'd', 'e', 'f', 'g'},
    {'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o'},
    {'p', 'q', 'r', 's', 't', 'u', 'v', 'w'},
    {'x', 'y', 'z', 0, 0, 0, 0, 0},
    {'0', '1', '2', '3', '4', '5', '6', '7'},
    {'8', '9', ':', ';', ',', '-', '.', '/'},
    {'\r', 0, 0x1B /* BREAK */, 0x1E, 0x1F, 0x1C, 0x1D, ' '},
    {0, 0, 0, 0, 0, 0, 0, 0},
};

static uint8_t last_rows[8];

#define KEYQ 16
static char keyq[KEYQ];
static uint8_t kq_head, kq_tail;

static void scan_keys(void) {
    uint8_t r, b, now, fresh;
    OPREG = MODE | MAP_IO;
    for (r = 0; r < 8; r++) {
        now = KBD[1 << r];
        fresh = now & (uint8_t)~last_rows[r];
        last_rows[r] = now;
        for (b = 0; fresh; b++, fresh >>= 1) {
            if (fresh & 1) {
                char c = keymap[r][b];
                uint8_t next = (uint8_t)((kq_tail + 1) % KEYQ);
                if (c && next != kq_head) {
                    keyq[kq_tail] = c;
                    kq_tail = next;
                }
            }
        }
    }
    OPREG = MODE | MAP_RAM;
}

int gfx_next_key(void) {
    char c;
    if (kq_head == kq_tail) return 0;
    c = keyq[kq_head];
    kq_head = (uint8_t)((kq_head + 1) % KEYQ);
    if (c == 0x1B) gfx_quit();
    return (unsigned char)c;
}

void gfx_flush_input(void) {
    kq_head = kq_tail;
}

/* ---- the frame ---- */

void gfx_init(void) {
    __asm__("di");
    memset(screen, ' ', sizeof screen);
    dirty_top = 0;
    dirty_bot = SCR_H;
    /* don't take the key that started us as a press */
    scan_keys();
    kq_head = kq_tail;
}

void wait_vsync(void) {
    while (IRQ_LATCH & 0x04)
        ;
    (void)TIMER_ACK;
    if (dirty_top < dirty_bot) {
        OPREG = MODE | MAP_IO;
        memcpy((void *)(VIDEO + dirty_top * SCR_W), screen + dirty_top * SCR_W,
               (dirty_bot - dirty_top) * SCR_W);
        OPREG = MODE | MAP_RAM;
        dirty_top = SCR_H;
        dirty_bot = 0;
    }
    scan_keys();
}

void dos_exit(void); /* crt0.s */

void gfx_quit(void) {
    OPREG = MODE | MAP_IO;
    memset((void *)VIDEO, ' ', SCR_W * SCR_H);
    OPREG = 0x80 | 0x04 | MAP_RAM; /* LS-DOS's: 80x24, no reverse video */
    __asm__("ei");
    dos_exit();
}

/* ---- drawing ---- */

void scr_clear_rows(unsigned char y0, unsigned char y1) {
    memset(screen + y0 * SCR_W, ' ', (y1 - y0) * SCR_W);
    mark(y0, y1);
}

void scr_put(unsigned char x, unsigned char y, unsigned char ch) {
    screen[y * SCR_W + x] = ch;
    mark(y, y + 1);
}

void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char rev) {
    uint8_t *p = screen + y * SCR_W + x;
    uint8_t r = rev ? REV : 0;
    while (*s && x < SCR_W) {
        *p++ = (uint8_t)*s++ | r;
        x++;
    }
    mark(y, y + 1);
}

void scr_fill(unsigned char x, unsigned char y, unsigned char w, unsigned char h,
              unsigned char ch) {
    uint8_t j;
    for (j = 0; j < h; j++) memset(screen + (y + j) * SCR_W + x, ch, w);
    mark(y, y + h);
}
