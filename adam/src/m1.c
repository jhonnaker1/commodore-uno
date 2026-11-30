/* Milestone 1: the ADAM hardware test, loaded by the boot block.

   - checks it was loaded whole (the sum mkadam.py wrote in its header);
   - the TMS9928A in Graphics I, 32x24, with our own font, white on
     blue, and four colour groups' worth of tiles (red, yellow, green,
     blue), as the TI-99 port colours its cards;
   - a frame counter, from polling the VDP's frame flag (60 Hz);
   - the keyboard through EOS: each key's code, in hex, with the last
     eight kept, and a beep on the SN76489 for each;
   - hand controller 1's joystick and buttons, raw. */

#include <stdint.h>
#include "font.h"

__sfr __at 0xBE VDP_DATA;
__sfr __at 0xBF VDP_CTRL;
__sfr __at 0xFF PSG;
__sfr __at 0xC0 JOY_MODE;    /* write: read the joysticks */
__sfr __at 0xFC JOY1;

extern uint16_t image_len, image_sum;
uint8_t eos_kbd_start(void);
uint16_t eos_kbd_end(void);

#define NAME 0x1800
#define COLOUR 0x2000
#define PATTERN 0x0000
#define SPRITES 0x1B00

static void vdp_reg(uint8_t r, uint8_t v)
{
    VDP_CTRL = v;
    VDP_CTRL = 0x80 | r;
}

static void vdp_at(uint16_t a)
{
    VDP_CTRL = a & 0xFF;
    VDP_CTRL = 0x40 | (a >> 8);
}

static void vdp_fill(uint16_t a, uint8_t v, uint16_t n)
{
    vdp_at(a);
    while (n--)
        VDP_DATA = v;
}

static void glyph(uint8_t code, const uint8_t *g, uint8_t invert)
{
    uint8_t i;
    vdp_at(PATTERN + code * 8);
    for (i = 0; i < 8; i++)
        VDP_DATA = g[i] ^ invert;
}

static void put(uint8_t x, uint8_t y, const char *s)
{
    vdp_at(NAME + y * 32 + x);
    while (*s) {
        char c = *s++;
        if (c >= 'a' && c <= 'z')
            c -= 32;
        VDP_DATA = c;
    }
}

static void hex(char *p, uint16_t v, uint8_t digits)
{
    while (digits--) {
        uint8_t d = (v >> (digits * 4)) & 15;
        *p++ = d < 10 ? '0' + d : 'A' + d - 10;
    }
    *p = 0;
}

static void put_hex(uint8_t x, uint8_t y, uint16_t v, uint8_t digits)
{
    char b[5];
    hex(b, v, digits);
    put(x, y, b);
}

static void put_dec(uint8_t x, uint8_t y, uint16_t v)
{
    char b[6];
    uint8_t i = 5;
    b[5] = 0;
    do {
        b[--i] = '0' + v % 10;
        v /= 10;
    } while (v && i);
    while (i)
        b[--i] = ' ';
    put(x, y, b);
}

static void wait_frame(void)
{
    while (!(VDP_CTRL & 0x80))
        ;
}

/* SN76489: channel 0 tone (3579545 / 32 / hz), full volume; or off. */
static void beep(uint16_t hz)
{
    uint16_t n = (uint16_t)(111861UL / hz);
    PSG = 0x80 | (n & 15);
    PSG = (n >> 4) & 63;
    PSG = 0x90;
}

static void quiet(void)
{
    PSG = 0x9F;
    PSG = 0xBF;
    PSG = 0xDF;
    PSG = 0xFF;
}

static uint8_t loaded_ok(void)
{
    const uint8_t *p = (const uint8_t *)0x0100;
    uint16_t n = image_len, sum = 0;
    while (n--)
        sum += *p++;
    /* the sum's own two bytes count as 0 */
    sum -= (image_sum & 0xFF) + (image_sum >> 8);
    return sum == image_sum;
}

static const uint8_t tile_bg[4] = { 8, 11, 12, 4 };   /* red yellow green blue */
static const char tile_ch[4] = { 'R', 'Y', 'G', 'B' };

