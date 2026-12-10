#!/usr/bin/env python3
"""Make src/a3font.h, the Apple III character set UNO loads.

The Apple III has no character ROM: its 128 characters live in RAM, and a
program loads its own (SOS normally does). The letters come from the
ADAM's font (adam/src/font.h, itself a copy of the ST's), with the
glyphs it lacks added here. Codes 32-95 are ASCII; codes 0-31 are UNO's
own pictures.

The Apple III draws a glyph's bit 0 as its leftmost dot and shows 7 dots;
bit 7 of a row asks for flashing in the inverse characters, so it stays
0. The source font has its leftmost dot in bit 7 and the eighth column
empty.

    python3 tools/mkfont.py ../adam/src/font.h > src/a3font.h
"""
import re
import sys

src = open(sys.argv[1]).read()
rows = re.findall(r"\{((?:0x[0-9A-Fa-f]{2},?){8})\}", src)
ascii_glyphs = [[int(v, 16) for v in r.split(",")] for r in rows]
assert len(ascii_glyphs) == 59, len(ascii_glyphs)   # ' ' .. 'Z'

EXTRA = {
    '[': [0x70, 0x40, 0x40, 0x40, 0x40, 0x40, 0x70, 0x00],
    ']': [0x70, 0x10, 0x10, 0x10, 0x10, 0x10, 0x70, 0x00],
    '*': [0x00, 0x20, 0xA8, 0x70, 0xA8, 0x20, 0x00, 0x00],
    '<': [0x10, 0x20, 0x40, 0x80, 0x40, 0x20, 0x10, 0x00],
    '>': [0x40, 0x20, 0x10, 0x08, 0x10, 0x20, 0x40, 0x00],
    '^': [0x20, 0x50, 0x88, 0x00, 0x00, 0x00, 0x00, 0x00],
    '_': [0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x00],
}

# UNO's own pictures, codes 0-31, drawn as 7x8 ASCII art ('#' = dot).
PICTURES = {
    1: ["#######"] * 8,                                   # solid block
    2: [" ## ## ", "#######", "#######", "#######",       # heart, the M1 test
        " ##### ", "  ###  ", "   #   ", "       "],
    3: ["#      ", "##     ", "###    ", "####   ",       # wedge
        "#####  ", "###### ", "#######", "       "],
}

def from_msb(row):
    """Leftmost dot in bit 7 -> leftmost dot in bit 0, 7 dots wide."""
    out = 0
    for col in range(7):
        if row & (0x80 >> col):
            out |= 1 << col
    return out

def from_art(lines):
    out = []
    for line in lines:
        v = 0
        for col, ch in enumerate(line[:7]):
            if ch == '#':
                v |= 1 << col
        out.append(v)
    return out

table = [[0] * 8 for _ in range(128)]
for code in range(32, 91):
    table[code] = [from_msb(r) for r in ascii_glyphs[code - 32]]
for ch, g in EXTRA.items():
    table[ord(ch)] = [from_msb(r) for r in g]
for code in range(97, 123):                 # lowercase shows as capitals
    table[code] = table[code - 32]
for code, art in PICTURES.items():
    table[code] = from_art(art)

print("/* Made by tools/mkfont.py: edit that, not this. */")
print("#ifndef A3FONT_H\n#define A3FONT_H\n")
print("static const unsigned char a3font[128 * 8] = {")
for code, g in enumerate(table):
    name = chr(code) if 32 < code < 127 and chr(code) not in "\\*/" else ""
    print("    " + ",".join("0x%02X" % v for v in g) + ",  /* %d %s */" % (code, name))
print("};\n\n#endif")
