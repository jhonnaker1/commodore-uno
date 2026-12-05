# Atari ST/STE build. Needs the vbcc m68k-atari cross-toolchain (vbcc +
# vasm + vlink with the `tos` config); there is no Homebrew package, so see
# README.md for how it was built. Point VBCC at your install:
#   make VBCC=/path/to/vbcc
VBCC ?= $(HOME)/vbcc
# vc shells out to vbccm68k/vasmm68k_mot/vlink by name, so they must be on PATH
VC = VBCC=$(VBCC) PATH=$(VBCC)/bin:$$PATH $(VBCC)/bin/vc +tos
CFLAGS = -O=1023 -DNDEBUG

SRC = src/main.c src/stevid.c src/stesound.c src/steinput.c src/ui_ste.c \
      src/cards.c src/game.c src/ai.c
OUT = build/UNO.TOS

SRC_SMOKE = src/stevid_smoke.c src/stevid.c
OUT_SMOKE = build/SMOKE.TOS

# vc compiles every source in one go, so just rebuild whenever any header
# changes -- notably cards.h, whose Card layout is alignment-critical here.
HDRS = $(wildcard src/*.h)

# Hatari needs a TOS/EmuTOS ROM image; point TOS_ROM at your own.
TOS_ROM ?= $(HOME)/hatari/rom/etos512us.img
HD = build/hd

.PHONY: all smoke run run-smoke clean

all: $(OUT)

smoke: $(OUT_SMOKE)

# build/ isn't in git (a fresh clone has none), so make it first.
build:
	mkdir -p build

$(OUT): $(SRC) $(HDRS) | build
	$(VC) $(CFLAGS) -o $(OUT) $(SRC)

$(OUT_SMOKE): $(SRC_SMOKE) $(HDRS) | build
	$(VC) $(CFLAGS) -o $(OUT_SMOKE) $(SRC_SMOKE)

# Hatari autostarts the program off an emulated GEMDOS drive.
run: all
	@mkdir -p $(HD) && cp $(OUT) $(HD)/
	hatari --machine ste --tos $(TOS_ROM) --harddrive $(HD) \
	       --auto 'C:\UNO.TOS' --confirm-quit false

run-smoke: smoke
	@mkdir -p $(HD) && cp $(OUT_SMOKE) $(HD)/
	hatari --machine ste --tos $(TOS_ROM) --harddrive $(HD) \
	       --auto 'C:\SMOKE.TOS' --confirm-quit false

clean:
	rm -f build/*.TOS build/*.o
	rm -rf $(HD)
