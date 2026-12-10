/* UNO for the Apple III: the screen, the keyboard, the joystick buttons
   (see a3hw.h). */
#include "a3hw.h"
#include <string.h>
#include "a3font.h"

#define IO(a) (*(volatile unsigned char *)(a))

/* A soft switch is worked by reading it. cc65 drops a read whose value
   goes nowhere, even a volatile one, so the value is kept here. */
static unsigned char touched;
#define TOUCH(a) (touched = IO(a))

#define KBD      0xC000
#define KBDMODS  0xC008
#define KBDSTRB  0xC010
#define VIA_PCR  0xFFEC   /* the second 6522: CB2 is vertical blank */
#define VIA_IFR  0xFFED

/* The text rows: Apple II order, characters in page 0400h, their
   colours in 0800h (high nibble foreground, low background). */
static const unsigned int row_addr[ROWS] = {
    0x400, 0x480, 0x500, 0x580, 0x600, 0x680, 0x700, 0x780,
    0x428, 0x4A8, 0x528, 0x5A8, 0x628, 0x6A8, 0x728, 0x7A8,
    0x450, 0x4D0, 0x550, 0x5D0, 0x650, 0x6D0, 0x750, 0x7D0
};

/* The screen holes the character RAM is loaded through: each holds a
   row pair of four characters, and the hole 400h above it their codes. */
static const unsigned int hole[8] = {
    0x478, 0x4F8, 0x578, 0x5F8, 0x678, 0x6F8, 0x778, 0x7F8
};

/* The keys pressed, oldest first: wait_vsync() fills it. */
#define QUEUE 16
static unsigned char queue[QUEUE];
static unsigned char q_head, q_tail;

static void poll_key(void)
{
    unsigned char k = IO(KBD), next;
    if (!(k & 0x80))
        return;
    TOUCH(KBDSTRB);
    next = (unsigned char)((q_tail + 1) & (QUEUE - 1));
    if (next != q_head) {
        queue[q_tail] = k & 0x7F;
        q_tail = next;
    }
}

static void vblank(void)
{
    IO(VIA_IFR) = 0x08;             /* clear CB2's flag, */
    while (!(IO(VIA_IFR) & 0x08))   /* and wait for it to rise */
        ;
}

void wait_vsync(void)
{
    IO(VIA_IFR) = 0x08;
    while (!(IO(VIA_IFR) & 0x08))
        poll_key();
}

unsigned char gfx_next_key(void)
{
    unsigned char k;
    poll_key();
    if (q_head == q_tail)
        return 0;
    k = queue[q_head];
    q_head = (unsigned char)((q_head + 1) & (QUEUE - 1));
    return k;
}

void gfx_flush_input(void)
{
    poll_key();
    q_head = q_tail;
}

/* Load the 128 characters, eight a frame: the hardware copies the holes
   into the character RAM in each vertical blank while C0DBh is on. */
static void load_font(void)
{
    unsigned char c, i, j, r, ch;
    unsigned char *p;
    const unsigned char *g;

    TOUCH(0xC0DB);
    for (c = 0; c < 128; c += 8) {
        for (i = 0; i < 8; i++) {
            p = (unsigned char *)hole[i];
            r = (i & 3) * 2;
            for (j = 0; j < 4; j++) {
                ch = c + j + (i & 4);
                g = &a3font[ch * 8 + r];
                p[j] = g[0];
                p[j + 4] = g[1];
                p[j + 0x400] = ch;
                p[j + 0x404] = ch;
            }
        }
        vblank();
        vblank();
    }
    TOUCH(0xC0DA);
}

void a3_put(unsigned char x, unsigned char y, unsigned char c,
            unsigned char fg, unsigned char bg)
{
    unsigned char *p = (unsigned char *)(row_addr[y] + x);
    p[0] = c;
    p[0x400] = (fg << 4) | bg;
}

void a3_text(unsigned char x, unsigned char y, const char *s,
             unsigned char fg, unsigned char bg)
{
    while (*s)
        a3_put(x++, y, 0x80 | *s++, fg, bg);
}

