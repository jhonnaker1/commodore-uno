# UNO for Vintage Computers

UNO across a lineup of vintage machines spanning six CPU families — 6502,
Z80, 6809, 68000, TMS9900 and x86: 1 human player vs. 3 CPU opponents, full rules
(Skip, Reverse, Draw Two, Wild, Wild Draw Four
with challenge). Most of the 6502-based ports are written in C against the
[cc65](https://cc65.github.io/) toolchain and tested in
[VICE](https://vice-emu.sourceforge.io/) (Commodore),
[Atari800](https://atari800.github.io/) (Atari), and
[MAME](https://www.mamedev.org/) (Apple II). The Amiga port is a
completely different CPU architecture (68000, not 6502), built with
[bebbo's amiga-gcc](https://github.com/AmigaPorts/m68k-amigaos-gcc) and
tested in [FS-UAE](https://fs-uae.net/). The Atari ST/STE port is 68000 as
well but a different target entirely (GEMDOS/TOS, not AmigaOS), built with
[vbcc](http://www.compilers.de/vbcc.html) and tested in
[Hatari](https://hatari.tuxfamily.org/). The classic Macintosh is the third
68000 port, and like the two C64 OS ports a windowed application, here a
real Toolbox app with menus and the mouse, built with
[Retro68](https://github.com/autc04/Retro68) and tested in MAME's `macplus`
and QEMU's `q800`. The Apple Lisa is the fourth, and the opposite kind: a
bare-metal boot floppy that takes over the machine like the 8-bit ports,
built with the same Retro68 gcc and tested in the
[BMLisa](https://github.com/jhonnaker1/bmlisa) host simulator (IDLE). The NeXT
is 68k too, a 68030 or 68040, and like the Mac a real application of its OS,
NeXTSTEP 3.3, drawn with Display PostScript; it is the one port built inside
the machine itself, with NeXTSTEP's own compiler, tested in the
[BMNeXT](https://github.com/jhonnaker1/bmnext) host simulator (Previous). The ZX Spectrum port is a
different CPU family again (Z80, not 6502), built with
[z88dk](https://github.com/z88dk/z88dk) and tested in MAME's `spectrum`
driver. The Tandy CoCo 3 is a Motorola 6809, built with
[CMOC](https://github.com/stahta01/cmoc) and tested in
[XRoar](https://www.6809.org.uk/xroar/). The TI-99/4A port is a fifth CPU
family — TI's own 16-bit TMS9900 —
built with gcc 4.4 carrying
[mburkley's TMS9900 patches](https://github.com/mburkley/tms9900-gcc) plus
[Tursi's libti99](https://github.com/tursilion/libti99), and tested in MAME's
`ti99_4a` driver. The MSX2 port is Z80 again but a different toolchain and a
much more capable video chip, built with [SDCC](https://sdcc.sourceforge.net/)
and tested in [openMSX](https://openmsx.org/). The TRS-80 Model 4 is Z80
as well, with SDCC again, a program for LS-DOS 6 that takes over the
machine's own 80x24 mode, tested in the
[BMTRS80](https://github.com/jhonnaker1/bmtrs80) host simulator (SDLTRS). The Coleco ADAM
is Z80 with SDCC once more, a program the ADAM starts from its own disk or
data pack, tested in MAME's `adam` and the
[BMAdam](https://github.com/jhonnaker1/bmadam) host simulator (adamcore). The Apple III
is 6502 again, with cc65 but no target of its own: a disk the Apple III
starts by itself, with no SOS, tested in MAME's `apple3` and the
[BMApple3](https://github.com/jhonnaker1/bmapple3) host simulator (MAME's
Apple /// driver on GSSquared's 6502). The MS-DOS port is a sixth
CPU family — Intel x86, the 8088 in real mode — built with
[Open Watcom](https://open-watcom.github.io/) and tested in
[DOSBox-X](https://dosbox-x.com/) and [86Box](https://86box.net/). The
MEGA65 is 6502-family, but cc65 has no target for it: the C64-mode build
borrows the `c64` target and unlocks the VIC-IV at runtime, while the
native-mode 80-column build — which cannot pretend to be a C64 at all —
uses [llvm-mos](https://llvm-mos.org/) instead. Both are tested in
[Xemu](https://github.com/lgblgblgb/xemu).

Each platform is its own self-contained subdirectory sharing the same card
game logic — `cards.c`, `game.c` and `ai.c` are byte-identical across all
twenty-five C ports (the C64 OS assembly port shares no source; its C sibling does) —
with a platform-specific video, sound, and input layer underneath, since the
hardware capabilities vary wildly across this lineup. Their
headers are shared too, apart from what the 68000's alignment rules force:
all four 68000 ports add a pad member to `Card` in `cards.h` so it can never be
copied by a `move.w` at an odd address (the NeXT's 68030 and 68040 don't trap on
that, so it keeps the standard header), and the Atari ST goes further,
reordering `GameState` in `game.h` to keep every Card-holding member at the
front. The byte-addressable CPUs neither need that padding nor can afford it
— it would double `GameState` — so those two headers are the only ones that
differ anywhere in the repo. See the Atari ST/STE entry under Notes.

**Prebuilt binaries** for every platform are attached to the
[latest release (v1.0.19)](https://github.com/jhonnaker1/commodore-uno/releases/tag/v1.0.19)
— grab the one for your machine and run it in the matching emulator (per-file
instructions are in the release notes). To build from source instead, see
[Building](#building) below.

| Directory | Machine | Status |
|---|---|---|
| [`c64/`](c64) | Commodore 64 | Complete — custom charset, hardware sprites, SID sound (filter/ring-mod), full card animations |
| [`c128/`](c128) | Commodore 128 (40-column, or 80-column VDC) | Complete — the primary build reuses the C64's VIC-IIe path (keyboard input is scanned directly off CIA1 rather than via the KERNAL buffer); `make run-vdc` builds an alternate 80-column version driving the 8563/8568 VDC chip instead |
| [`plus4/`](plus4) | Commodore Plus/4 | Complete — TED video/sound, stock font |
| [`pet/`](pet) | Commodore PET 4032 (40-column, or 80-column 8032) | Complete — monochrome text UI, single-voice VIA beeper, keyboard only (no joystick port); `make run-8032` builds an alternate 80-column version for the PET 8032 (same hardware family, just double the columns) |
| [`vic20/`](vic20) | Commodore VIC-20 (+memory expansion) | Complete — redirects the VIC's video matrix back to $1E00 to dodge a real rendering bug at the KERNAL's relocated $1000, color-coded suits (letter + color, since the VIC-20 has real per-cell color after all) |
| [`atari/`](atari) | Atari 800XL (stock, or with a VBXE video board) | Complete — the standard build uses ANTIC text mode (no per-cell color, so cards use color letters + reverse-video selection like the VIC-20/PET), 4-channel POKEY sound; `make all-vbxe` builds an alternate version for an 800XL fitted with a [VBXE](https://vbxe.atari.org/) video board, using its real char+attribute 80-column text mode for solid per-suit colored card tiles plus toss/deal animations, a blinking cursor, and a win flourish — at C64-port feature parity. A third build, `make all-vbxe-bmp`, drives the same board's **320x192 8bpp chunky bitmap** mode instead for pixel-art card faces, like the ST/Amiga/X16 bitmap builds (see [`atari/`](atari)) |
| [`apple/`](apple) | Apple IIe (enhanced) | Complete — 40x24 text mode (no per-cell color, reverse-video selection like the VIC-20/PET/Atari), **1-bit speaker** sound: the Mac port's tunes from a cycle-counted square-wave loop in assembly, chords as arpeggios (releases up to v1.0.19 were silent: cc65 drops a C read of the `$C030` switch whose value goes nowhere); ships as a ProDOS `.SYSTEM` file, see [`apple/`](apple) for how to get it onto a bootable disk image |
| [`amiga/`](amiga) | Commodore Amiga (68000, Kickstart 2.0+) | Complete — a custom Intuition screen with a real 8-color palette (not the default Workbench screen's washed-out few shades) drawn through console.device with ANSI escape codes, 4-channel Paula sound with a generated sine-wave tone and volume envelope, keyboard input via IDCMP_VANILLAKEY (comma/period/'U' for movement instead of cursor keys — see Controls). Also ships a separate **bitmap-graphics** build (`make bmp`) that renders the whole game as pixel-art cards in a 320×256 16-colour screen, with the card bodies drawn as blitter `RectFill`s and text via the topaz ROM font — the same look as the Atari ST and X16/VBXE bitmap builds (see [`amiga/`](amiga)) |
| [`cbm510/`](cbm510) | Commodore CBM-II (510/P500) | Complete — the one CBM-II model with a real VIC-II and SID (same chips as the C64, reached through cc65's `pokebsys()`/`peekbsys()` since they live in a separate bank-switched "system bank" plain pointers can't reach), full-color card borders and SID sound effects, same box-drawing charset as the C64/C128 (stock PETSCII, no custom chargen needed) |
| [`c64os/`](c64os) | Commodore 64, running [C64 OS](https://c64os.com/) | In progress — a real windowed C64 OS application (not a shortcut to the bare-metal `c64/` port), written in 6502 assembly against C64 OS's own TMP-syntax KERNAL, hand-assembled with the cross-platform TMPx assembler since it's a closed-source commercial OS with its own SDK, no C toolchain |
| [`c64os-llvm/`](c64os-llvm) | Commodore 64, running [C64 OS](https://c64os.com/) | Complete — the same kind of windowed C64 OS application, but in **C**: built by [llvm-mos](https://llvm-mos.org/) with the shared, byte-identical `cards.c`/`game.c`/`ai.c` instead of a hand port to assembly, plus the C64 port's SID sound effects. A small assembly shim supplies C64 OS's application header, layer and KERNAL link table, and moves C's zero-page registers out of C64 OS's way — its interrupt handler owns the usual `$02`–`$21` (see [`c64os-llvm/`](c64os-llvm)) |
| [`zxspectrum/`](zxspectrum) | Sinclair ZX Spectrum 48K | Complete — Z80 (not 6502) via z88dk; 32x24 text over a bitmap with per-8x8-cell ink/paper color (the classic "attribute clash"), cards shown as bracketed color-letter labels like the VIC-20/PET/Atari ports, `O`/`P`/`Q` "keys as joystick" scheme since a real Spectrum has no cursor keys, 1-bit beeper sound |
| [`coco/`](coco) | Tandy Color Computer 3 | Complete — a fourth CPU family (Motorola 6809), built with [CMOC](https://github.com/stahta01/cmoc) and tested in [XRoar](https://www.6809.org.uk/xroar/); ships as a Disk Basic machine-language file that `LOADM`/`EXEC`s, so no disk image is needed. Keyboard-only, scanned straight off the keyboard matrix. The CoCo 3's GIME actually *does* have true per-character colour via Super Extended Color Basic's `attr()`, unlike the PET/VIC-20/Atari/Spectrum ports — but the cards keep those ports' bracketed `[label:COLORLETTER+VALUE]` convention for consistency, with `attr()` used only for the selection highlight. Its colour arguments are raw GIME text-palette slots rather than RGB, and index 1 turned out to be the same hue as the default background (invisible), so text uses index 4 and the highlight index 7 — see [`coco/`](coco) |
| [`x16/`](x16) | Commander X16 | Complete — the modern 8-bit machine; talks straight to its VERA video chip (per-cell fg+bg color) for solid colored card tiles with legal-move dimming and a pulsing selection highlight, a real **hardware-sprite** card toss (VERA has 128 sprites), and VERA PSG sound — the same feature set as the C64/VBXE ports. Also ships a separate **bitmap-graphics** build (`make bmp`) that renders the whole game in a 320×240 256-color framebuffer via the KERNAL GRAPH API — pixel-drawn card faces and a fanned hand |
| [`ste/`](ste) | Atari ST / STE (68000) | Complete — the only machine here with **no text mode at all**, and its framebuffer is four bitplanes interleaved by word rather than chunky, so the video layer masks whole 16-pixel word groups across all four planes and draws card faces as nested fills to stay at word speed. Full-colour pixel-art cards and a fanned hand in 320×200/16 colours. Writes the palette in **STE 4-bit-per-gun encoding**, whose extra bit the ST simply ignores — 4096 colours on an STE, a graceful fallback to the ST's 512 from one code path — and detects which machine it's on via the `_MCH` cookie. Carries its own 8×8 font (generated by [`tools/genfont.py`](tools/genfont.py)) since the ROM font is only reachable through Line-A/VDI, YM2149 sound via XBIOS `Dosound()`, keyboard input. Built with vbcc, not cc65 — see [`ste/`](ste) |
| [`mac/`](mac) | Apple Macintosh (68000: Mac Plus on System 6 and up) | Complete — a **windowed Toolbox application**, like the C64 OS ports a real app of its OS rather than a takeover of the machine, with a menu bar (About, New Game, an Edit menu for desk accessories), its own Finder icon, and the **mouse** (click a card to play it, the deck to draw, a colour or Yes/No to answer) alongside the usual keys. Every port's game loop calls `wait_vsync()` once a frame; here that function *is* the Toolbox event loop, so the Amiga bitmap build's `main.c` runs almost unchanged under a cooperative GUI. One binary from a Plus up: on a black-and-white screen the suits are **fill patterns** (solid black, dark, mid and light grey) plus a letter tab, and on a Mac with Color QuickDraw, 32-bit QuickDraw and 16+ colours it draws into a GWorld in the **real UNO colours**. Sound Manager square-wave sound effects. Ships as an 800K floppy holding just the app, for drive 2 beside any System 6 or 7 startup disk. Built with [Retro68](https://github.com/autc04/Retro68) — see [`mac/`](mac) |
| [`lisa/`](lisa) | Apple Lisa 2 (68000, and the Macintosh XL) | Complete — a **bare-metal boot floppy**: no Lisa Office System and no MacWorks, the machine taken over the way the 8-bit ports take theirs, with interrupts off and everything polled. A 512-byte boot block that the boot ROM starts loads the rest through the floppy controller's shared memory, using the ROM's own sequence. The black-and-white Mac port's look (pattern suits with a letter tab) redrawn for the 720×364 screen, whose pixels are half again as tall as they are wide, with its own shapes and font since there is no QuickDraw; it draws offscreen and redraws only what changed, because a card takes a tenth of a second at 5 MHz. **Mouse** play through the COPS keyboard controller, with a pointer, or keys (the Lisa keyboard has no arrows). Speaker sound effects done the way the boot ROM beeps. Ships as a 400K Disk Copy 4.2 floppy — see [`lisa/`](lisa) |
| [`next/`](next) | NeXT (68030/68040, NeXTSTEP 3.3) | Complete — a **NeXTSTEP application** with its own icon, an Info panel, a menu (Info, New Game, Hide, Quit) and the **mouse** alongside the usual keys. The layout and game loop are the Mac port's; `ui.c` swaps QuickDraw for **Display PostScript** (rounded cards are `arct` paths, a wild card's quarters are clipped to its outline, Helvetica text), drawn into a view scaled half as big again so the Mac's coordinates and hit-testing carry over unchanged. As on the Mac, `wait_vsync()` is the event loop, and the whole game runs inside the application delegate's `appDidInit:`. The real UNO colours on a colour NeXT, four greys on a greyscale one. Sound effects are 16-bit samples played with the C sound library. The only port **built on the target itself**, with NeXTSTEP's own `cc` (gcc 2.5.8) inside an emulator, from a Makefile, no Interface Builder; it builds byte for byte the same every time. Ships as a tar of `UNO.app` — see [`next/`](next) |
| [`f256/`](f256) | Foenix F256K | Complete — the first 65C02 Foenix machine here; renders cards as solid colour tiles in the **Vicky** per-cell-colour text mode (like the X16/VBXE tile ports). The Vicky char + colour matrices share the `$C000` I/O window, paged by `MMU_IO_CTRL` (`$0001`); colour bytes are `(fg<<4)\|bg` into 16-entry CLUTs. Built with cc65 as a **PGZ** loaded off the SD card by FoenixMCP (`/- uno` from SuperBASIC), keyboard input via the kernel event queue, real SID sound effects (the F256's left SID sits at `$D400`, register-identical to a 6581, same base address as the C64); developed against a `f256k` MAME driver — see [`f256/`](f256) |
| [`mega65/`](mega65) | MEGA65 | Complete — the modern Commodore-65 recreation, in **two builds**. The C64-mode one (cc65, `$0801`) brings up the VIC-IV via [mega65-libc](https://github.com/mega65/mega65-libc) for a per-cell-color 40-column screen, a **VIC-II hardware-sprite** card toss on every play, and SID at `$D400`. The **native-mode** one (llvm-mos, `$2001` with a BASIC 65 header) runs in real C65/MEGA65 mode, where VIC-IV's H640 is genuinely available: **80 columns**, 5-wide card tiles with the value knocked out of a solid suit block, and an 11/9 hand split. (Legal-move dimming, stereo dual-SID, and a native-mode card toss are noted follow-ups — see [`mega65/`](mega65).) |
| [`ti99/`](ti99) | Texas Instruments TI-99/4A | Complete — the only **TMS9900** machine here (16-bit, and a fifth CPU family), built with gcc 4.4 + [mburkley's TMS9900 patches](https://github.com/mburkley/tms9900-gcc) and [libti99](https://github.com/tursilion/libti99). Its TMS9918A has no per-cell colour at all — one 32-byte colour table colours *groups of eight character codes*, so colour belongs to the glyph, not the screen position. The port buys colour back by spending character codes on it: six 24-code ranges (four suits, wild, and a cursor highlight) each hold the same 23-glyph card alphabet in their own colour, giving solid colour card tiles like the X16/VBXE/F256 ports on hardware that nominally can't do them. SN76489 sound (three real voices, so chords rather than beeps). At ~12K it outgrows the 8K cartridge window, so it ships as a **16K two-bank cart whose ROM stub copies the game into the 32K expansion and runs it from RAM** — see [`ti99/`](ti99) |
| [`msx2/`](msx2) | MSX2 (and MSX2+ / turbo R) | Complete — Z80 like the Spectrum port, but via [SDCC](https://sdcc.sourceforge.net/) rather than z88dk and with far better video to aim at. The MSX1's VDP is the same TMS9918A as the TI-99/4A, with the same colour-per-character-code constraint; the MSX2's **V9938** drops it and adds the two things this game wants — a **programmable palette** (SCREEN 5 is 256×212, 16 colours out of 512, so the suits are the real UNO colours rather than the nearest fixed ones) and a **hardware blitter**, which is what makes full pixel-art cards affordable on a 3.58MHz Z80 where the Amiga/ST ports need a 68000 to get the same look. Glyphs come from the machine's own ROM font via the `CGTBL` pointer, so the cartridge carries no font. AY-3-8910 PSG sound — three real voices, so chords; its tone constant `111861/Hz` is identical to the TI-99/4A's SN76489, both being divided down from the same colourburst crystal. Ships as a flat **16K cartridge ROM** (11,296 bytes used, so no bank switching), and runs unchanged on MSX2+ and turbo R — see [`msx2/`](msx2) |
| [`trs80m4/`](trs80m4) | TRS-80 Model 4 (and 4D, 4P), LS-DOS 6 | Complete — Z80 with SDCC like the MSX2 port, but a **/CMD program for LS-DOS 6** that takes the machine over once loaded: interrupts off, the Model 4's own **80x24** mode set through port `84h`, the keyboard read straight off its matrix and the clock tick polled. The screen is drawn into a buffer and only changed rows are copied to video. Cards are **reverse-video tiles** (the Model 4 has no colour) with the suit's name on top, your hand two rows of ten. **1-bit speaker** sound from a tone loop that times itself in Z80 T-states, playing the Mac port's tunes. Its own crt0 and /CMD writer, and a script that writes an **LS-DOS data disk** byte for byte as LS-DOS's own FORMAT would. Ships as the bare `.cmd` and as that disk for drive :1 — see [`trs80m4/`](trs80m4) |
| [`adam/`](adam) | Coleco ADAM | Complete — Z80 with SDCC like the MSX2 and TRS-80 ports, a program the ADAM **starts by itself from a disk or a data pack**: EOS, its operating system, loads block 0 at `C800h`, and that boot block loads the rest at `0100h` with EOS's own READ BLOCK and runs it. Its video and sound chips are the TI-99/4A's (TMS9928A and SN76489), so the screen is that port's: 32x24, the cards **solid colour tiles** bought by giving each colour its own copy of the card glyphs, the changed rows sent to the VDP in the vertical blank. The keyboard is a device on AdamNet, read through EOS without waiting on it, and the joystick in hand controller 1 works too. **Three-voice** sound: the Mac port's tunes, ending on chords. Ships as a `.dsk` disk image and a `.ddp` data pack — see [`adam/`](adam) |
| [`apple3/`](apple3) | Apple III | Complete — 6502 with cc65 like the Apple IIe port, but no Apple II at all: a disk the Apple III **starts by itself, with no SOS**. Its boot ROM loads block 0 at `A000h`, and that boot block loads the rest at `2000h` by calling the ROM's own block read routine, then runs it. The Apple III has **no character ROM** (SOS loads the font into RAM), so the port loads its own 128 characters through the screen holes. Its **40-column colour text** gives every cell its own foreground and background, so the cards are **solid colour tiles**; the text colours have no red, so red cards are orange, and a wild card shows all four colours. Keys pressed while the computer players think are queued. **1-bit speaker** sound: the Mac port's tunes from a cycle-counted square-wave loop, chords as arpeggios. Ships as a `.dsk` and a `.po` disk image — see [`apple3/`](apple3) |
| [`dos/`](dos) | IBM PC/XT and up, MS-DOS | Complete — a sixth CPU family (Intel **x86**), and the widest reach of anything here: built for the **8088 in real mode**, so one binary runs on a 1981 IBM PC, a Pentium, DOSBox and FreeDOS alike. Nothing in it needs a 286. CGA 80x25 colour text gives per-cell foreground *and* background like the X16/VBXE/F256 tile ports, but at twice the C64's width, so the whole hand fits as two straight rows of ten with no overlapping fan. The suits are the real UNO colours only because **blinking is turned off**: CGA's attribute byte has three bits of background, so backgrounds are normally the eight dark colours (yellow comes out brown) — clearing the blink bit re-purposes it as background intensity and unlocks all sixteen. PC-speaker sound (one square-wave voice, so arpeggios not chords), real arrow keys, and ESC quits to the DOS prompt. Also ships **EGA** (`make ega`) and **VGA** (`make vga`) builds from the same 8088 codebase: EGA mode 10h is **640x350 in 16 colours — the highest resolution of any port in this repo** — while VGA mode 13h is 320x200 with a programmable 256-colour palette, so the suits are the real UNO colours rather than the nearest of a fixed sixteen. The two are opposite kinds of hardware behind one `gfx.h`: EGA's four planes all live at `A000:0000` at once and a write triggers the card's ALU (Set/Reset plus a bit mask, with the latches loaded by a dummy read), while mode 13h is one byte per pixel and a store. Ships as three `.EXE`s and a 1.44M FAT12 floppy carrying all of them — see [`dos/`](dos) |

## Building

Each platform directory is independent and builds with `make` (requires
`cc65`/`cl65` on your `PATH`):

```sh
cd c64 && make run     # builds build/uno.prg and launches it in x64sc
cd c128 && make run    # build/uno128.prg in x128 (40-column, VIC-IIe)
cd c128 && make run-vdc # build/uno128vdc.prg in x128 (80-column, VDC)
cd plus4 && make run   # build/uno4.prg in xplus4
cd pet && make run     # build/uno.prg in xpet
cd pet && make run-8032 # build/uno8032.prg in xpet -model 8032
cd vic20 && make run   # build/uno20.prg in xvic -memory all
cd atari && make run XLXE_ROM=/path/to/your/atarixl.rom  # build/uno.xex in atari800
cd atari && make all-vbxe  # build/unovbxe.xex for an 800XL with a VBXE video board (see atari/ for running it)
cd atari && make all-vbxe-bmp  # build/unovbxebmp.xex -- the VBXE bitmap-graphics build (see atari/)
cd apple && make      # build/uno.system -- see apple/ for the ProDOS disk-image step
cd amiga && make      # build/uno -- needs m68k-amigaos-gcc on your PATH, see below
cd amiga && make bmp  # build/unobmp -- the bitmap-graphics build (see amiga/)
cd cbm510 && make run # build/uno.prg in xcbm5x0
cd c64os && make run  # dist/uno_1.0.d64 in x64sc, booting C64 OS -- see c64os/ below
cd c64os-llvm && make car  # build/unoc.car, the C build as a C64 OS archive; make install && make run tries it in VICE -- see c64os-llvm/
cd zxspectrum && make Z88DK_DIR=/path/to/z88dk run  # build/uno.sna in MAME's spectrum driver
cd coco && make run CMOC_DIR=/path/to/cmoc  # build/uno.bin in XRoar (needs your own coco3.rom in coco/rom/)
cd x16 && make run X16EMU=/path/to/x16emu_dir  # build/uno.prg in the Commander X16 emulator
cd mega65 && make run XMEGA65=/path/to/xmega65 M65ROM=/path/to/mega65-rom.bin  # build/uno.prg in Xemu's xmega65 (C64 mode, 40 col)
cd mega65 && make run-native XMEGA65=/path/to/xmega65 M65ROM=/path/to/mega65-rom.bin  # build/uno-native.prg (native mode, 80 col)
cd f256 && make       # build/uno.pgz -- put it on an F256 SD card, see f256/ (make run drives MAME)
cd ste && make run VBCC=/path/to/vbcc TOS_ROM=/path/to/tos.img  # build/UNO.TOS in Hatari as an STE
cd mac && make run RETRO68=/path/to/Retro68-build/toolchain SYSDISK=/path/to/system6.img  # build/UNO.dsk in MAME's macplus
cd lisa && make run RETRO68=/path/to/Retro68-build/toolchain BMLISA=/path/to/BMLisa LISAROMS=/path/to/lisa2.zip  # build/UNO.dc42 in BMLisa's simulator, in a web page
cd next && make       # UNO.app -- run this ON the NeXT (or in Previous), see next/
cd ti99 && make run  # build/uno.rpk in MAME's ti99_4a (needs the tms9900 toolchain, see ti99/)
cd msx2 && make run  # build/uno.rom in openMSX (brew install sdcc; no system ROM of your own needed)
cd trs80m4 && make run BMTRS80=/path/to/BMTRS80 TRS80ROMS=/path/to/trs80m3.zip LSDOS=/path/to/ld4-631.zip  # build/uno-trs80m4.dsk in BMTRS80's simulator, in a web page
cd adam && make run ADAMROMS=/path/to/adam.zip BMADAM=/path/to/BMAdam  # build/uno-adam.dsk in BMAdam's simulator, in a web page
cd apple3 && make run APPLE3ROMS=/path/to/apple3.zip BMAPPLE3=/path/to/BMApple3  # build/uno-apple3.dsk in BMApple3's simulator, in a web page
cd dos && make run   # build/UNO.EXE in DOSBox-X emulating CGA (also: make ega, make vga, make img)
```

### Checking the whole repo

Two cross-port targets at the top level. `make check` is static and takes a
second, so there is no excuse to skip it; `make build-all` needs all six
toolchains and takes minutes, so it is deliberately separate.

```sh
make check      # the shared-source invariants below, plus Makefile hygiene
make build-all  # clean-build every port and every alternate target
```

`make check` is what keeps the "byte-identical" claim above honest. It
discovers the ports from the filesystem rather than a list, so a new port
joins the check by existing, and it knows about exactly two permitted
exceptions -- the 68000 pad in `cards.h` and the Atari ST's `GameState`
reorder. Anything else differing is a fork, and it says so.

`make build-all` skips two ports on purpose and says so: `c64os`, which
needs the purchased C64 OS, and `next`, which is built inside NeXTSTEP.
It also tells a missing toolchain apart from a broken build: if
`m68k-amigaos-gcc` is not on your `PATH` the Amiga targets are reported as
skipped, not failed, because a toolchain you have not installed is not a
defect in the code.

`make` alone just builds; `make clean` removes build artifacts.

The Apple II port doesn't have a `make run` target: cc65 doesn't produce a
runnable ProDOS floppy image directly, and there's no free/Homebrew tool
for building one, so `apple/tools/make_disk.py` injects the compiled
`build/uno.system` into a copy of your own ProDOS 2.4.3 (or similar) boot
disk image, replacing an existing sizeable file's data blocks in place:

```sh
python3 tools/make_disk.py <template.po> build/uno.system <existing_file_to_repurpose> <out.po>
```

`<existing_file_to_repurpose>` must be a sapling (multi-block) file already
on the template disk with at least 26 data blocks free. Then boot
`<out.po>` in MAME's `apple2ee` driver and run `-UNO` from BASIC.SYSTEM (or
select it from whatever boot menu your template disk provides).

The Foenix F256K has a similar deployment step for a different reason. It is
cc65 like the Commodore ports, but the F256 has no tape, disk or cartridge
in the Commodore sense — programs are loaded off an SD card by the FoenixMCP
kernel — so `make` produces a **PGZ** rather than a `.prg`:

```sh
cd f256 && make        # build/uno.pgz
```

Copy `uno.pgz` onto the F256's SD card, boot to SuperBASIC, and launch it
with `/- uno` (`/-` hands off to the pexec chainloader, which loads and runs
it). `make run` will, on macOS, copy the PGZ onto a working copy of an
SD-card image and start MAME for you — point it at your own setup:

```sh
cd f256 && make run MAME_DIR=/path/to/mame-foenix256k SDCARD=/path/to/sdcard.img
```

The linker config, PGZ startup and kernel shim under `f256/toolchain/` are
vendored from
[ghackwrench/F256_Jr_Kernel_DOS](https://github.com/ghackwrench/F256_Jr_Kernel_DOS).

The Amiga port needs a real 68000 cross-compiler, not cc65 — there's no
Homebrew package for it, so build
[m68k-amigaos-gcc](https://github.com/AmigaPorts/m68k-amigaos-gcc) from
source first (its README has exact macOS prerequisites/build commands;
took about 10-15 minutes on Apple Silicon) and put its `bin/` directory on
your `PATH`. The build itself is then a single `cl65`-style invocation
(see `amiga/Makefile`) producing a plain executable, `build/uno` — no
disk image needed. To test it in [FS-UAE](https://fs-uae.net/), mount a
plain host folder containing that binary as a hard drive (no ADF/HDF
creation required) and a Kickstart 2.0+ ROM:

```sh
fs-uae --amiga-model=A1200 --kickstart_file=/path/to/your/kickstart.rom \
    --hard_drive_0=/path/to/a/folder/containing/build/uno
```

Boot to the AmigaDOS shell and run `uno` directly.

The Atari ST/STE port is 68000 too, but the Amiga compiler can't build it —
it emits AmigaOS hunk executables against `exec.library`/`dos.library`,
while TOS needs GEMDOS `$601A` programs. It uses
[vbcc](http://www.compilers.de/vbcc.html) with the `m68k-atari` target
instead, which also has no Homebrew package (and the old
`vincentriviere/m68k-atari-mint` tap is gone), so it too is built from
source — [`ste/README.md`](ste/README.md) has the exact commands, including
the one non-obvious step: vbcc's `dtgen` configuration stage is interactive
and silently produces a broken compiler if answered wrong. Then:

```sh
cd ste && make VBCC=/path/to/vbcc      # build/UNO.TOS
```

`make run` copies it onto an emulated GEMDOS drive and autostarts it in
Hatari; you'll need a TOS or EmuTOS ROM image.

The classic Mac port is the third 68000 target and needs a third compiler:
[Retro68](https://github.com/autc04/Retro68), gcc for classic Mac OS. Its
68k toolchain builds natively on Apple Silicon with one script
(`build-toolchain.bash --no-ppc --multiversal`); [`mac/README.md`](mac/README.md)
has the details. Then:

```sh
cd mac && make RETRO68=/path/to/Retro68-build/toolchain   # build/UNO.dsk
```

`build/UNO.dsk` is an 800K floppy with only UNO on it: put it in drive 2
beside any System 6 or 7 startup disk and double-click UNO. `make run` does
that in MAME's `macplus`, given a startup floppy image (`SYSDISK=`).

The Apple Lisa port uses the same Retro68 toolchain, but only its compiler
and its plain ELF linker: the result is a boot floppy, not a Mac application.

```sh
cd lisa && make RETRO68=/path/to/Retro68-build/toolchain   # build/UNO.dc42
```

`build/UNO.dc42` is a 400K Disk Copy 4.2 image for LisaEm or IDLE. To start
it, press Apple-3 (Startup From…) and then Apple-2 (the floppy). `make run`
plays it in [BMLisa](https://github.com/jhonnaker1/bmlisa)'s host simulator in a
web page, set to start straight from the floppy; it needs a BMLisa checkout
(`BMLISA=`) and MAME's `lisa2.zip` for the ROMs (`LISAROMS=`).

The NeXT port is built on a NeXT, with NeXTSTEP 3.3's own `cc` from its
Developer tools: no compiler on a modern machine produces 68k Mach-O for
NeXTSTEP. In the Previous emulator (or BMNeXT) the host's shared folder
appears inside NeXTSTEP at `/Net/nfs`, so the `next` folder can be copied
there and built in a Terminal:

```sh
cd next && make     # on the NeXT: UNO.app
```

For the same reason `make build-all` skips it, as it skips `c64os`.

The TI-99/4A port needs yet another from-source toolchain: gcc 4.4.0 and
binutils 2.19.1 carrying the TMS9900 patches, since nothing packages a
TMS9900 compiler. [`ti99/README.md`](ti99/README.md) has the commands and,
more importantly, the two fixes Apple Silicon needs — the first one is not
optional and not obvious: GCC 4.4 calls every generated RTL pattern function
through a *variadic* pointer, which works only where variadic and fixed
arguments share a calling convention. Apple's arm64 ABI passes variadic
arguments on the stack, so every pattern gets garbage operands and the
compiler segfaults on literally any input, including a one-line `add()`.
One line in `gcc/recog.h` fixes it. Then:

```sh
cd ti99 && make        # build/uno.rpk
```

`make run` launches it in MAME's `ti99_4a` with the 32K expansion attached
(the game runs from that RAM). At the TI title screen press any key, then
`2` to pick UNO.

The MSX2 port is the opposite experience — the least painful toolchain in the
repo, since SDCC is bottled in Homebrew and an MSX cartridge is a plain 16K
binary with a 16-byte header:

```sh
brew install sdcc
cd msx2 && make        # build/uno.rom
```

`make run` boots it in [openMSX](https://openmsx.org/); it needs no system
ROMs of your own, since openMSX ships the free C-BIOS
(`make run MACHINE=C-BIOS_MSX2`). SDCC has no MSX crt0, so
[`msx2/src/crt0.s`](msx2/src/crt0.s) is the entire C runtime. Three SDCC
4.6.0 problems bite this port, all written up in
[`msx2/README.md`](msx2/README.md): an outright internal compiler error, a
silent miscompile that clobbers a live register, and — the interesting one —
`__critical`, whose `ld a,i` interrupt-state save walks straight into a
documented **Z80 erratum**. If an interrupt lands during that one
instruction the saved state reads as "disabled", the matching `ei` is
skipped, and interrupts stay off permanently: the frame counter stops and
the game freezes mid-turn. Plain `di`/`ei` is the fix.

The TRS-80 Model 4 port uses the same SDCC, with its own crt0 for LS-DOS 6
(programs load at `3000h`) and a few lines of Python that turn SDCC's
Intel hex into the /CMD load module format:

```sh
cd trs80m4 && make        # build/UNO.CMD
cd trs80m4 && make disk   # build/uno-trs80m4.dsk, an LS-DOS data disk with UNO on it
```

Under LS-DOS 6, `UNO` at the `LS-DOS Ready` prompt starts it, from any
drive: put the data disk in drive :1 beside an LS-DOS 6.3.1 system disk
(free from [Tim Mann's site](https://tim-mann.org/misosys.html)). `make run` does that in
[BMTRS80](https://github.com/jhonnaker1/bmtrs80)'s host simulator in a web
page, typing the date and `UNO` for you; it needs a BMTRS80 checkout
(`BMTRS80=`), MAME's `trs80m3.zip` for Tandy's ROM (`TRS80ROMS=`) and
`ld4-631.zip`, the LS-DOS disk (`LSDOS=`).

The Coleco ADAM port uses SDCC too, with a boot block and a Python
script that writes ADAM disk images and data packs:

```sh
cd adam && make           # build/uno-adam.dsk and build/uno-adam.ddp
```

The ADAM starts from whichever drive has media in it, so put the disk in
disk drive 1 (or the data pack in data drive 1) and turn it on or pull
computer reset. `make run` does that in
[BMAdam](https://github.com/jhonnaker1/bmadam)'s host simulator in a web
page; it needs a BMAdam checkout (`BMADAM=`) and MAME's `adam.zip` for the
ADAM's ROMs (`ADAMROMS=`).

The Apple III port uses cc65 with no target of its own (`-t none`), a
boot block and a Python script that writes Apple III disk images:

```sh
cd apple3 && make         # build/uno-apple3.dsk and build/uno-apple3.po
```

Put the disk in the built-in drive (.D1) and turn the Apple III on, or
press Control-RESET: it starts UNO with no SOS. In MAME,
`mame apple3 -skip_gameinfo -window -flop1 uno-apple3.dsk`. `make run` does that in
[BMApple3](https://github.com/jhonnaker1/bmapple3)'s host simulator in a
web page; it needs a BMApple3 checkout (`BMAPPLE3=`) and MAME's
`apple3.zip` for the Apple III's boot ROM (`APPLE3ROMS=`).

The MEGA65's second build is the other painless one, and the only C compiler
here aimed at a 6502-family machine that isn't cc65 — cc65 has no MEGA65
target at all, so the native-mode 80-column build uses
[llvm-mos](https://llvm-mos.org/) instead. Like SDCC and unlike the TMS9900,
vbcc and Open Watcom toolchains here, it needs no source build: the SDK ships
prebuilt for macOS, Linux and Windows. Unpack a
[release](https://github.com/llvm-mos/llvm-mos-sdk/releases) and point
`LLVM_MOS` at it (it defaults to `$HOME/llvm-mos`):

```sh
cd mega65 && make               # build/uno.prg         C64 mode, 40 col (cc65)
cd mega65 && make native LLVM_MOS=/path/to/llvm-mos   # build/uno-native.prg, 80 col
```

Both builds fetch and build their own copy of
[mega65-libc](https://github.com/mega65/mega65-libc) on first use, into
separate directories — the cc65 and llvm-mos build paths produce
different, non-interchangeable libraries. Why 80 columns needs native mode at
all is [`mega65/README.md`](mega65/README.md)'s main subject.

The C64 and C128 versions use a custom character set (real chargen ROM
glyphs for codes 0-127, hand-drawn card-art glyphs above that). The
generated headers are checked in under `src/charset_data.h` /
`src/charset_codes.h`, so a fresh clone builds without needing the ROM.
Regenerating them needs your own dumped C64 chargen ROM, which isn't
redistributable and so isn't included here — point `CHARGEN` at it:

```sh
cd c64 && make charset CHARGEN=/path/to/chargen
```


The MS-DOS port needs Open Watcom, the only actively-maintained compiler
still targeting 16-bit real-mode DOS. It is not packaged for macOS, but
unlike the TMS9900 and vbcc toolchains it builds natively on Apple Silicon
with no patches -- the host binaries come out arm64, no Rosetta.
[`dos/README.md`](dos/README.md) has the commands, including the step that
is easy to miss: plain `./build.sh` exits 0 having built the compilers into
per-component `binbuild/` subdirectories with no release tree anywhere, and
`./build.sh rel` is what gathers them into one prefix. Then:

```sh
cd dos && make        # build/UNO.EXE
cd dos && make img    # build/uno.img, a 1.44M FAT12 floppy
```

`make run` boots it in DOSBox-X emulating CGA. Unlike every other port here,
this one can also be checked non-visually: `make run-smoke` renders the
screen, dumps the text buffer and attribute map to a file, and prints it on
the host.

## Controls

Common across every port: joystick (where the hardware has a port) or
keyboard — cursor left/right to pick a card, space/return to play or
confirm, cursor up to draw, or jump straight to a card with `1`-`9`, `0`,
`A`-`J`. A hand shows twenty cards (eighteen in the Amiga's text build);
past that it scrolls with the cursor, `<` and `>` say there are more, and
the slot keys count from the first card shown, so `1` is always the
leftmost card on screen.

Five machines can't offer cursor keys and substitute for them. Four use the
same comma/period fallback — `,` and `.` to move, `U` to draw (`D` is spoken
for by the `A`-`J` quick-play keys) — for four unrelated reasons. The
**C128** got there first: its dedicated cursor keys proved unreachable both
by a raw CIA1 matrix scan (they sit outside the standard 8x8 matrix) and
through the KERNAL buffer, which goes dead once the screen moves to VIC bank
2. The **Amiga**'s cursor keys didn't come through the console input path
reliably. The **TI-99/4A** has no dedicated cursor keys at all — the arrows
are FCTN+S/D/E/X, which KSCAN returns as control codes rather than plain
ASCII. And the **F256** reads the FoenixMCP kernel's event queue, where the
letter and punctuation keys are the ones carrying a definite ASCII code. The
**ZX Spectrum** has no cursor keys either, and uses the Sinclair-era
`O`/`P`/`Q` keys-as-joystick scheme instead.

Two more are keyboard-only rather than differently-keyed. The **Atari
ST/STE** keeps cursor keys and space but has no joystick support: the ST's
ports sit behind the IKBD, which reports sticks only after being switched
out of mouse mode and serviced on an interrupt vector, and Hatari can map
the cursor keys to a joystick anyway. The **CoCo 3** and **PET** are
keyboard-only too — the PET has no joystick port at all.

The **Macintosh** plays with the mouse: click a card to play it,
the deck to draw, and a colour or Yes/No to answer a prompt. The keys
above all work too (arrows on a Plus keyboard and up, or `,` and `.`), and
the menus add ⌘N for a new game and ⌘Q to quit.

The **Lisa** plays the same way with its mouse. Its keyboard has no arrow
keys, so `,` and `.` (or the numeric keypad's 4 and 6) move along the hand,
and Return, Enter or space plays; `U` or keypad 8 draws.

The **NeXT** plays like the Mac: click a card, the deck, a colour or
Yes/No, or use the arrow keys (or `,` and `.`), Return and `U`; ⌘N deals
a new game and ⌘Q quits.

## Notes

One per port, in the same order as the table above — the thing about
each machine that cost the most time to work out.

- **C64**: the reference implementation the other Commodore ports were
  derived from, and the only one with a custom character set.
  `tools/gen_charset.py` builds a 2048-byte chargen in which codes 0-127
  are copied verbatim from a real C64 character ROM, so ordinary PETSCII
  text still renders, and 128-255 are hand-drawn card art -- box corners
  and edges, big digits, action-card icons, a card-back pattern, the
  cursor. That needs a dumped chargen ROM, which isn't redistributable, so
  the generated `charset_data.h`/`charset_codes.h` are checked in and a
  fresh clone builds without one (`make charset CHARGEN=...` regenerates
  them from your own dump). `vic_init()` then moves the whole
  VIC bank to $8000 through CIA2's port A, putting the screen matrix at
  $8000 and the charset at $8800 -- with the sprite *pointers* at screen
  base + $3F8, tucked into the 24 bytes at the end of the 1K screen block
  that a visible 40x25 matrix leaves unused.

- **C128**: two builds from one codebase. The default reuses the C64's
  VIC-IIe path nearly unchanged (though keyboard input is scanned straight
  off CIA1 rather than through the KERNAL buffer); `make run-vdc` targets
  the 80-column 8563/8568 VDC instead. The VDC bites twice. Its character
  generator wants glyph slots on 16-byte boundaries even though the font is
  only 8 scanlines tall, so glyphs are stored double-spaced; and register
  28's character-base bits get re-asserted by the KERNAL's 80-column cursor
  interrupt, so the driver rewrites them every frame or the charset
  silently reverts. The subtler one was colour: `vdc.h`'s constants had been
  copy-pasted from the VIC-II palette, which the VDC does not share -- it is
  RGBI (bits 3/2/1/0 = red/green/blue/intensity), so `COL_RED` (2) actually
  rendered as dark blue and `COL_YELLOW` (7) as light cyan. That is the
  "only blues and greens, no red or yellow" symptom, and it predated the
  sprite work it first got blamed on.

- **Plus/4**: TED colour bytes are a hue nibble OR'd with a luminance
  nibble rather than a flat palette index, so `ted.h` spells out its own
  `COL_*` values. It can't use cc65's `cbm264.h` macros for them, because
  those collide *by name but not by value* with `cards.h`'s
  `COLOR_RED`/`COLOR_YELLOW`/etc. suit constants -- the same collision the
  CBM-510 port hits with `cbm510.h`, and the same shape of problem as the
  CoCo 3, TI-99/4A and MSX2 ports' `stdlib.h` shims. The shared game logic
  is verbatim across every port, so wherever a platform header disagrees
  with it, the platform side gives way.

- **PET**: the only machine here with no CPU-visible vertical-blank or
  raster signal at all -- there is no VIC-II `$D012` or TED equivalent to
  poll -- so `wait_tick()` paces the game off the KERNAL jiffy clock via
  cc65's `clock()` rather than waiting on the display. It is also the only
  genuinely monochrome target (no colour RAM whatsoever), so cards are
  bracketed colour-*letter* labels; that fallback was later reused by the
  VIC-20, Atari, Spectrum and CoCo ports, which have colour but can't spend
  it per cell cheaply. `make run-8032` builds a separate 80-column
  executable for the PET 8032 -- same hardware family, same screen at
  $8000, just twice the columns -- as a parallel `petvid8032.c`/`ui8032.c`
  pair rather than a runtime switch.

- **VIC-20**: with a memory expansion installed, the KERNAL relocates the
  screen matrix to $1000 by default -- and the real VIC chip has a
  genuine, reproducible rendering bug there (large parts of a correct,
  in-memory screen just don't display), independent of RAM amount or
  KERNAL. `vic20io.c`'s `vic20_init()` works around it by reprogramming
  the VIC's video-matrix registers back to $1E00 (the stock/unexpanded
  default, which renders fine) instead. The custom linker config
  (`vic20-highmem.cfg`) deliberately leaves $1000-$1FFF free of code/data
  so that's safe to do, but its non-contiguous memory layout also means
  cc65's auto-generated "SYS nnnn" BASIC-stub address comes out wrong
  after linking; `tools/patch_sys_addr.py` fixes it up as a build step.

- **Atari 800XL**: the stock build is ordinary ANTIC text, but the VBXE
  build produced the most misleading bug in the project. The old VBXE
  manual documents an `MA_CPU` register at `$D64C` for opening the MEMAC
  CPU window onto video RAM. On the shipping FX core that register **does
  not exist**: Altirra's register-write switch has no case for `$4C`, so
  writes are silently dropped, the window never opens, and every "VRAM
  write" lands in plain Atari RAM instead. The trap is that reads back
  through the same window then look *correct*, because they hit that same
  plain RAM -- so the driver appears to work right up until nothing
  appears on screen. The real protocol is `MEMAC_CONTROL` (`$D65E`) plus
  `MEMAC_BANK_SEL` (`$D65F`); this driver runs an 8K window at $2000. It
  was found by reading Altirra's `vbxe.cpp` rather than the documentation,
  which is the lesson: for this hardware the emulator source is the
  specification. Two smaller ones -- the ROM font is indexed in Atari
  internal screen-code order, so writing ATASCII bytes indexes the wrong
  glyphs; and computing MEMAC bank/offset with a `long` divide per byte
  made a screen clear take ~600 frames, which looked exactly like a hang.

- **Apple IIe**: builds with `-D,__EXEHDR__=0` to suppress the
  AppleSingle-style relocation header that cc65's `apple2enh-system.cfg`
  prepends by default. That header exists to be parsed by a smart loader
  (cc65's own `LOADER.SYSTEM`), but a plain `-NAME` ProDOS system launch
  does no parsing at all -- it loads the raw file to $2000 and jumps there,
  which with the header present means jumping straight into header bytes
  instead of code. There is also no `make run` target: cc65 cannot emit a
  bootable ProDOS floppy and no free tool builds one, so
  `apple/tools/make_disk.py` injects the binary into a copy of your own
  ProDOS boot image by overwriting an existing multi-block file's data
  blocks in place.

- **Amiga**: the hand row wraps after 9 cards per row (18 max), not the
  20 most other ports allow. console.device reports an 80-column screen
  for a suitably-sized window, but confirmed empirically (a column-marker
  test) that only about the first 60 columns are actually displayed —
  neither `SA_Overscan=OSCAN_MAX` nor an explicit `SA_DClip` rectangle
  widened that in testing (both made it narrower), so `ui.c` just designs
  around the ~60-column safe area instead of the nominal 80.

- **CBM-510**: unlike every other Commodore port here, `vid510.c`/
  `snd510.c` never poke video/color RAM or SID registers directly. The
  CBM-II's 6509 CPU is bank-switched, and those all live in a separate
  "system bank" plain pointers can't reach -- direct pokes at the
  documented addresses ($F000 screen, $D400 color RAM) never showed up on
  screen, and probing that bank via VICE's monitor gave inconsistent
  results. cc65's `conio.h` (`clrscr()`/`cputcxy()`/`textcolor()`) handles
  the bank-switching correctly internally, so video goes through that
  instead; SID sound uses `pokebsys()`/`peekbsys()` directly (confirmed
  audible), since conio has no sound equivalent. `<cbm510.h>`'s own
  `COLOR_RED`/`COLOR_YELLOW`/etc (the hardware palette) also collide with
  `cards.h`'s suit-color constants of the same name, so `vid510.h`
  hardcodes every color/character value instead of including it.

- **C64 OS**: unlike every other port here, this isn't cc65/C at all -- C64
  OS is a closed-source, commercial GUI operating system for the C64 with
  its own KERNAL, windowing system, and menu bar, and applications are
  written in 6502 assembly against its own TMP-syntax SDK (vendored,
  MIT-licensed, under `inc/os/`, from
  [OpCoders-Inc/c64os-dev](https://github.com/OpCoders-Inc/c64os-dev)).
  The officially-recommended assembler, TurboMacroPro, only runs natively
  *inside* C64 OS itself; cross-assembling from macOS/Linux needs its
  cross-platform sibling, TMPx (`c64os/Makefile` downloads it
  automatically -- there's no native arm64 build, but the Intel macOS one
  runs fine under Rosetta 2). TMPx resolves `.include` paths relative to
  the *current directory*, not its `-I` flag, despite `-I` existing and
  looking like it should work -- `c64os/os` is a symlink to `c64os/inc/os`
  purely so `.include "os/h/whatever.h"` resolves from the project root,
  matching the same workaround in the upstream
  [c64os-example-app](https://github.com/woodrowbarlow/c64os-example-app)
  this port's build pipeline is based on. Testing requires your own
  purchased copy of C64 OS (`c64os/rom/c64os.dhd`) and a CMD HD Boot ROM
  (`c64os/rom/cmd_hd_bootrom.bin`), neither of which is included here --
  see `c64os/README.md`.

  [`c64os-llvm/`](c64os-llvm) is the same application in C: "no C
  toolchain" turned out to be true of TMPx rather than of C64 OS, since an
  application is only a `$0900` PRG with five vectors and a link table, and
  llvm-mos links one. What C64 OS demands of compiled C -- chiefly zero
  page, where its interrupt handler decrements bytes llvm-mos would
  otherwise use for registers -- is written up in `c64os-llvm/README.md`,
  from C64 OS's own `//os/docs/memory.t`.

- **ZX Spectrum**: another non-6502/non-cc65 port, this time Z80 via
  z88dk. Builds straight to an `.sna` snapshot instead of a `.tap` tape
  image so MAME can load it instantly with `-snapshot` -- typing `LOAD`
  as literal ASCII into a `.tap` autoboot doesn't work the way you'd
  expect, since Sinclair BASIC's keyboard is tokenized (the `J` key alone
  produces the whole word `LOAD` in command mode) and MAME's natural
  keyboard autotype doesn't account for that, so it ends up typing
  `LET OAD` instead of loading anything. `wait_vsync()` originally polled
  the ROM's `FRAMES` system variable the standard way (updated by its
  50Hz interrupt handler), but enabling interrupts crashed within a few
  frames -- the C runtime's stack apparently isn't laid out somewhere
  safe for the ROM's interrupt handler to push onto -- so it paces with
  z88dk's `in_pause()` busy-wait instead, which never touches interrupt
  state. See `zxspectrum/README.md` for the rest (attribute-clash color
  handling, the keys-as-joystick control scheme).

- **CoCo 3**: CMOC does its own preprocessing by shelling out to the host's
  plain `cc -E`, and ships no `stdlib.h` of its own (`rand()`/`srand()` live
  in `cmoc.h`). The shared `cards.c` includes `<stdlib.h>` and is verbatim
  across every port, so on macOS it fell through to the system SDK's header,
  which drags in libc++'s C++ compatibility headers and fails on things
  (`__BYTE_ORDER__`, a bare `__has_builtin`) that have nothing to do with
  this program. `src/compat/stdlib.h` shadows it via an earlier `-I` with
  just `#include <cmoc.h>` -- the same trick the TI-99/4A and MSX2 ports
  later needed. On the video side the GIME really does have true
  per-character colour through `attr()`, unlike the PET/VIC-20/Atari/
  Spectrum ports, but its arguments are raw GIME text-palette *slots*, not
  RGB: checked empirically in XRoar, index 1 on the default background came
  out completely invisible, being the same hue as it, so text uses index 4
  and the highlight index 7.

- **Commander X16**: goes straight at VERA rather than through cc65's
  `conio`, whose per-cell colour model is thinner than the hardware's --
  writing the text map at VRAM `$1B000` directly (128-cell stride,
  `char,colour` pairs) gives independent foreground and background per cell,
  which is what the solid tiles and the dimmed illegal-move cards need. Two
  things needed working around: cc65's `cx16` target has no `waitvsync()`,
  so `vsync.s` polls VERA's own VSYNC interrupt-status flag with interrupts
  masked, or the KERNAL's vsync IRQ clears the flag out from under the poll;
  and a text cell can only name palette indices 0-15 for its background, so
  the dimmed suit colours are made by reprogramming five otherwise-unused
  default palette slots (3/4/9/10/13) rather than by picking darker existing
  ones.

- **Atari ST/STE — a struct-alignment bug the 6502 ports had been hiding.**
  The ST port crashed with an Address Error the instant a game started,
  while its static card-art test rendered perfectly. The fault wasn't in
  any ST code: the *shared* `GameState` put a single `draw_count` byte
  between the two `Card` arrays, so `discard_pile` began on odd offset 217.
  `Card` is two bytes with byte alignment, so that's legal — but the
  compiler renders a two-byte `Card` assignment as one `move.w`, and a
  68000 traps on a word access to an odd address. Completely harmless on
  every 6502 port (no alignment rules) and invisible for the whole life of
  the project. `ste/src/game.h` keeps the Card-holding members together at
  the front so they all land on even offsets.

- **Apple Lisa**: everything about starting up came out of the boot ROM
  itself, disassembled: the `$AAAA` tag that makes it run block 0, the
  floppy controller's command sequence, and the parameter memory's startup
  device and checksum, which `make run` sets so the simulator boots
  straight into UNO. The surprise was the speed. The first build took two
  seconds to show a drawn card, because the shared game loop redraws the
  whole table and hand every turn and a card costs a tenth of a second to
  draw at 5 MHz; remembering what each part of the screen shows and
  redrawing only what changed made turns about three times quicker. And
  IDLE emulates no sound, so the speaker effects are written from the
  ROM's own beep routine and have not been heard.

- **NeXT**: the only port compiled on its own machine, inside an emulator,
  with the source shared in over NFS. Two NeXTSTEP surprises: its `make`
  has no `%` pattern rules, and a csh line like `cd x ; make &` backgrounds
  the whole line, so the `cd` never sticks. The one that cost the most was
  the sound. Three different ways of playing it all stayed silent, and none
  was ever called: the makefile didn't rebuild `main.c` when `nextsound.h`
  changed, so the game still held milestone two's empty sound placeholders.
  Every object now depends on every header. And 22050 Hz mono sound, which
  needs the DSP to convert it, never finished playing in the emulator, so
  the effects are 44100 Hz stereo, the hardware's own format.

- **Foenix F256K**: the Vicky's character matrix and colour matrix are
  *both* mapped at `$C000`, selected by paging the 8K I/O window with
  `MMU_IO_CTRL` (`$0001`) -- 2 for characters, 3 for colour, 0 for the Vicky
  control registers. Every screen write is therefore a page-switch sandwich,
  and each batch is bracketed with `sei`/`cli`: the FoenixMCP kernel's
  keyboard interrupt expects I/O page 0, and firing mid-write would have it
  read matrix RAM where it expected its own registers. Sound, by contrast,
  came nearly free -- the F256's left SID sits at `$D400`, register-for-
  register a 6581 at the same address the C64 uses, and in the fixed I/O
  page 0 where it needs no paging at all, so `f256snd.c` is a close port of
  the C64's `sid.c`.

- **MEGA65**: the only machine here built twice, because one binary cannot
  reach all of it. The C64-mode build compiles as a cc65 `c64`-target
  program that then unlocks the VIC-IV through
  [mega65-libc](https://github.com/mega65/mega65-libc) -- a C64 binary that
  stops being one at `mega65_init()`. The awkwardness is at link time:
  mega65-libc's `random.o` defines its own `rand`/`srand`, which collide
  with cc65's stdlib, and the shared game logic calls `rand()`. The Makefile
  drops `random.o` from the built `libmega65.a` rather than patching either
  side. Text goes through `cputcxy()`, which takes raw screen codes, so
  `mega65vid.c` translates PETSCII on the way out while the UI's string
  literals stay ASCII via `<ascii_charmap.h>`.

  What that build *cannot* do is 80 columns, and the reason is not the video
  chip. A `$0801` load address puts the machine in C64 mode, and the C64
  never had 80 columns; setting VIC-IV's H640 bit from in there changes
  nothing. Colour RAM makes it concrete -- 80x25 is 2000 cells, and a
  C64-mode program can only reach the 1K window at `$D800`. So the second
  build links to `$2001` with a BASIC 65 header, which is what actually
  selects native mode, and there H640 works and mega65-libc reaches the real
  colour RAM at `$FF80000` through the 45GS02's 32-bit addressing. cc65 has
  no MEGA65 target at all, so that build uses **llvm-mos** -- which, unlike
  the TMS9900, vbcc and Open Watcom toolchains here, ships prebuilt for
  macOS and needed no source build. It also generates markedly tighter code:
  11,316 bytes against cc65's 26,042 for the same game.

  Native mode simplifies as much as it unlocks. Keyboard input comes from
  `$D610`, which hands over **ASCII directly**, so `input_native.c` needs no
  PETSCII translation and no `<ascii_charmap.h>` anywhere -- llvm-mos has no
  charmap concept to begin with. The one thing that did not survive the move
  is the sprite card toss: it depends on C64-mode facts (screen at `$0400`,
  sprite pointers at `$07F8`) that native mode changes, which is why the
  MEGA65 has extended sprite pointer registers at `$D06C-$D06E` at all.

- **TI-99/4A**: the only port whose *compiler* had to be debugged before
  the game could be. Nothing packages a TMS9900 compiler, so this is gcc
  4.4.0 with mburkley's patches built from source -- and on Apple Silicon it
  segfaulted on every input, including a one-line `add()`. GCC 4.4 calls
  every generated RTL pattern function through a pointer typed
  `rtx (*)(rtx, ...)`, which only works where variadic and fixed arguments
  share a calling convention. True on x86-64 and on AAPCS64; not true on
  Apple's arm64 ABI, which passes variadic arguments on the stack while the
  callee reads registers -- so every pattern was built from garbage
  operands. One line in `gcc/recog.h` fixes it. The machine then has no
  per-cell colour at all: a single 32-byte table colours *groups of eight
  character codes*, so the port spends character codes to buy colours --
  six 24-code ranges (four suits, wild, and the cursor highlight), budgeted
  across exactly 32 groups. At ~12K it also outgrows the 8K cartridge
  window, so it ships as a two-bank cart whose loader stub -- byte-identical
  in both banks, because switching banks swaps memory out from under the
  program counter -- copies the game into the 32K expansion and runs it
  from there.

- **MSX2**: the same CPU as the Spectrum port and the opposite experience
  of it. Where the Spectrum has to fight attribute clash for colour, the
  V9938 hands over a programmable palette and a blitter, so the cards are
  real pixel art rather than coloured letters. Interrupts are left alone
  and running here -- the BIOS's own handler is what advances the `JIFFY`
  counter `wait_vsync()` waits on, and it is also why R#15 has to be put
  straight back after reading the blitter's busy flag: that handler reads
  status register 0 every frame to acknowledge the VDP interrupt, and
  leaving it pointed elsewhere wedges the machine. See `msx2/README.md`.

- **TRS-80 Model 4**: the data disk. Nothing on a modern machine writes an
  LS-DOS 6 filesystem, so `trs80m4/tools/mkdsk.py` does, and the reference
  it was checked against was LS-DOS itself: FORMAT run in the simulator on
  a blank disk, then compared sector by sector. LS-DOS still caught one
  mistake: `DIR` listed the file and `COPY` copied it, but running it said
  "Record number out of range", because a file's ending record number
  counts its part-filled last sector. The game itself turns interrupts off
  for its whole run, so LS-DOS's own interrupt routines can't change the
  screen mode under it, and still keeps time: the Model 4's clock tick
  latches with interrupts off, and polling port `E0h` for it gives the
  60 Hz the game loop runs on.

- **Coleco ADAM**: the keyboard isn't a port the Z80 can read. It is a
  device on AdamNet, the ADAM's network of 6801 microcontrollers, so the
  game asks EOS for a key and looks for the answer a frame later, never
  waiting on it. The disk images were the other open question: ADAM
  emulators and FujiNet keep a 1K block as two 512-byte sectors laid out
  5:1 around the track, and the milestone 1 test program checked a sum
  over its own three blocks in both MAME (which runs the ADAM's real
  AdamNet firmware) and BMAdam, so both of the layout's cases load whole.
  The EOS entry points came from its programmer's manual and were checked
  against a disassembly of EOS dumped from the emulator's memory.

- **Apple III**: no character ROM. The Apple III keeps its 128
  characters in RAM, normally loaded by SOS from its driver file, so a
  disk that starts without SOS has to load its own. They go in through
  the "screen holes", the eight bytes at the end of each text page row
  that are never shown: with `C0DBh` switched on, the hardware copies the
  holes into the character RAM in each vertical blank, eight characters
  a frame. The other surprise was cc65's: it drops a read whose value
  goes nowhere, even of a `volatile`, and on the Apple III, as on the
  Apple II, a read is how a soft switch is thrown. The first build's font
  never loaded and its keys repeated for ever (the keyboard strobe was
  never cleared) until each such read was stored somewhere.

- **MS-DOS**: the first working build had coloured speckles flickering across
  the screen during CPU turns. That is not a bug — it is **CGA snow**, a
  genuine defect in the IBM CGA card. The 6845 CRTC and the CPU share the
  regen buffer at `B800:0000` with no arbitration, so a CPU write while the
  card is fetching display data costs the CRTC the cycle it needed and puts
  garbage on screen for it. It afflicts the 80-column text modes on real IBM
  CGA; clones fixed it and EGA/VGA never had it. Bit 0 of the status port at
  `0x3DA` is 1 exactly when an access is safe, so every write waits for that
  first -- but only on CGA, since the poll loop costs a great deal and
  `cga_init()` has already worked out whether the machine is EGA or better
  for the blink setting. Worth recording because it is invisible on modern
  hardware: developing against VGA, or a less accurate emulator, would have
  shipped a port that snowed on exactly the machine it is named for. This is
  also the one port that can be checked without looking at it -- DOS can
  write a file, so `make run-smoke` dumps the rendered text buffer and its
  attributes for the host to read, and a layout bug that had slot numbers
  landing on the "YOUR HAND" label was caught that way rather than by eye.

## License

MIT — see [LICENSE](LICENSE). Use it, port it, put it on a real machine.

Two directories vendor third-party code that keeps its own licence, and those
files are not covered by the above: `c64os/inc/` (the C64 OS SDK headers from
[OpCoders-Inc/c64os-dev](https://github.com/OpCoders-Inc/c64os-dev), MIT, see
[`c64os/inc/LICENSE`](c64os/inc/LICENSE)) and `c64os/tools/` (the TMPx
cross-assembler, see [`c64os/tools/LICENSE`](c64os/tools/LICENSE)).

No machine ROMs are included anywhere in this repo — the ports that need one
(CoCo 3, Atari XL/XE, Atari ST, Amiga, MEGA65, Apple Lisa, NeXT, the
TRS-80 Model 4 in an emulator, the Coleco ADAM and the Apple III) expect you to supply your own. The NeXT port also needs NeXTSTEP 3.3 itself, which isn't
included either.
The MSX2 port needs none: openMSX ships the free C-BIOS, which runs it.
