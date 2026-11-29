#!/usr/bin/env python3
"""Turns SDCC's Intel hex output into a TRS-80 /CMD file:

    python3 tools/mkcmd.py build/uno.ihx build/UNO.CMD [entry]

A /CMD file (the load module format of TRSDOS, LDOS and LS-DOS) is a run
of records, each a type byte and a length byte: type 01 is a block of
code (a load address, little endian, then the bytes; the length byte
counts the address too), type 05 a comment naming the program, and
type 02 the transfer record (length 2, then the entry address) that
ends the file. The entry defaults to the lowest address loaded."""
import sys

src, out = sys.argv[1], sys.argv[2]
mem = {}
for line in open(src):
    line = line.strip()
    if not line.startswith(":"):
        continue
    raw = bytes.fromhex(line[1:])
    n, addr, typ = raw[0], (raw[1] << 8) | raw[2], raw[3]
    if typ == 0:
        for i in range(n):
            mem[addr + i] = raw[4 + i]
    elif typ == 1:
        break
if not mem:
    sys.exit("mkcmd: no data in " + src)
entry = int(sys.argv[3], 0) if len(sys.argv) > 3 else min(mem)

name = b"UNO"
cmd = bytearray([0x05, len(name)]) + name
# contiguous runs, in blocks of at most 252 bytes (the length byte counts
# the two address bytes as well)
addrs = sorted(mem)
i = 0
while i < len(addrs):
    start = addrs[i]
    block = bytearray()
    while i < len(addrs) and addrs[i] == start + len(block) and len(block) < 252:
        block.append(mem[addrs[i]])
        i += 1
    cmd += bytes([0x01, len(block) + 2, start & 0xFF, start >> 8]) + block
cmd += bytes([0x02, 0x02, entry & 0xFF, entry >> 8])
open(out, "wb").write(cmd)
