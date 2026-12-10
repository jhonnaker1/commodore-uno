# UNO for the Apple III: a disk that starts by itself (no SOS), built
# with cc65 (`brew install cc65`), as the Commodore and Apple II ports are.
#
#   make        build/uno-apple3.dsk and build/uno-apple3.po, the game
#   make run    the game in BMApple3's simulator, in a web page
#   make m1     build/m1.dsk and build/m1.po, the milestone 1 hardware test
#   make m2     build/m2.dsk, a 25 card hand, to see the hand scroll
#   make m3     build/m3.dsk, the sound test
CC65 ?= cc65
CA65 ?= ca65
LD65 ?= ld65
CFLAGS = -Oirs -t none --cpu 6502 -Isrc

HDRS = $(wildcard src/*.h)

all: build/uno-apple3.dsk build/uno-apple3.po

m1: build/m1.dsk build/m1.po

m2: build/m2.dsk

m3: build/m3.dsk

build:
	mkdir -p build

build/%.s: src/%.c $(HDRS) | build
	$(CC65) $(CFLAGS) -o $@ $<

build/%.o: build/%.s
	$(CA65) --cpu 6502 -o $@ $<

build/%.o: src/%.s | build
	$(CA65) --cpu 6502 -o $@ $<

build/boot.bin: build/boot.o src/boot.cfg
	$(LD65) -C src/boot.cfg -o $@ build/boot.o

HW_OBJ = build/a3hw.o build/a3tone.o
GAME_OBJ = build/main.o build/ui.o build/input.o build/a3sound.o \
           build/cards.o build/game.o build/ai.o $(HW_OBJ)

# crt0.o first: its header is the start of the program, 2000h.
build/uno.bin: build/crt0.o $(GAME_OBJ) src/uno.cfg
	$(LD65) -C src/uno.cfg -o $@ build/crt0.o $(GAME_OBJ) none.lib

build/uno-apple3.dsk build/uno-apple3.po: build/uno-apple3.%: build/boot.bin build/uno.bin tools/mka3.py
	python3 tools/mka3.py build/boot.bin build/uno.bin $@

build/m1.bin: build/crt0.o build/m1.o $(HW_OBJ) src/uno.cfg
	$(LD65) -C src/uno.cfg -o $@ build/crt0.o build/m1.o $(HW_OBJ) none.lib

build/m1.dsk build/m1.po: build/m1.%: build/boot.bin build/m1.bin tools/mka3.py
	python3 tools/mka3.py build/boot.bin build/m1.bin $@

M2_OBJ = build/m2.o build/ui.o build/input.o $(HW_OBJ)

build/m2.bin: build/crt0.o $(M2_OBJ) src/uno.cfg
	$(LD65) -C src/uno.cfg -o $@ build/crt0.o $(M2_OBJ) none.lib

build/m2.dsk: build/boot.bin build/m2.bin tools/mka3.py
	python3 tools/mka3.py build/boot.bin build/m2.bin $@

M3_OBJ = build/m3.o build/a3sound.o $(HW_OBJ)

build/m3.bin: build/crt0.o $(M3_OBJ) src/uno.cfg
	$(LD65) -C src/uno.cfg -o $@ build/crt0.o $(M3_OBJ) none.lib

build/m3.dsk: build/boot.bin build/m3.bin tools/mka3.py
	python3 tools/mka3.py build/boot.bin build/m3.bin $@

# The game in BMApple3's simulator (the user's bare-metal Apple III
# emulator's host build), shown in a web page: a card with the Apple
# III's boot ROM (from MAME's apple3 set) and the disk in drive .D1,
# which the Apple III starts from.
BMAPPLE3 ?= $(HOME)/claude-code/BMApple3
APPLE3ROMS ?= $(HOME)/mame0281-arm64/roms/apple3.zip
PORT ?= 8064
OPEN ?= open
SIM = $(BMAPPLE3)/tools/hostsim/build/bmapple3_sim

run: build/uno-apple3.dsk
	@test -f "$(APPLE3ROMS)" || { echo "make run: no Apple III ROM at $(APPLE3ROMS) (set APPLE3ROMS=/path/to/apple3.zip)"; exit 1; }
	$(MAKE) -s -C $(BMAPPLE3)/tools/hostsim
	rm -rf build/run
	mkdir -p build/run/roms build/run/disks
	unzip -qoj "$(APPLE3ROMS)" apple3.rom -d build/run/roms
	cp build/uno-apple3.dsk build/run/disks/uno.dsk
	(sleep 2; $(OPEN) http://127.0.0.1:$(PORT)/) &
	cd build/run && BMAPPLE3_LIVE=$(PORT) \
	  BMAPPLE3_CMDLINE="root=$(CURDIR)/build/run disk1=./disks/uno.dsk" \
	  "$(SIM)" < /dev/null

clean:
	rm -rf build/*

.PHONY: all m1 m2 m3 run clean
.SECONDARY:
