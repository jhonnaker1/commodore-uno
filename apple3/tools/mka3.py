#!/usr/bin/env python3
"""Make a bootable Apple III disk: the boot block and the program.

    mka3.py boot.bin prog.bin out.dsk|out.po

Block 0 is the boot block, which the ROM loads at A000h; the program
follows from block 1, loaded at 2000h. This fills in the boot block's
block count and the program header's size and sum (see src/crt0.s).
A .po holds the 280 blocks in order; a .dsk holds them in DOS 3.3's
sector order, as most Apple III disk images are.
"""
import sys

boot = bytearray(open(sys.argv[1], "rb").read())
prog = bytearray(open(sys.argv[2], "rb").read())
out = sys.argv[3]

assert len(boot) == 512, len(boot)
assert prog[0] == 0x4C, "the program must start with its header's jmp"
size = len(prog)
nblocks = (size + 511) // 512
assert 1 + nblocks <= 280 and size <= 0x8000, size
prog[3:5] = size.to_bytes(2, "little")
prog[5:7] = (sum(prog[7:]) & 0xFFFF).to_bytes(2, "little")
boot[3] = nblocks

blocks = bytearray(280 * 512)
blocks[0:512] = boot
blocks[512:512 + size] = prog

if out.endswith(".po"):
    image = blocks
else:
    # ProDOS block b, half h, is DOS logical sector DOS_SECTOR[b % 8][h]
    # of track b // 8.
    DOS_SECTOR = [(0, 14), (13, 12), (11, 10), (9, 8),
                  (7, 6), (5, 4), (3, 2), (1, 15)]
    image = bytearray(len(blocks))
    for b in range(280):
        t = b // 8
        for h in range(2):
            s = DOS_SECTOR[b % 8][h]
            src = b * 512 + h * 256
            dst = (t * 16 + s) * 256
            image[dst:dst + 256] = blocks[src:src + 256]
open(out, "wb").write(image)
print("%s: %d bytes, %d blocks" % (out, size, nblocks))
