#!/usr/bin/env python3
"""Makes a bootable ADAM disk or data pack from the boot block and the
program, both Intel hex files from SDCC:

    python3 tools/mkadam.py build/boot.ihx build/uno.ihx build/uno.dsk
    python3 tools/mkadam.py build/boot.ihx build/uno.ihx build/uno.ddp

Block 0 is the boot block (EOS loads it at C800h and runs it); blocks 1
on are the program, from 0100h, which the boot block loads. This script
writes into the boot block how many there are, and into the program's
header (crt0.s) its length and the sum of its bytes.

The images are the ones ADAM emulators and FujiNet use:
- .ddp, a data pack: 256 blocks of 1K, one after another.
- .dsk, a 5.25" disk: 160 blocks of 1K, each two 512 byte sectors laid
  out 5:1 on the track, so a block's second half is 2.5K on from its
  first, or 1.5K back for the third and fourth blocks of each four."""
import sys

PROGRAM = 0x0100
BOOT = 0xC800


def load_ihx(path):
    mem = {}
    for line in open(path):
        line = line.strip()
        if not line.startswith(":"):
            continue
        b = bytes.fromhex(line[1:])
        n, addr, kind = b[0], b[1] << 8 | b[2], b[3]
        if kind == 0:
            for i in range(n):
                mem[addr + i] = b[4 + i]
    return mem


def image(mem, base):
    assert min(mem) == base, "%s starts at %04x, not %04x" % (
        "image", min(mem), base)
    end = max(mem) + 1
    return bytearray(mem.get(a, 0) for a in range(base, end))


def main():
    boot = image(load_ihx(sys.argv[1]), BOOT)
    prog = image(load_ihx(sys.argv[2]), PROGRAM)
    out = sys.argv[3]

    assert len(boot) <= 1024, "the boot block is over 1K"
    assert prog[0] == 0xC3, "the program doesn't start with crt0's jp"
    nblocks = (len(prog) + 1023) // 1024
    assert PROGRAM + nblocks * 1024 <= BOOT, "the program runs into C800h"
    boot[2] = nblocks
    prog[3:5] = len(prog).to_bytes(2, "little")
    prog[5:7] = (sum(prog) & 0xFFFF).to_bytes(2, "little")

    blocks = [bytes(boot) + bytes(1024 - len(boot))]
    for k in range(nblocks):
        chunk = bytes(prog[k * 1024:(k + 1) * 1024])
        blocks.append(chunk + bytes(1024 - len(chunk)))

    if out.endswith(".ddp"):
        data = bytearray(256 * 1024)
        for b, blk in enumerate(blocks):
            data[b * 1024:(b + 1) * 1024] = blk
    elif out.endswith(".dsk"):
        data = bytearray(160 * 1024)
        for b, blk in enumerate(blocks):
            lo = b * 1024
            hi = lo + 2560 if b % 4 < 2 else lo - 1536
            data[lo:lo + 512] = blk[:512]
            data[hi:hi + 512] = blk[512:]
    else:
        sys.exit("mkadam: the output must be a .dsk or a .ddp")
    open(out, "wb").write(bytes(data))


main()
