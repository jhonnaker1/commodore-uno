#!/usr/bin/env python3
"""Makes an LS-DOS 6 data disk holding one program:

    python3 tools/mkdsk.py build/UNO.CMD build/uno-trs80m4.dsk

The disk is what LS-DOS 6.3.1's FORMAT makes of a 40 track, single
sided, double density 5.25" disk (FORMAT :1 (NAME="UNO",DDEN,CYL=40,
SIDES=1,ABS,Q=N), checked byte for byte against one made in the
emulator), with the program then copied onto it. It is a data disk: it
goes in drive :1 beside an LS-DOS system disk, and UNO starts with
`UNO` at the LS-DOS Ready prompt. The image is a JV3 file, the format
SDLTRS, xtrs, trs80gp and the HxC and Gotek floppy emulators read.

The layout, as FORMAT writes it:
- 40 cylinders of 18 sectors of 256 bytes, in three granules of six
  sectors; sectors are laid out 2:1 interleaved, each track starting a
  little further round than the last.
- Cylinder 0, granule 0: the boot sector (sectors 0 and 1), which on a
  data disk only says so, and the rest of BOOT/SYS. Byte 2 of the boot
  sector is the directory's cylinder.
- Cylinder 20, the whole of it, is the directory, its sectors written
  with the deleted data mark as LS-DOS's are: sector 0 the GAT (a byte
  per cylinder, a bit per granule in use; then the lock out table, the
  disk's name, date and type), sector 1 the HIT (a hash byte for each
  directory entry), sectors 2-17 the entries, eight of 32 bytes each.
- Unused sectors hold FORMAT's 6D B6 test pattern.

The boot sector's code is this script's own (FORMAT's says "Cannot boot,
DATA DISK!" the same way): it is loaded at 4300h, puts its message on
the Model 4's 80 column screen and the Model III's 64 column one, and
stops. The dates are fixed, so the image is the same every time."""
import sys

CYLS, SECS, GRAN_SECS, GRANS = 40, 18, 6, 3
DIR_CYL = 20
NAME = b"UNO     "
DATE = b"11/29/87"     # LS-DOS 6.3.1 keeps dates from 1980 to 2011
BLANK_PW = b"\x96\x42"  # the hash of a blank password
MASTER_PW = b"\xe0\x42"  # FORMAT's default master password, PASSWORD
FILL = bytes([0x6D, 0xB6]) * 128


def name_hash(name11):
    h = 0
    for c in name11:
        h ^= c
        h = ((h << 1) | (h >> 7)) & 0xFF
    return h or 1


