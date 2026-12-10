# UNO for the Apple III

1 human player vs. 3 CPU opponents, full rules (Skip, Reverse, Draw Two,
Wild, Wild Draw Four with challenge): the same game logic as every other
port in this repo (`cards.c`, `game.c`, `ai.c` are shared verbatim), with
an Apple III video, keyboard and speaker layer underneath.

It ships as a disk image that the Apple III starts by itself, with no SOS,
in two sector orders (`uno-apple3.dsk` and `uno-apple3.po`, the same
disk), in releases from v1.0.18.

## Running it

Put the disk in the built-in drive (.D1) and turn the Apple III on, or
press Control-RESET. Nothing else is needed: no SOS, no other disk.

- **MAME:** `mame apple3 -skip_gameinfo -window -flop1 uno-apple3.dsk`.
  You need MAME's `apple3` ROM set; it isn't included here. 128K and 256K
  both work.
- **BMApple3:** copy the disk into the card's `disks` folder, put it in
  .D1 from the menu (F12) and start from it. `make run` does it in
  [BMApple3](https://github.com/jhonnaker1/bmapple3)'s host simulator, in
  a web page (`BMAPPLE3=` a checkout, `APPLE3ROMS=` MAME's `apple3.zip`).

Only tested in emulation so far.

## Controls

| Key | Action |
|---|---|
| ← → (or `,` `.`) | Move the hand cursor |
| `RETURN` or `SPACE` | Play the selected card, or confirm |
| `U` or ↑ | Draw a card |
| `1`-`9`, `0`, `A`-`J` | Play the card in that hand slot |

The hand shows twenty cards, four rows of six; with more it scrolls with
the cursor, `<` and `>` beside the count say there are more, and the slot
keys count from the first card shown. Keyboard only: the Apple III's
joystick ports are analog, and this port leaves them alone.

## How it works

A disk that starts by itself: no SOS, so no Apple software is on it. The
Apple III's ROM loads block 0, the boot block (`src/boot.s`), at A000h;
the boot block loads the program from block 1 on, at 2000h, with the
ROM's own block read routine (F479h), and starts it.

The program runs the machine itself (`src/a3hw.c`): 40 column colour
text, where each character has its own foreground and background colour,
and UNO's own character set. The Apple III has no character ROM: the
font lives in RAM, and a program loads its own through the screen holes
(SOS normally does). `tools/mkfont.py` makes it (`src/a3font.h`) from the
ADAM port's letters and UNO's pictures.

The game is the ADAM port's (`main.c`, `input.c`, and `ui.c` widened
from 32 columns to 40, its hand scrolling as every other port's does),
on the shared `cards.c`, `game.c` and `ai.c`.
The cards are tiles in their colours, `[R5]`; the text colours have no
red, so red cards are orange, and a wild card shows all four colours.
Keys pressed while the computer players think wait in a queue
(`a3hw.c`), and are dropped when the game asks you something.

Built with cc65 (`brew install cc65`), as the Commodore and Apple II
ports are, for no target in particular (`-t none`): `src/crt0.s` and
`src/uno.cfg` set the machine up.

    make        build/uno-apple3.dsk and build/uno-apple3.po: the game
    make run    the game in BMApple3's simulator, in a web page
    make m1     build/m1.dsk and build/m1.po: the milestone 1 test
    make m2     build/m2.dsk: a 25 card hand, to see the hand scroll
    make m3     build/m3.dsk: the sound test

`tools/mka3.py` writes the disk, as a `.dsk` (DOS 3.3 sector order, as
most Apple III disk images are) or a `.po` (blocks in order).

## How it was checked

### Milestone 1

`m1` shows the sum of the program it loaded (OK), the 16 colours, UNO's
own characters, the seconds counted in vertical blanks, and the code of
each key pressed, with a beep; and the joystick's buttons. Checked in
MAME (`apple3`, 128K and 256K) and in BMApple3's simulator, from the
`.dsk` and the `.po`, with the same results in both:

- Keys: arrows left 08h, right 15h, up 0Bh, down 0Ah; Return 0Dh,
  Escape 1Bh, space 20h, letters ASCII (capitals with ALPHA LOCK).
- Joystick button 1 reads in C060h, bit 7.
- The beep (`a3_tone(150, 200)`) is 965 Hz in both: some 1.5 MHz of
  6502 with the screen on.
- The text colours have no red: the nearest are orange (9) and
  magenta (3).

### Milestone 2

The game plays from start to finish. Checked with a bot in MAME that
reads the screen and plays (13 games, from the `.dsk` and the `.po`):
wins and losses, skip, reverse, draw two and four, UNO, the colour
picker, both outcomes of a challenge either way, the "doesn't match"
message, and the title again after each game. And in BMApple3's
simulator with random keys for some 17 minutes of play. `m2` scrolls a
25 card hand, with the arrows `<` and `>` when cards are off screen.

### Milestone 3

Sound, on the speaker (one bit at C030h, as on the Apple II): the ADAM
port's tunes, the Mac's, as MIDI notes and lengths (`a3sound.c`), each a
square wave from a timed loop (`a3_square` in `a3tone.s`). A chord is a
fast arpeggio. The pitch table was fitted to what `m3` measured, and the
same in MAME and BMApple3's simulator: A4 440 Hz (MAME 438), A5 881
(878), A2 110, C2 67, C7 2120 (2107); half a second lasts 0.50 s. The
game with sound: 8 games by the MAME bot and some 7 minutes of random
keys in BMApple3, all as before.

### Milestone 4

The slot keys were made to count from the first card shown, as in every
other port, and checked with a 25 card hand scrolled to its end: `1`
picked the card shown first, and `3` played the third. Control-RESET
mid-game starts UNO again. `make run` boots to the title in a web page,
and a key sent from the page starts a game.
