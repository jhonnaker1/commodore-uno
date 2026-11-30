# UNO for the TRS-80 Model 4

A /CMD program for the TRS-80 Model 4 (and the 4D and 4P) under LS-DOS 6,
in the Model 4's own 80x24 mode, written in C and built with SDCC
(`brew install sdcc`), as the MSX2 port is.

It shares `cards.c`/`game.c`/`ai.c` with every other port, and the
standard `cards.h`.

**Status: complete.** Played with sound in the BMTRS80 host simulator
(SDLTRS inside), as a Model 4 on Tandy's ROM under LS-DOS 6.3.1, and
started from a data disk in drive :1 on the Model 4 and the 4P. In the
releases from v1.0.14 as `uno-trs80m4.cmd` (the program) and
`uno-trs80m4.dsk` (a data disk with it on).

## Building

```sh
brew install sdcc
make          # build/UNO.CMD, the program
make disk     # build/uno-trs80m4.dsk, an LS-DOS data disk with UNO/CMD on it
make run      # the game in BMTRS80's simulator, in a web page
```

`make m1` builds the milestone 1 hardware test and `make m3` the sound
calibration (`M1.CMD`, `M3.CMD`).

`make run` needs a [BMTRS80](https://github.com/jhonnaker1/bmtrs80) checkout
(`BMTRS80=`), MAME's `trs80m3.zip` for Tandy's ROM (`TRS80ROMS=`), and
Tim Mann's `ld4-631.zip`, the LS-DOS 6.3.1 disk (`LSDOS=`; BMTRS80's
tests fetch it into `~/.cache/bmtrs80`). It sets up the simulator's card
in `build/run` with LS-DOS in drive :0 and the UNO disk in drive :1, opens
http://127.0.0.1:8070/ (`PORT=`), and `tools/autostart.py` types the date,
ENTER for the time, and `UNO`, so the game comes up by itself in about
half a minute. Ctrl+C stops it.

## Running it

Two ways, both under LS-DOS 6 (6.3.1 is free from
[Tim Mann's site](https://tim-mann.org/misosys.html), `ld4-631.zip`):

- **The data disk**, `uno-trs80m4.dsk`: a 40 track, single sided, double
  density disk in the JV3 format, which SDLTRS, xtrs, trs80gp and the
  HxC and Gotek floppy emulators read. Put it in drive :1 with LS-DOS in
  drive :0, and type `UNO` at the `LS-DOS Ready` prompt. It isn't a
  system disk; started from drive :0 it just says so.
- **The program**, `uno-trs80m4.cmd`: copy it onto any LS-DOS disk as
  `UNO/CMD` (most emulators can import a host file) and type `UNO`.

## Playing

Every card is a reverse-video tile with its suit's name on top and its
value in the middle; your hand is two rows of ten, the chosen card raised
with its key underneath. The arrow keys (or `,` and `.`) move along the
hand, ENTER or the space bar plays the card, and U or the up arrow draws;
`1`-`9`, `0` and `A`-`J` play the card in that slot directly (the slots
count from the first card shown, so past twenty, when the hand has
scrolled, `1` is still the leftmost card on screen). In the
colour picker and at a challenge, left and right choose and ENTER picks.
BREAK goes back to LS-DOS.

## How it works

- **The program.** `src/crt0.s` starts it at 0x3000, where LS-DOS loads
  user programs, with its own stack, and leaves by LS-DOS's @EXIT service
  call. `tools/mkcmd.py` turns SDCC's Intel hex into the /CMD load module
  format: a comment record, blocks of code (type 01), and a transfer record
  (type 02) with the entry address.
- **The data disk.** `tools/mkdsk.py` writes the disk LS-DOS 6.3.1's
  FORMAT makes (`FORMAT :1 (NAME="UNO",DDEN,CYL=40,SIDES=1,ABS,Q=N)`),
  checked byte for byte against one FORMAT made in the simulator: the
  same sector interleave, the directory on cylinder 20 with its GAT, hash
  table and entries, and FORMAT's 6D B6 fill. Then it adds UNO/CMD from
  cylinder 1 on, in one extent. The two things only LS-DOS could settle:
  a file's ending record number counts a part-filled last sector (one
  short, and LS-DOS says "Record number out of range"), and the
  filename's hash byte is the eleven characters XORed in, rotating left
  after each. The boot sector's few instructions are the script's own.
  The disk's date is fixed, so the image is the same every build.
- **The game loop** is the Lisa port's (`main.c`), so the screen is drawn
  into a buffer and `wait_vsync()`, once a clock tick, copies the rows
  that changed to the screen and scans the keyboard into a queue.
  `decide_challenge()` is its own function, as in the MSX2 port, because
  inlining it makes SDCC 4.6 fail with "Unbalanced stack".
- **The machine taken over.** Interrupts are off while it runs, so LS-DOS's
  own interrupt routines can't change the screen mode under it, and
  everything is read and written directly:
  - `OUT 84h` sets the mode: bit 7 the video page, bit 3 reverse video
    (characters 128-255 become 0-127 reversed; without it 128-191 are the
    2x3 block graphics), bit 2 the 80x24 screen, bits 1-0 the memory map.
    Map 2 shows the keyboard at F400h and the screen at F800h; map 3, all
    RAM, is how LS-DOS runs, and it is put back after each access.
  - Timing: the clock tick (60 a second at 4 MHz) still latches with
    interrupts off; `IN E0h` bit 2 low says one is waiting and `IN ECh`
    acknowledges it.
  - The speaker is `OUT 90h` bit 0.

## How it sounds

The Model 4's speaker is one bit (`OUT 90h`), so each effect is a square
wave from `src/tone.s`, which times itself by counting T-states: a half
wave is `26 * delay + 65` of them, and with interrupts off nothing steals
cycles from the loop. `src/m4sound.c` has a table of half waves for MIDI
notes 36-96 at the Model 4's 4.05504 MHz, and plays the Mac port's tunes
with it. The sound can't run in the background with interrupts off, so an
effect plays and then the game goes on, as on the PET and the Spectrum.

`make m3` builds `M3.CMD`, which plays A4, A5, E2 and C7 for half a second
each for measuring. Recorded from the simulator (`BMTRS80_SIM_WAV`), they
come out 4-8% flat and as much longer, the error varying from note to
note; and short sounds after a silence are stretched further, the same
40 ms note measuring anywhere from about 490 to 630 Hz while at 500 ms it
measures 964 Hz (it should be 1047). The code is the same in every case,
so this is the emulator's sound path, not the program; the tone loop's
timing is the Z80's own, as on a real Model 4 (assuming no wait states,
which hasn't been checked on hardware).
