# One game library from one checkout:
#   make -f lib.mk GAME=voxel_x SRC=../../voxel-x OUT=build/games/voxel-x.dll TARGET=win [PROG=bytes]
# GAME is a folder in games/. PROG is the size in bytes of the game's real DSi program (the address of __end__ less
# 0x02000000); without it the app shows an estimate from the PC build and says so.
include games/$(GAME)/game.mk
TARGET ?= win
WIN    ?= i686-w64-mingw32-
SSE    := -msse2 -mfpmath=sse -ffp-contract=off
WARN   := -Wall -Wextra
ifeq ($(TARGET),win)
CC_    := $(WIN)gcc
SIZE_  := $(WIN)size
LINK   := -shared -static -s
else
CC_    := $(CC) -m32 -fPIC -fvisibility=hidden
SIZE_  := size
LINK   := -shared
endif
# PC=1: the game's PC front end instead, against the stand-in PC in pc/, for the games that name one (PC_SRC)
ifeq ($(PC),1)
GAME_SRC    := $(PC_SRC)
GAME_FLAGS  := $(PC_FLAGS)
FRONT       := $(PC_FRONT)
FRONT_FLAGS := $(PC_FRONT_FLAGS) -Ipc
STAND_IN    := sx_pc sx_gl
else
STAND_IN    := sx_ds sx_gx
endif
DIR     := build/$(TARGET)/$(basename $(notdir $(OUT)))
STAND_H := sx_api.h nds/nds.h nds/fat.h nds/sx_int.h nds/sx_heap.h
GAME_H  := $(wildcard $(SRC)/*/*.h) $(wildcard $(SRC)/*/*/*.h)
PC_H    := $(wildcard pc/*.h) $(wildcard pc/*/*.h)
OBJ     := $(patsubst $(SRC)/%.c,$(DIR)/src/%.o,$(GAME_SRC))

ifeq ($(GAME_SRC),)
$(OUT): ;
.PHONY: $(OUT)
else
$(OUT): lib.mk $(OBJ) $(DIR)/game.o $(DIR)/sx_run.o $(DIR)/sx_play.o $(STAND_IN:%=$(DIR)/%.o)
	@mkdir -p $(dir $@)
	$(CC_) $(LINK) $(filter %.o,$^) -o $@ -lm
# the game's own code: warnings are its own repo's business
$(DIR)/src/%.o: $(SRC)/%.c $(GAME_H) $(STAND_H) $(PC_H) games/$(GAME)/game.mk
	@mkdir -p $(dir $@)
	$(CC_) $(GAME_FLAGS) -w -O2 $(SSE) $(if $(filter $(FRONT),$<),$(FRONT_FLAGS)) -Inds -I$(SRC)/ow-core -include nds/sx_heap.h $(if $(filter $(TICK),$<),$(TICK_FLAGS)) -c $< -o $@
$(DIR)/game.o: games/$(GAME)/game.c $(GAME_H) $(STAND_H)
	@mkdir -p $(dir $@)
	$(CC_) $(GAME_FLAGS) $(WARN) -O2 $(SSE) -DSX_GAME_VERSION='"$(GAME_VERSION)"' -Inds -I$(SRC) -I$(SRC)/ow-core -c $< -o $@
$(DIR)/sx_gx.o $(DIR)/sx_play.o $(DIR)/sx_run.o: $(DIR)/%.o: nds/%.c $(STAND_H)
	@mkdir -p $(dir $@)
	$(CC_) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -c $< -o $@
$(DIR)/sx_pc.o $(DIR)/sx_gl.o: $(DIR)/%.o: pc/%.c $(STAND_H) $(PC_H)
	@mkdir -p $(dir $@)
	$(CC_) -std=gnu99 $(WARN) $(if $(findstring sx_gl,$<),-O3,-O2) $(SSE) -Ipc -Inds -c $< -o $@
$(DIR)/sx_ds.o: nds/sx_ds.c $(STAND_H) $(OBJ)
	@if [ -n "$(PROG)" ]; then n="$(PROG)"; m=1; else n=`sh tools/pc_program_size.sh $(SIZE_) $(OBJ)`; m=0; fi; \
	echo "$(OUT): program $$n bytes, measured $$m"; \
	$(CC_) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -I$(SRC)/ow-core -DSX_PROG_BYTES=$$n -DSX_PROG_MEASURED=$$m -c nds/sx_ds.c -o $@
endif