/* The colour byte (foreground << 4 | background) of each COL_ (a3hw.h).
   COL_WILD's comes from wild_attr instead, one for each column, so a
   tile four cells wide shows all four card colours. */
#define ATTR(fg, bg) (((fg) << 4) | (bg))
static const unsigned char col_attr[9] = {
    ATTR(A3_WHITE, A3_BLACK),       /* COL_NORMAL */
    ATTR(A3_BLACK, A3_ORANGE),      /* COL_RED */
    ATTR(A3_BLACK, A3_YELLOW),      /* COL_YELLOW */
    ATTR(A3_BLACK, A3_GREEN),       /* COL_GREEN */
    ATTR(A3_WHITE, A3_MEDBLUE),     /* COL_BLUE */
    0,                              /* COL_WILD */
    ATTR(A3_BLACK, A3_WHITE),       /* COL_SELECTED */
    ATTR(A3_YELLOW, A3_BLACK),      /* COL_TITLE */
    ATTR(A3_GREY2, A3_BLACK)        /* COL_DIM */
};
static const unsigned char wild_attr[4] = {
    ATTR(A3_BLACK, A3_ORANGE), ATTR(A3_BLACK, A3_YELLOW),
    ATTR(A3_BLACK, A3_GREEN), ATTR(A3_WHITE, A3_MEDBLUE)
};

void scr_put(unsigned char x, unsigned char y, char ch, unsigned char color)
{
    static unsigned char *p;
    p = (unsigned char *)row_addr[y] + x;
    p[0] = 0x80 | ch;
    p[0x400] = (color == COL_WILD) ? wild_attr[x & 3] : col_attr[color];
}

void scr_puts(unsigned char x, unsigned char y, const char *s, unsigned char color)
{
    static unsigned char *p;
    static unsigned char a;
    if (color == COL_WILD) {
        while (*s)
            scr_put(x++, y, *s++, color);
        return;
    }
    p = (unsigned char *)row_addr[y] + x;
    a = col_attr[color];
    for (; *s; ++s, ++p) {
        p[0] = 0x80 | *s;
        p[0x400] = a;
    }
}

void scr_put_num(unsigned char x, unsigned char y, unsigned int n)
{
    char buf[6];
    unsigned char i = 5;
    buf[5] = 0;
    do {
        buf[--i] = (char)('0' + n % 10);
        n /= 10;
    } while (n && i);
    scr_puts(x, y, &buf[i], COL_NORMAL);
}

void scr_fill_rect(unsigned char x, unsigned char y, unsigned char w, unsigned char h)
{
    unsigned char *p;
    for (; h; --h, ++y) {
        p = (unsigned char *)(row_addr[y] + x);
        memset(p, 0xA0, w);                         /* spaces, */
        memset(p + 0x400, (A3_WHITE << 4) | A3_BLACK, w); /* white on black */
    }
}

void scr_clear(void)
{
    scr_fill_rect(0, 0, COLS, ROWS);
}

void gfx_init(void)
{
    IO(VIA_PCR) = (IO(VIA_PCR) & 0x1F) | 0x60;  /* CB2: rising edge */
    scr_clear();
    load_font();
    /* 40 column colour text: VM0 on, VM1, VM2 (page 1) and VM3 off */
    TOUCH(0xC052);
    TOUCH(0xC054);
    TOUCH(0xC056);
    TOUCH(0xC051);
}

unsigned char a3_key(void)
{
    return gfx_next_key();
}

unsigned char a3_mods(void)
{
    return IO(KBDMODS);
}

unsigned char a3_buttons(void)
{
    unsigned char b = 0;
    if (IO(0xC060) & 0x80) b |= 1;
    if (IO(0xC061) & 0x80) b |= 2;
    if (IO(0xC062) & 0x80) b |= 4;
    if (IO(0xC063) & 0x80) b |= 8;
    return b;
}
