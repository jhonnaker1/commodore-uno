/* UNO for the Apple III, milestone 1: the hardware test.
 *
 * Shows that the boot block loaded the whole program (the header's sum),
 * that 40 column colour text and UNO's own character set are on, that
 * vertical blanks come 60 a second, and the code of each key pressed,
 * with a beep. */
#include "a3hw.h"

extern unsigned char a3_header[];

static const char hex[] = "0123456789ABCDEF";

static void put_hex(unsigned char x, unsigned char y, unsigned char v)
{
    a3_put(x, y, 0x80 | hex[v >> 4], A3_YELLOW, A3_BLACK);
    a3_put(x + 1, y, 0x80 | hex[v & 15], A3_YELLOW, A3_BLACK);
}

static void put_dec(unsigned char x, unsigned char y, unsigned int v)
{
    unsigned char i;
    for (i = 0; i < 5; i++) {
        a3_put(x + 4 - i, y, 0x80 | ('0' + v % 10), A3_WHITE, A3_BLACK);
        v /= 10;
    }
}

void main(void)
{
    unsigned int size = a3_header[3] | (a3_header[4] << 8);
    unsigned int want = a3_header[5] | (a3_header[6] << 8);
    unsigned int sum = 0, i, frames = 0, seconds = 0, keys = 0;
    unsigned char k, c;
    unsigned char hist = 0;

    for (i = 7; i < size; i++)
        sum += a3_header[i];

    gfx_init();
    a3_text(1, 0, "UNO APPLE III  MILESTONE 1", A3_WHITE, A3_DKBLUE);
    a3_text(1, 2, "LOAD:", A3_WHITE, A3_BLACK);
    if (sum == want)
        a3_text(7, 2, "OK", A3_GREEN, A3_BLACK);
    else
        a3_text(7, 2, "BAD SUM", A3_WHITE, A3_MAGENTA);
    put_dec(11, 2, size);
    a3_text(17, 2, "BYTES", A3_WHITE, A3_BLACK);

    /* the 16 colours, each named by its number */
    for (c = 0; c < 16; c++) {
        a3_put(1 + c * 2, 4, 0x80 | hex[c], c == A3_WHITE ? A3_BLACK : A3_WHITE, c);
        a3_put(2 + c * 2, 4, 0xA0, A3_WHITE, c);
    }
    /* UNO's own characters (not the ROM's): block, heart, wedge */
    a3_text(1, 6, "OWN FONT:", A3_WHITE, A3_BLACK);
    a3_put(11, 6, 0x81, A3_ORANGE, A3_BLACK);
    a3_put(12, 6, 0x82, A3_MAGENTA, A3_WHITE);
    a3_put(13, 6, 0x83, A3_GREEN, A3_BLACK);
    a3_text(15, 6, "0123456789 [*]<>", A3_AQUA, A3_BLACK);
    a3_put(32, 6, 'U', A3_WHITE, A3_BLACK);        /* inverse (below 80h) */
    a3_put(33, 6, 'N', A3_WHITE, A3_BLACK);
    a3_put(34, 6, 'O', A3_WHITE, A3_BLACK);
    /* a card, in its colours */
    a3_text(1, 8, " 7 ", A3_WHITE, A3_MAGENTA);
    a3_text(5, 8, " S ", A3_BLACK, A3_GREEN);
    a3_text(9, 8, " R ", A3_WHITE, A3_MEDBLUE);
    a3_text(13, 8, " D ", A3_BLACK, A3_YELLOW);

    a3_text(1, 10, "SECONDS:", A3_WHITE, A3_BLACK);
    a3_text(1, 12, "KEY:    MODS:    BUTTONS:    KEYS:", A3_WHITE, A3_BLACK);
    a3_text(1, 14, "PRESS KEYS: EACH ONE BEEPS", A3_GREY2, A3_BLACK);

    for (;;) {
        wait_vsync();
        if (++frames == 60) {
            frames = 0;
            put_dec(10, 10, ++seconds);
        }
        k = a3_key();
        if (k) {
            put_hex(6, 12, k);
            put_dec(35, 12, ++keys);
            put_hex(1 + (hist & 7) * 3, 16, k);
            ++hist;
            a3_tone(150, 200);          /* M1: measure its pitch */
        }
        put_hex(14, 12, a3_mods());
        put_hex(27, 12, a3_buttons());
    }
}
