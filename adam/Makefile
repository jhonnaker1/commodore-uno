# UNO for the Coleco ADAM: a bootable disk and data pack, built with
# SDCC (`brew install sdcc`), as the MSX2 and TRS-80 ports are.
#
#   make        build/uno-adam.dsk and build/uno-adam.ddp, the game on a
#               disk and a data pack
#   make run    the game in BMAdam's simulator, in a web page
#   make m1     build/m1.dsk and build/m1.ddp, the milestone 1 hardware test
#   make m2     build/m2.dsk, a 25 card hand, to see the hand scroll
#   make m3     build/m3.dsk, the sound test
SDCC ?= sdcc
CFLAGS = -mz80 --std-c99 --opt-code-speed -Isrc
CODE_LOC = 0x0100
DATA_LOC = 0x8000
LDFLAGS = -mz80 --no-std-crt0 --code-loc $(CODE_LOC) --data-loc $(DATA_LOC)

GAME_OBJ = build/main.rel build/ui.rel build/input.rel build/adamhw.rel \
           build/adamsound.rel build/vdp.rel build/eos.rel build/cards.rel \
           build/game.rel build/ai.rel

# Every object depends on every header: few enough that rebuilding them
# all costs nothing, and a missed dependency leaves a stale object.
HDRS = $(wildcard src/*.h)

all: build/uno-adam.dsk build/uno-adam.ddp

m1: build/m1.dsk build/m1.ddp

m2: build/m2.dsk

m3: build/m3.dsk

build:
	mkdir -p build

build/%.rel: src/%.s | build
	sdasz80 -o $@ $<

build/%.rel: src/%.c $(HDRS) | build
	$(SDCC) $(CFLAGS) -c $< -o $@

# The boot block: block 0, which EOS loads at C800h.
build/boot.ihx: build/boot.rel
	$(SDCC) -mz80 --no-std-crt0 --code-loc 0xC800 --data-loc 0xCC00 $< -o $@

# crt0.rel first: its header is the start of _CODE, 0100h.
build/uno.ihx: build/crt0.rel $(GAME_OBJ)
	$(SDCC) $(LDFLAGS) $^ -o $@

build/uno-adam.dsk build/uno-adam.ddp: build/uno-adam.%: build/boot.ihx build/uno.ihx tools/mkadam.py
	python3 tools/mkadam.py build/boot.ihx build/uno.ihx $@

build/m1.ihx: build/crt0.rel build/m1.rel build/eos.rel
	$(SDCC) $(LDFLAGS) $^ -o $@

build/m1.dsk build/m1.ddp: build/m1.%: build/boot.ihx build/m1.ihx tools/mkadam.py
	python3 tools/mkadam.py build/boot.ihx build/m1.ihx $@

M2_OBJ = build/m2.rel build/ui.rel build/input.rel build/adamhw.rel \
         build/vdp.rel build/eos.rel

build/m2.ihx: build/crt0.rel $(M2_OBJ)
	$(SDCC) $(LDFLAGS) $^ -o $@

build/m2.dsk: build/boot.ihx build/m2.ihx tools/mkadam.py
	python3 tools/mkadam.py build/boot.ihx build/m2.ihx $@

M3_OBJ = build/m3.rel build/adamsound.rel build/adamhw.rel build/vdp.rel \
         build/eos.rel

build/m3.ihx: build/crt0.rel $(M3_OBJ)
	$(SDCC) $(LDFLAGS) $^ -o $@

build/m3.dsk: build/boot.ihx build/m3.ihx tools/mkadam.py
	python3 tools/mkadam.py build/boot.ihx build/m3.ihx $@

# The game in BMAdam's simulator (the user's bare-metal ADAM emulator's
# host build), shown in a web page: a card with the ADAM's ROMs (MAME's
# adam set) and the disk in drive 1, which the ADAM starts from.
BMADAM ?= $(HOME)/claude-code/BMAdam
ADAMROMS ?= $(HOME)/mame0281-arm64/roms/adam.zip
PORT ?= 8064
OPEN ?= open
SIM = $(BMADAM)/tools/hostsim/build/bmadam_sim

run: build/uno-adam.dsk
	@test -f "$(ADAMROMS)" || { echo "make run: no ADAM ROMs at $(ADAMROMS) (set ADAMROMS=/path/to/adam.zip)"; exit 1; }
	$(MAKE) -s -C $(BMADAM)/tools/hostsim
	rm -rf build/run
	mkdir -p build/run/roms build/run/disks
	unzip -qoj "$(ADAMROMS)" -d build/run/roms
	cp build/uno-adam.dsk build/run/disks/uno.dsk
	(sleep 2; $(OPEN) http://127.0.0.1:$(PORT)/) &
	cd build/run && BMADAM_LIVE=$(PORT) \
	  BMADAM_CMDLINE="root=$(CURDIR)/build/run disk1=./disks/uno.dsk" \
	  "$(SIM)" < /dev/null

clean:
	rm -rf build/*

.PHONY: all m1 m2 m3 run clean