void main(void)
{
    uint8_t i, c, pending = 0, beeping = 0, joy, last_joy = 0;
    uint16_t frames = 0, k, keys = 0;
    uint8_t ok = loaded_ok();
    uint8_t history[8];

    quiet();
    vdp_reg(1, 0x80);                   /* 16K, display off, no interrupt */
    vdp_reg(0, 0x00);                   /* Graphics I */
    vdp_reg(2, NAME / 0x400);
    vdp_reg(3, COLOUR / 0x40);
    vdp_reg(4, PATTERN / 0x800);
    vdp_reg(5, SPRITES / 0x80);
    vdp_reg(6, 0x07);
    vdp_reg(7, 0x04);                   /* backdrop dark blue */

    vdp_fill(PATTERN, 0, 256 * 8);
    for (c = FONT_FIRST; c <= FONT_LAST; c++)
        glyph(c, font8x8[c - FONT_FIRST], 0);
    vdp_fill(COLOUR, 0xF4, 32);         /* white on dark blue */
    /* codes 128 + 8n: colour group 16 + n, a blank tile and a letter */
    for (i = 0; i < 4; i++) {
        glyph(129 + 8 * i, font8x8[tile_ch[i] - FONT_FIRST], 0);
        vdp_at(COLOUR + 16 + i);
        VDP_DATA = (i == 1 ? 0x10 : 0xF0) | tile_bg[i];
    }
    vdp_fill(NAME, ' ', 768);
    vdp_fill(SPRITES, 0xD0, 1);         /* no sprites */

    put(4, 1, "UNO FOR THE COLECO ADAM");
    put(3, 2, "MILESTONE 1 HARDWARE TEST");
    put(1, 4, ok ? "LOADED OK" : "LOAD BAD!");
    put(12, 4, "LEN");
    put_hex(16, 4, image_len, 4);
    put(21, 4, "SUM");
    put_hex(25, 4, image_sum, 4);
    put(1, 5, "BOOT DEVICE");
    put_hex(13, 5, *(uint8_t *)0xFD6F, 2);
    put(1, 7, "FRAMES");
    put(1, 9, "KEYS");
    put(1, 10, "LAST");
    put(1, 13, "JOY1");
    put(1, 16, "TILES");
    for (i = 0; i < 4; i++) {
        vdp_at(NAME + 15 * 32 + 8 + 5 * i);
        VDP_DATA = 128 + 8 * i; VDP_DATA = 128 + 8 * i; VDP_DATA = 128 + 8 * i;
        vdp_at(NAME + 16 * 32 + 8 + 5 * i);
        VDP_DATA = 128 + 8 * i; VDP_DATA = 129 + 8 * i; VDP_DATA = 128 + 8 * i;
        vdp_at(NAME + 17 * 32 + 8 + 5 * i);
        VDP_DATA = 128 + 8 * i; VDP_DATA = 128 + 8 * i; VDP_DATA = 128 + 8 * i;
    }
    put(1, 20, "EVERY KEY BEEPS");
    for (i = 0; i < 8; i++)
        history[i] = 0;

    vdp_reg(1, 0xC0);                   /* display on */
    (void)VDP_CTRL;                     /* clear a pending frame flag */

    for (;;) {
        wait_frame();
        frames++;
        put_dec(8, 7, frames);

        if (!pending)
            pending = eos_kbd_start() == 0;
        if (pending) {
            k = eos_kbd_end();
            if ((k >> 8) == 0) {
                pending = 0;
                for (i = 7; i; i--)
                    history[i] = history[i - 1];
                history[0] = k & 0xFF;
                keys++;
                put_dec(6, 9, keys);
                for (i = 0; i < 8; i++)
                    put_hex(6 + 3 * i, 10, history[i], 2);
                beep(1000);
                beeping = 6;
            } else if ((k >> 8) == 2) {
                pending = 0;
                put(1, 11, "KBD ERROR");
                put_hex(11, 11, k & 0xFF, 2);
            }
        }
        if (beeping && !--beeping)
            PSG = 0x9F;

        JOY_MODE = 0;
        joy = JOY1;
        if (joy != last_joy) {
            last_joy = joy;
            put_hex(6, 13, joy, 2);
            put(9, 13, joy & 1 ? "  " : "UP");
            put(12, 13, joy & 2 ? "     " : "RIGHT");
            put(18, 13, joy & 4 ? "    " : "DOWN");
            put(23, 13, joy & 8 ? "    " : "LEFT");
            put(28, 13, joy & 64 ? "    " : "FIRE");
        }
    }
}
