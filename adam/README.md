# UNO for the Coleco ADAM

1 human player vs. 3 CPU opponents, full rules (Skip, Reverse, Draw Two,
Wild, Wild Draw Four with challenge): the same game logic as every other
port in this repo (`cards.c`, `game.c`, `ai.c` are shared verbatim), with
an ADAM video, keyboard and joystick layer underneath.

It ships as a disk image (`uno-adam.dsk`) and a data pack
(`uno-adam.ddp`) that the ADAM starts by itself, in releases from v1.0.15.

## Running it

Put `uno-adam.dsk` in disk drive 1, or `uno-adam.ddp` in data drive 1,
and turn the ADAM on or pull computer reset: EOS starts from whichever
drive has something in it. Neither needs anything else on it.

- **MAME:** `mame adam -flop1 uno-adam.dsk`, or `mame adam -cass1
  uno-adam.ddp`. From the disk the title is up in 7 seconds; from the
  data pack, 42, as MAME runs the data drive's own firmware. You need
  MAME's `adam` ROM set; it isn't included here.
- **BMAdam:** copy them into the card's `disks` or `datapacks` folder and
  start one from the menu (F12), or click it in the web UI.
  `make run` does it in [BMAdam](https://github.com/jhonnaker1/bmadam)'s
  host simulator, in a web page.

The `.dsk` is the 160K image ADAM emulators and FujiNet keep (each 1K
block two 512-byte sectors, 5:1 interleaved); the `.ddp` is a 256K data
pack image. Only tested in emulation so far.

## Controls

| Key | Action |
|---|---|
| ← → (or `,` `.`) | Move the hand cursor |
| `RETURN` or `SPACE` | Play the selected card, or confirm |
| `U` or ↑ | Draw a card |
| `1`-`9`, `0`, `A`-`J` | Play the card in that hand slot |

A joystick in hand controller 1 works too: left and right move, up
draws, and the left fire button plays or confirms.

## The screen

32x24 text in the TMS9928A's Graphics I mode, laid out as the TI-99/4A
port's (the same video chip): the cards are solid colour tiles, `[R5]`
for a red 5, and the one under the cursor is white. Graphics I has no
per-cell colour, only a colour pair for each group of eight character
codes, so each card colour has its own copy of the 23 glyphs a card face
needs, and a card is drawn from its colour's copy (see
[`src/adamhw.c`](src/adamhw.c)). The hand shows twenty cards, four rows
of six; with more, it scrolls with the cursor, and `<` and `>` say there
are more. The window stays put while the cursor is inside it, and the
slot keys count from the first card shown.

Drawing goes into a copy of the screen in RAM, and the rows changed are
sent to the VDP at the start of each vertical blank, when it takes bytes
as fast as the Z80 can send them; while it draws the picture it needs
them slower than a tight loop sends them.

The ADAM is a Z80 with the TI-99/4A's video and sound chips (the
TMS9928A and the SN76489), so this port is built like the MSX2 and
TRS-80 Model 4 ports (SDCC, our own start-up code), with the TRS-80
port's game loop.

## Sound

The SN76489: three square wave voices and a noise voice. The effects are
the Mac port's tunes, as the TRS-80 Model 4 plays them, and with three
voices the UNO call and the win end on a chord, as on the TI-99/4A (the
same chip). Notes last whole frames, so a note is up to 8 ms off its
length; each fades a little as it plays.

The chip's 10-bit divider reaches down to about 110 Hz (A2), so a lower
note is played an octave up; only the "doesn't match" buzz has any.

## Building

```sh
make         # build/uno-adam.dsk and build/uno-adam.ddp, the game
make run     # the game in BMAdam's simulator, in a web page
make m1      # build/m1.dsk and build/m1.ddp, the milestone 1 test
make m2      # build/m2.dsk, a 25-card hand, to see the hand scroll
make m3      # build/m3.dsk, the sound test
```

Needs SDCC (`brew install sdcc`) and Python 3. `make run` also needs a
[BMAdam](https://github.com/jhonnaker1/bmadam) checkout and MAME's
`adam.zip` for the ADAM's ROMs: `make run BMADAM=/path/to/BMAdam
ADAMROMS=/path/to/adam.zip` (the defaults are `~/claude-code/BMAdam` and
`~/mame0281-arm64/roms/adam.zip`). It opens the page with `open`; set
`OPEN=` to another command, or `OPEN=true` to open it yourself, at
`http://127.0.0.1:8064/` (`PORT=` changes the port).

## How it starts

The ADAM starts itself from a disk or data pack: at power on (or
computer reset) EOS, its operating system, finds the first drive with
media in it, loads that medium's block 0 at C800h and runs it. EOS
leaves the number of the device it started from at FD6Fh (4 for disk
drive 1, 8 for data drive 1).

Block 0 is [`src/boot.s`](src/boot.s). It reads the program's blocks
from that same device with EOS's READ BLOCK (FCF3h: A the device, BCDE
the block number, HL where to put it; Z set when it worked), puts them
at 0100h, and jumps there. EOS keeps the top of memory, from D390h up;
the program has everything below it, and its stack starts at D390h.

[`tools/mkadam.py`](tools/mkadam.py) writes the images:

- `.ddp`, a data pack: 256 blocks of 1K, one after another;
- `.dsk`, a 5.25" disk: 160 blocks of 1K, each block two 512-byte
  sectors laid out 5:1 on the track, as ADAM emulators and FujiNet keep
  them.

It also writes the program's length and the sum of its bytes into the
program's header (in [`src/crt0.s`](src/crt0.s)), so the program can
check that every block loaded (the milestone 1 test does). The test
program is three blocks long, so both ways a block's two halves are
placed on the disk get used; the game is eleven.

## Hardware, as milestone 1 found it

Tested in MAME (`adam`), which runs the ADAM's real AdamNet firmware, and
in BMAdam's simulator (adamcore), from a disk and from a data pack in
each:

- **Loading:** every block loads whole, from disk (device 04) and from
  data pack (device 08).
- **Video:** the TMS9928A at ports BEh/BFh. The program polls the VDP's
  frame flag for 60 Hz timing and keeps the VDP's interrupt (the Z80's
  NMI) off. Graphics I with our own font, and colour groups for solid
  red, yellow, green and blue tiles.
- **Keyboard:** through EOS, since the keyboard is an AdamNet device and
  not a port. START READ KEYBOARD (FCA8h) asks for a key and END READ
  KEYBOARD (FC4Bh) polls for it, so nothing waits. The codes are the same
  in both emulators:

  | Key | Code |
  |---|---|
  | ↑ → ↓ ← | A0 A1 A2 A3 |
  | RETURN | 0D |
  | ESCAPE/WP | 1B |
  | Space | 20 |
  | Smart Key I | 81 |
  | Letters and digits | ASCII (`a` is 61) |

- **Hand controller 1:** port FCh after a write to C0h, active low: bit 0
  up, 1 right, 2 down, 3 left, 6 fire. Bit 7 reads 0 in MAME and 1 in
  BMAdam, so the game ignores it.
- **Sound:** the SN76489 at port FFh, divider 111861/Hz. Milestone 3's
  test measures the same in both emulators' recordings: A4 440 Hz, A5
  880, A2 110, C7 2110 (the nearest divider to 2093), a C major chord
  524/658/784, and a 500 ms note 503 ms long.

None of this has been tried on a real ADAM.
