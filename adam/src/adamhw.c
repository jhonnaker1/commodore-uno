/* The ADAM platform layer: see adamhw.h. */
#include <stdint.h>
#include "adamhw.h"
#include "font.h"

__sfr __at 0xBE VDP_DATA;
__sfr __at 0xBF VDP_CTRL;
__sfr __at 0xC0 JOY_MODE;   /* write: the controllers read their joysticks */
__sfr __at 0xFC JOY1;

uint8_t eos_kbd_start(void);
uint16_t eos_kbd_end(void);
void vdp_write_row(uint16_t vram, const uint8_t *src);

#define NAME 0x1800
#define COLOUR 0x2000
#define PATTERN 0x0000
#define SPRITES 0x1B00

/* The TMS9928A's colours (unsigned, or SDCC warns of an overflow at
   (C_WHITE << 4) | ...). */
#define C_TRANS 0u
#define C_BLACK 1u
#define C_MEDGREEN 2u
#define C_LTBLUE 5u
#define C_MEDRED 8u
#define C_LTYELLOW 11u
#define C_MAGENTA 13u
#define C_WHITE 15u

/* The character codes, a colour group (eight codes) at a time, as the
   TI-99/4A port spends them (ti99/src/tivid.h):

     codes   0- 23  groups  0- 2   COL_SELECTED
     codes  32-127  groups  4-15   our font, white on the backdrop
     codes 128-151  groups 16-18   COL_RED
     codes 152-175  groups 19-21   COL_YELLOW
     codes 176-199  groups 22-24   COL_GREEN
     codes 200-223  groups 25-27   COL_BLUE
     codes 224-247  groups 28-30   COL_WILD

   Each coloured range holds the same 23 glyphs, CGLYPHS: what a card
   face is drawn with. Any other character comes out in white. */
static const char CGLYPHS[] = "0123456789SVDWFRYGB[]? ";
#define NGLYPH 23

static const uint8_t range_base[7] = { 0, 128, 152, 176, 200, 224, 0 };
static const uint8_t range_colour[7] = {
    (C_WHITE << 4) | C_TRANS,
    (C_BLACK << 4) | C_MEDRED,
    (C_BLACK << 4) | C_LTYELLOW,
    (C_BLACK << 4) | C_MEDGREEN,
    (C_BLACK << 4) | C_LTBLUE,
    (C_WHITE << 4) | C_MAGENTA,
    (C_BLACK << 4) | C_WHITE,
};

/* Glyphs the font hasn't got: '[' and ']' (it stops at Z), the edges of
   a card, and '*' (blank in it), for the title. */
static const uint8_t bracket[2][8] = {
    { 0x70, 0x40, 0x40, 0x40, 0x40, 0x40, 0x70, 0x00 },
    { 0x70, 0x10, 0x10, 0x10, 0x10, 0x10, 0x70, 0x00 },
};
static const uint8_t star[8] = { 0x00, 0x20, 0xA8, 0x70, 0xA8, 0x20, 0x00, 0x00 };

static uint8_t glyph_slot[128];
static uint8_t screen[ROWS * COLS];
static uint8_t dirty[ROWS];

/* Rows copied in one vertical blank: about 70 lines of 228 T-states,
   and a row takes some 800 with its set up. */
#define ROWS_PER_BLANK 14

static const uint8_t *glyph(char c)
{
    if (c == '[')
        return bracket[0];
    if (c == ']')
        return bracket[1];
    if (c == '*')
        return star;
    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (c < FONT_FIRST || c > FONT_LAST)
        c = ' ';
    return font8x8[c - FONT_FIRST];
}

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

/* Only with the display off, when the VDP takes bytes at any speed. */
static void vdp_pattern(uint8_t code, const uint8_t *g)
{
    uint8_t i;
    vdp_at(PATTERN + code * 8);
    for (i = 0; i < 8; i++)
        VDP_DATA = g[i];
}

/* ---- keys ---- */

#define QLEN 16
static uint8_t queue[QLEN];
static uint8_t q_head, q_tail;
static uint8_t kbd_asked;
static uint8_t joy_last;

static void push_key(uint8_t k)
{
    uint8_t next = (q_tail + 1) & (QLEN - 1);
    if (next != q_head) {
        queue[q_tail] = k;
        q_tail = next;
    }
}

unsigned char gfx_next_key(void)
{
    uint8_t k;
    if (q_head == q_tail)
        return 0;
    k = queue[q_head];
    q_head = (q_head + 1) & (QLEN - 1);
    return k;
}

void gfx_flush_input(void)
{
    q_head = q_tail;
}

/* The keyboard is an AdamNet device: EOS asks it for a key and the
   answer comes some time later, so each frame either asks or looks for
   the answer. */
static void poll_keyboard(void)
{
    uint16_t k;
    if (!kbd_asked) {
        kbd_asked = eos_kbd_start() == 0;
        return;
    }
    k = eos_kbd_end();
    if ((k >> 8) == 1)
        return;                 /* no answer yet */
    kbd_asked = 0;
    if ((k >> 8) == 0)
        push_key(k & 0xFF);
}

/* Hand controller 1, active low: bit 0 up, 1 right, 2 down, 3 left,
   6 fire. Bit 7 reads differently from emulator to emulator; it's
   ignored. Each newly pressed direction or fire is a key. */
