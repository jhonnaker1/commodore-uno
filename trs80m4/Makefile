# UNO for the TRS-80 Model 4 (and 4D and 4P): a /CMD program for LS-DOS 6,
# built with SDCC (`brew install sdcc`), as the MSX2 port is.
#
#   make        build/UNO.CMD, the game
#   make m1     build/M1.CMD, the milestone 1 hardware test
#   make m3     build/M3.CMD, the milestone 3 sound calibration
#   make disk   build/uno-trs80m4.dsk, an LS-DOS data disk with UNO on it
#   make run    the game in BMTRS80's simulator, in a web page
SDCC ?= sdcc
CFLAGS = -mz80 --std-c99 --opt-code-speed -Isrc
CODE_LOC = 0x3000
DATA_LOC = 0x8000
LDFLAGS = -mz80 --no-std-crt0 --code-loc $(CODE_LOC) --data-loc $(DATA_LOC)

GAME_OBJ = build/main.rel build/ui.rel build/input.rel build/m4hw.rel \
           build/m4sound.rel build/tone.rel build/cards.rel build/game.rel \
           build/ai.rel

# Every object depends on every header: few enough that rebuilding them
# all costs nothing, and a missed dependency leaves a stale object.
HDRS = $(wildcard src/*.h)

all: build/UNO.CMD

disk: build/uno-trs80m4.dsk

m1: build/M1.CMD

m3: build/M3.CMD

build/%.rel: src/%.s
	sdasz80 -o $@ $<

build/%.rel: src/%.c $(HDRS)
	$(SDCC) $(CFLAGS) -c $< -o $@

# crt0.rel first: it puts `init` at the start of _CODE, 0x3000.
build/uno.ihx: build/crt0.rel $(GAME_OBJ)
	$(SDCC) $(LDFLAGS) build/crt0.rel $(GAME_OBJ) -o $@

build/m1.ihx: build/crt0.rel build/m1.rel
	$(SDCC) $(LDFLAGS) build/crt0.rel build/m1.rel -o $@

build/UNO.CMD: build/uno.ihx tools/mkcmd.py
	python3 tools/mkcmd.py $< $@ $(CODE_LOC)

M3_OBJ = build/m3.rel build/m4sound.rel build/tone.rel build/m4hw.rel

build/m3.ihx: build/crt0.rel $(M3_OBJ)
	$(SDCC) $(LDFLAGS) build/crt0.rel $(M3_OBJ) -o $@

build/M3.CMD: build/m3.ihx tools/mkcmd.py
	python3 tools/mkcmd.py $< $@ $(CODE_LOC)

build/M1.CMD: build/m1.ihx tools/mkcmd.py
	python3 tools/mkcmd.py $< $@ $(CODE_LOC)

build/uno-trs80m4.dsk: build/UNO.CMD tools/mkdsk.py
	python3 tools/mkdsk.py $< $@

# `make run` plays it in BMTRS80's host simulator (SDLTRS inside), in real
# time in a web page: http://127.0.0.1:$(PORT)/. Its SD card is build/run:
# Tandy's Model 4 ROM out of MAME's trs80m3.zip, LS-DOS 6.3.1 in drive :0
# (Tim Mann's ld4-631.zip, which BMTRS80's tests fetch into its cache),
# and the UNO disk in drive :1. tools/autostart.py answers LS-DOS's date
# and time and types UNO, so the game comes up on its own in about 20
# seconds. BREAK (Esc) goes back to LS-DOS; Ctrl+C here stops it.
BMTRS80 ?= $(HOME)/claude-code/BMTRS80
TRS80ROMS ?= $(HOME)/mame0281-arm64/roms/trs80m3.zip
LSDOS ?= $(HOME)/.cache/bmtrs80/ld4-631.zip
PORT ?= 8070
OPEN ?= open
SIM = $(BMTRS80)/tools/hostsim/build/bmtrs80_sim

run: build/uno-trs80m4.dsk tools/autostart.py
	$(MAKE) -s -C $(BMTRS80)/tools/hostsim
	rm -rf build/run
	mkdir -p build/run/roms build/run/disks
	unzip -qoj "$(TRS80ROMS)" -x '*/*' -d build/run/roms
	unzip -qo "$(LSDOS)" ld4-631.dsk -d build/run/disks
	chmod u+w build/run/disks/ld4-631.dsk
	cp build/uno-trs80m4.dsk build/run/disks/uno.dsk
	printf 'model = 4\nromfile3 = ./roms/model3.rom\ndiskdir = ./disks/\ndisk0 = ./disks/ld4-631.dsk\ndisk1 = ./disks/uno.dsk\n' > build/run/bmtrs80.t8c
	(sleep 2; $(OPEN) http://127.0.0.1:$(PORT)/) &
	python3 tools/autostart.py $(PORT) &
	cd build/run && BMTRS80_LIVE=$(PORT) BMTRS80_CMDLINE="root=$(CURDIR)/build/run" \
	  "$(SIM)" < /dev/null

clean:
	rm -f build/*.rel build/*.ihx build/*.lk build/*.map build/*.noi \
	      build/*.lst build/*.sym build/*.asm build/*.CMD \
	      build/*.dsk
	rm -rf build/run

.PHONY: all m1 m3 disk run clean
