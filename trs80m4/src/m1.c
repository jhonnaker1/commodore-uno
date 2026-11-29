/* Milestone 1 go/no-go for the TRS-80 Model 4: under LS-DOS 6, take the
   machine over the way UNO will (interrupts off, hardware direct), and show
   the four things the port needs: the 80x24 screen, reverse video and the
   block graphics, the keyboard, and the speaker. Then hand the machine back
   to LS-DOS.

   Hardware (as SDLTRS emulates it, src/trs_io.c and trs_memory.c):
   - OUT 84h: bit 7 video page, bit 3 reverse video (characters 128-255 are
     0-127 reversed; without it 128-191 are 2x3 block graphics), bit 2 the
     80x24 screen, bits 1-0 the memory map. In map 2 the keyboard is at
     F400h and the screen at F800h; map 3 is all RAM, as LS-DOS runs.
   - IN E0h: the interrupt latch, inverted; bit 2 low = a clock tick (60 a
     second at 4 MHz) is waiting. IN ECh acknowledges it.
   - OUT 90h: bit 0 is the speaker. */
#include <stdint.h>
#include <string.h>

__sfr __at 0x84 OPREG;
__sfr __at 0x90 SPEAKER;
__sfr __at 0xE0 IRQ_LATCH;
__sfr __at 0xEC TIMER_ACK;

#define VIDEO ((volatile uint8_t *)0xF800)
#define KBD_ALL (*(volatile uint8_t *)0xF4FF) /* every row at once */
#define COLS 80
#define ROWS 24

#define MODE_80 0x04
#define MODE_INV 0x08
#define MAP_IO 0x02  /* keyboard and screen visible */
#define MAP_RAM 0x03 /* all RAM */

static uint8_t screen[COLS * ROWS];
static uint8_t inverse;

static void out84(uint8_t map) {
    OPREG = 0x80 | MODE_80 | (inverse ? MODE_INV : 0) | map;
}

static void show(void) {
    out84(MAP_IO);
    memcpy((void *)VIDEO, screen, COLS * ROWS);
    out84(MAP_RAM);
}

static uint8_t keys_down(void) {
    uint8_t k;
    out84(MAP_IO);
    k = KBD_ALL;
    out84(MAP_RAM);
    return k;
}

static void wait_tick(void) {
    while (IRQ_LATCH & 0x04)
        ;
    (void)TIMER_ACK;
}

static void put(uint8_t x, uint8_t y, const char *s, uint8_t rev) {
    uint8_t *p = screen + y * COLS + x;
    while (*s) *p++ = (uint8_t)*s++ | (rev ? 0x80 : 0);
}

static void put_num(uint8_t x, uint8_t y, uint16_t n) {
    char b[6];
    uint8_t i = 5;
    b[5] = 0;
    do { b[--i] = (char)('0' + n % 10); n /= 10; } while (n && i);
    put(x, y, b + i, 0);
}

/* About 1 kHz for a fifth of a second, timed by the clock ticks. */
static void beep(void) {
    uint8_t t;
    uint16_t i;
    for (t = 0; t < 12; t++) {
        for (i = 0; i < 30; i++) {
            uint8_t d;
            SPEAKER = 1;
            for (d = 0; d < 40; d++) __asm__("nop");
            SPEAKER = 0;
            for (d = 0; d < 40; d++) __asm__("nop");
        }
        if (!(IRQ_LATCH & 0x04)) (void)TIMER_ACK;
    }
}

static void wait_key(uint8_t row) {
    uint16_t frames = 0;
    while (keys_down()) wait_tick();
    for (;;) {
        wait_tick();
        put(60, row, "frame", 0);
        put_num(66, row, ++frames);
        show();
        if (keys_down()) break;
    }
    beep();
}

void main(void) {
    uint8_t i;
    __asm__("di");

    /* 1: text and reverse video */
    inverse = 1;
    memset(screen, ' ', sizeof screen);
    put(0, 0, "UNO for the TRS-80 Model 4 -- milestone 1", 0);
    put(0, 2, "Normal text: The quick brown fox jumps over the lazy dog 0123456789", 0);
    put(0, 3, "Reverse video: The quick brown fox jumps over the lazy dog", 1);
    for (i = 0; i < 96; i++) screen[5 * COLS + i % 80 + (i / 80) * COLS] = (uint8_t)(32 + i);
    put(0, 8, " R5 ", 1); put(5, 8, " Y7 ", 1); put(10, 8, " G+2 ", 1); put(16, 8, " B S ", 1);
    put(0, 23, "Press any key", 0);
    show();
    wait_key(23);

    /* 2: block graphics */
    inverse = 0;
    memset(screen, ' ', sizeof screen);
    put(0, 0, "Block graphics: characters 128-191, 2x3 blocks each", 0);
    for (i = 0; i < 64; i++) {
        screen[2 * COLS + i] = (uint8_t)(128 + i);
        screen[3 * COLS + i] = (uint8_t)(128 + i);
    }
    for (i = 0; i < 12; i++) {
        screen[6 * COLS + i] = 191;          /* solid */
        screen[7 * COLS + i] = (uint8_t)(128 + 0x15); /* the left column of blocks */
        screen[8 * COLS + i] = (uint8_t)(128 + 0x2A); /* the right one */
    }
    put(0, 23, "Press any key to go back to LS-DOS", 0);
    show();
    wait_key(23);

    /* back to LS-DOS: a clear screen, its own mode, interrupts on */
    memset(screen, ' ', sizeof screen);
    show();
    __asm__("ei");
}