static void poll_joystick(void)
{
    uint8_t j, now;
    JOY_MODE = 0;
    j = ~JOY1 & 0x4F;
    now = j & ~joy_last;
    joy_last = j;
    if (now & 0x01) push_key(0xA0);
    if (now & 0x02) push_key(0xA1);
    if (now & 0x04) push_key(0xA2);
    if (now & 0x08) push_key(0xA3);
    if (now & 0x40) push_key(0x0D);
}

/* ---- the screen ---- */

void gfx_init(void)
{
    uint8_t col, i;
    uint16_t n;

    vdp_reg(1, 0x80);                   /* 16K, display off, no interrupt */
    vdp_reg(0, 0x00);                   /* Graphics I */
    vdp_reg(2, NAME / 0x400);
    vdp_reg(3, COLOUR / 0x40);
    vdp_reg(4, PATTERN / 0x800);
    vdp_reg(5, SPRITES / 0x80);
    vdp_reg(6, 0x07);
    vdp_reg(7, C_BLACK);                /* the backdrop: black, as the
                                           blue cards are lost on blue */

    vdp_at(PATTERN);
    for (n = 0; n < 256 * 8; n++)
        VDP_DATA = 0;
    for (i = FONT_FIRST; i <= FONT_LAST; i++)
        vdp_pattern(i, glyph(i));
    vdp_pattern('[', glyph('['));
    vdp_pattern(']', glyph(']'));

    for (i = 0; i < 128; i++)
        glyph_slot[i] = 0xFF;
    for (i = 0; i < NGLYPH; i++)
        glyph_slot[(uint8_t)CGLYPHS[i]] = i;
    for (col = COL_RED; col <= COL_SELECTED; col++)
        for (i = 0; i < NGLYPH; i++)
            vdp_pattern(range_base[col] + i, glyph(CGLYPHS[i]));

    vdp_at(COLOUR);
    for (i = 0; i < 32; i++)
        VDP_DATA = range_colour[COL_NORMAL];
    for (col = COL_RED; col <= COL_SELECTED; col++) {
        vdp_at(COLOUR + range_base[col] / 8);
        VDP_DATA = range_colour[col];
        VDP_DATA = range_colour[col];
        VDP_DATA = range_colour[col];
    }

    vdp_at(SPRITES);
    VDP_DATA = 0xD0;                    /* no sprites */

    scr_clear();
    for (i = 0; i < ROWS; i++) {
        vdp_write_row(NAME + i * COLS, screen + i * COLS);
        dirty[i] = 0;
    }
    vdp_reg(1, 0xC0);                   /* display on */

    JOY_MODE = 0;
    joy_last = ~JOY1 & 0x4F;            /* held at start: not a press */
}

/* The VDP sets its frame flag as the picture ends, and reading the
   status clears it. The flag may have been set long ago, if the program
   was busy: clear it, then wait for the next, so the copying starts at
   the top of the vertical blank. */
void wait_vsync(void)
{
    uint8_t row, done = 0;
    (void)VDP_CTRL;
    while (!(VDP_CTRL & 0x80))
        ;
    for (row = 0; row < ROWS && done < ROWS_PER_BLANK; row++) {
        if (dirty[row]) {
            vdp_write_row(NAME + row * COLS, screen + row * COLS);
            dirty[row] = 0;
            done++;
        }
    }
    poll_keyboard();
    poll_joystick();
}

void scr_clear(void)
{
    uint16_t i;
    for (i = 0; i < ROWS * COLS; i++)
        screen[i] = ' ';
    for (i = 0; i < ROWS; i++)
        dirty[i] = 1;
}

static uint8_t code_for(char ch, uint8_t colour)
{
    uint8_t c = (uint8_t)ch, slot;
    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (colour == COL_NORMAL || c >= 128)
        return c;
    slot = glyph_slot[c];
    if (slot == 0xFF)
        return c;
    return range_base[colour] + slot;
}

void scr_put(unsigned char x, unsigned char y, char ch, unsigned char colour)
{
    screen[y * COLS + x] = code_for(ch, colour);
    dirty[y] = 1;
}

void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char colour)
{
    uint8_t *p = screen + y * COLS + x;
    uint8_t i = 0;
    while (s[i] && x + i < COLS) {
        p[i] = code_for(s[i], colour);
        i++;
    }
    dirty[y] = 1;
}

/* Three columns, padded on the right, so a shrinking number can't leave
   a digit behind. */
void scr_put_num(unsigned char x, unsigned char y, unsigned int n)
{
    char b[4];
    if (n >= 100) {
        b[0] = '0' + n / 100; b[1] = '0' + (n / 10) % 10; b[2] = '0' + n % 10;
    } else if (n >= 10) {
        b[0] = '0' + n / 10; b[1] = '0' + n % 10; b[2] = ' ';
    } else {
        b[0] = '0' + n; b[1] = ' '; b[2] = ' ';
    }
    b[3] = 0;
    scr_puts(x, y, b, COL_NORMAL);
}

void scr_fill_rect(unsigned char x, unsigned char y, unsigned char w, unsigned char h)
{
    uint8_t r, i;
    for (r = 0; r < h; r++) {
        uint8_t *p = screen + (y + r) * COLS + x;
        for (i = 0; i < w; i++)
            p[i] = ' ';
        dirty[y + r] = 1;
    }
}