def boot_sector():
    msg = b"UNO data disk: start LS-DOS from drive :0"
    org = 0x4300
    code = bytearray(b"\x00\xFE" + bytes([DIR_CYL]) + b"\xF3")  # nop/cp 14h/di
    msg_at = org + 4 + 2 * 11 + 3
    for dest in (0xF800 + 11 * 80 + (80 - len(msg)) // 2,   # Model 4, 80x24
                 0x3C00 + 8 * 64 + (64 - len(msg)) // 2):   # Model III, 64x16
        code += bytes([0x21, msg_at & 0xFF, msg_at >> 8,     # ld hl,msg
                       0x11, dest & 0xFF, dest >> 8,         # ld de,dest
                       0x01, len(msg), 0,                    # ld bc,len
                       0xED, 0xB0])                          # ldir
    here = org + len(code)
    code += bytes([0xC3, here & 0xFF, here >> 8])            # jp $
    assert org + len(code) == msg_at
    code += msg
    return bytes(code) + bytes(256 - len(code))


def gat(used):
    """USED: a set of (cylinder, granule)."""
    g = bytearray(b"\xFF" * 256)
    for c in range(CYLS):
        b = 0xFF & ~((1 << GRANS) - 1)
        for n in range(GRANS):
            if (c, n) in used:
                b |= 1 << n
        g[c] = b
        g[0x60 + c] = 0xFF & ~((1 << GRANS) - 1)   # nothing locked out
    g[0xCB] = 0x63              # LS-DOS 6.3
    g[0xCC] = CYLS - 35
    g[0xCD] = 0x80 | 0x40 | 0x08 | (GRANS - 1)  # data disk, as FORMAT sets it
    g[0xCE:0xD0] = MASTER_PW
    g[0xD0:0xD8] = NAME
    g[0xD8:0xE0] = DATE
    g[0xE0:0x100] = bytes(0x15) + bytes.fromhex("0336333144420027114514")
    return g


def dir_entry(attr, name11, pw_update, pw_access, size_or_ern, extents):
    e = bytearray(32)
    e[0] = attr
    e[5:16] = name11
    e[16:18] = pw_update
    e[18:20] = pw_access
    e[20:22] = size_or_ern
    e[22:32] = b"\xFF" * 10
    for i, x in enumerate(extents):
        e[22 + 2 * i:24 + 2 * i] = x
    return e


def main():
    prog, out = sys.argv[1], sys.argv[2]
    data = open(prog, "rb").read()
    fname = b"UNO     CMD"

    secs = {}  # (cylinder, sector) -> bytes
    boot = boot_sector()
    secs[(0, 0)] = secs[(0, 1)] = boot
    secs[(0, 2)] = b"\x63" + bytes(31) + b"\x0d" + bytes(223)
    secs[(0, 3)] = bytes(gat({(0, 0)} | {(DIR_CYL, n) for n in range(GRANS)}))

    # The program from cylinder 1 on, in whole granules.
    nsec = (len(data) + 255) // 256
    ngran = (nsec + GRAN_SECS - 1) // GRAN_SECS
    assert ngran <= 32, "one extent holds at most 32 granules"
    used = {(0, 0)} | {(DIR_CYL, n) for n in range(GRANS)}
    first = 1 * GRANS
    for k in range(ngran):
        used.add(divmod(first + k, GRANS))
    for k in range(nsec):
        c, s = divmod(first * GRAN_SECS + k, SECS)
        chunk = data[k * 256:(k + 1) * 256]
        secs[(c, s)] = chunk + FILL[len(chunk):]

    secs[(DIR_CYL, 0)] = bytes(gat(used))
    entries = {
        0x00: dir_entry(0x5E, b"BOOT    SYS", b"\xf4\x71", b"\x00\x00",
                        b"\x05\x00", [b"\x00\x00"]),
        0x01: dir_entry(0x5D, b"DIR     SYS", b"\xf4\x71", BLANK_PW,
                        b"\x12\x00", [bytes([DIR_CYL, GRANS - 1])]),
        0x02: dir_entry(0x10, fname, BLANK_PW, BLANK_PW,
                        # the ending record number counts a part filled
                        # last sector, whose length is the EOF byte
                        bytes([nsec & 0xFF, nsec >> 8]),
                        [bytes([1, ngran - 1])]),
    }
    entries[0x00][3] = 0
    entries[0x01][26:32] = bytes(6)   # as FORMAT leaves DIR/SYS's
    entries[0x02][3] = len(data) % 256
    hit = bytearray(256)
    dirsecs = {s: bytearray(256) for s in range(2, SECS)}
    for dec, e in entries.items():
        hit[dec] = name_hash(e[5:16])
        dirsecs[2 + (dec & 0x1F)][(dec >> 5) * 32:(dec >> 5) * 32 + 32] = e
    secs[(DIR_CYL, 1)] = bytes(hit)
    for s, b in dirsecs.items():
        secs[(DIR_CYL, s)] = bytes(b)

    # JV3: 2901 three-byte sector headers (cylinder, sector, flags:
    # 80h double density, 20h the deleted data mark), FF FF FF for the
    # unused ones, a write protect byte (FFh: writable), then the sectors
    # in header order.
    starts = [0, 5, 1, 6, 2, 7, 3, 8, 4]
    hdr = bytearray()
    body = bytearray()
    for c in range(CYLS):
        st = starts[c % 9]
        for i in range(9):
            k = (st + i) % 9
            for s in (k, k + 9):
                hdr += bytes([c, s, 0xA0 if c == DIR_CYL else 0x80])
                body += secs.get((c, s), FILL)
    hdr += b"\xFF" * (2901 * 3 - len(hdr))
    open(out, "wb").write(bytes(hdr) + b"\xFF" + bytes(body))


main()
