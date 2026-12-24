# Studio-X.exe and the games it opens.
#   make test       the stand-in DSi and the app's screens, checked without a window
#   make windows    build/Studio-X.exe and build/games/voxel-x.dll (MinGW, 32-bit, so sizes match the DSi's)
#   make shots      pictures of the app's own screens, in build/shots
# VOXEL is a checkout of the Voxel-X repo, any branch. DSI_PROG is the size in bytes of the real DSi program (the
# address of __end__ less 0x02000000); without it the app shows an estimate from the PC build and says so.
VOXEL    ?= ../../voxel-x
DSI_PROG ?=
WIN      ?= i686-w64-mingw32-
B        := build
OWDIR    := ../ow-core
SSE      := -msse2 -mfpmath=sse -ffp-contract=off
WARN     := -Wall -Wextra
TOOLF    := -std=c99 $(WARN) -O2 $(SSE) -I$(OWDIR)

APP_SRC  := app/studio.c $(OWDIR)/ow_canvas.c $(OWDIR)/ow_ui.c
APP_H    := app/studio.h sx_api.h $(OWDIR)/ow_canvas.h $(OWDIR)/ow_ui.h
STAND    := nds/sx_ds.c nds/sx_gx.c
STAND_H  := sx_api.h nds/nds.h nds/fat.h nds/sx_int.h nds/sx_heap.h

all: test

# ---- Voxel X: its DSi front end and the code behind it, straight from its repo
VX_SRC   := $(wildcard $(VOXEL)/core/*.c) $(wildcard $(VOXEL)/ow-core/*.c) $(wildcard $(VOXEL)/app/*.c) $(VOXEL)/plat/ds/main.c
VX_H     := $(wildcard $(VOXEL)/core/*.h) $(wildcard $(VOXEL)/ow-core/*.h) $(wildcard $(VOXEL)/app/*.h)
VX_VER   := $(shell sed -n 's/^.define VERSION "\(.*\)"/\1/p' $(VOXEL)/app/app.c)
VX_NAMES := $(patsubst $(VOXEL)/%.c,vx/%.o,$(VX_SRC))
# as in Voxel-X's Makefile.ds, less what only the ARM compiler knows
VX_FLAGS := -std=gnu2x $(WARN) -Wno-format-truncation -Wno-unused-parameter -O2 $(SSE) -DLIGHT_Q=8192 \
            -Inds -I$(VOXEL)/ow-core -include nds/sx_heap.h

# one set of rules a target: win (the .dll) and host (the same game for the checks)
define game_rules
$(B)/$(1)/vx/%.o: $(VOXEL)/%.c $(VX_H) $(STAND_H)
	@mkdir -p $$(dir $$@)
	$(2) $(VX_FLAGS) $$(if $$(findstring plat/ds,$$<),-Dapp_scene=sx_voxel_scene) -c $$< -o $$@
$(B)/$(1)/voxel_x.o: games/voxel_x.c $(VX_H) $(STAND_H)
	@mkdir -p $$(dir $$@)
	$(2) -std=gnu2x $(WARN) -O2 $(SSE) -DSX_GAME_VERSION='"$(VX_VER)"' -Inds -I$(VOXEL) -I$(VOXEL)/ow-core -c $$< -o $$@
$(B)/$(1)/sx_gx.o: nds/sx_gx.c $(STAND_H)
	@mkdir -p $$(dir $$@)
	$(2) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -c $$< -o $$@
$(B)/$(1)/sx_ds.o: nds/sx_ds.c $(STAND_H) $(addprefix $(B)/$(1)/,$(VX_NAMES))
	@if [ -n "$(DSI_PROG)" ]; then n="$(DSI_PROG)"; m=1; \
	else n=`sh tools/pc_program_size.sh $(3) $(addprefix $(B)/$(1)/,$(VX_NAMES))`; m=0; fi; \
	echo "program: $$$$n bytes, measured: $$$$m"; \
	$(2) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -I$(VOXEL)/ow-core -DSX_PROG_BYTES=$$$$n -DSX_PROG_MEASURED=$$$$m -c nds/sx_ds.c -o $$@
endef
$(eval $(call game_rules,win,$(WIN)gcc,$(WIN)size))
$(eval $(call game_rules,host,$(CC) -m32 -fPIC -fvisibility=hidden,size))
GAME_O   := $(VX_NAMES) voxel_x.o sx_gx.o sx_ds.o

windows: $(B)/Studio-X.exe $(B)/games/voxel-x.dll
$(B)/games/voxel-x.dll: $(addprefix $(B)/win/,$(GAME_O))
	@mkdir -p $(dir $@)
	$(WIN)gcc -shared -static -s $^ -o $@
# the exe always sits at its own fixed place, so its own memory covers the address of the DSi's registers (app/win_main.c)
$(B)/Studio-X.exe: app/win_main.c $(APP_SRC) $(APP_H) $(wildcard $(OWDIR)/plat/ow_win*)
	@mkdir -p $(B)
	$(WIN)gcc $(TOOLF) -mwindows -static -s -Wl,--disable-dynamicbase -Wl,--image-base,0x03C00000 \
	    app/win_main.c $(APP_SRC) $(OWDIR)/plat/ow_win.c $(OWDIR)/plat/ow_win_audio.c -o $@ \
	    -lopengl32 -lgdi32 -luser32 -lshell32 -lwinmm

# ---- checks, on Linux
$(B)/host/voxel-x.so: $(addprefix $(B)/host/,$(GAME_O))
	$(CC) -m32 -shared $^ -o $@
$(B)/test_gx: tests/test_gx.c $(STAND) $(STAND_H)
	@mkdir -p $(B)
	$(CC) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -I$(OWDIR) tests/test_gx.c $(STAND) -o $@
$(B)/test_studio: tests/test_studio.c $(APP_SRC) $(APP_H)
	@mkdir -p $(B)
	$(CC) -m32 $(TOOLF) -D_GNU_SOURCE tests/test_studio.c $(APP_SRC) -o $@ -ldl

test: $(B)/test_gx $(B)/test_studio $(B)/host/voxel-x.so
	$(B)/test_gx
	$(B)/test_studio $(B)/host/voxel-x.so

shots: $(B)/test_studio $(B)/host/voxel-x.so
	@mkdir -p $(B)/shots
	$(B)/test_studio $(B)/host/voxel-x.so $(B)/shots

.PHONY: all test windows shots
