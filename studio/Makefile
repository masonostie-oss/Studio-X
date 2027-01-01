# Studio-X.exe and the games it opens.
#   make test       the stand-in DSi, the app's screens, scenes, replays and bugs, checked without a window
#   make windows    build/Studio-X.exe and build/games/*.dll (MinGW, 32-bit, so sizes match the DSi's)
#   tools/heavy.sh  a game's heavy scenes against the DSi's limits, for the game's own GitHub checks
#   make shots      the same checks, and pictures of the app's own screens in build/shots
# LIBS lists what to build, one word each: library=game:checkout[:size of the real DSi program in bytes]. game is a folder
# in games/; the same game can be listed more than once, for the before and after.
LIBS     ?= voxel-x=voxel_x:../../voxel-x ironfall=ironfall:../../unit-x
WIN      ?= i686-w64-mingw32-
B        := build
OWDIR    := ../ow-core
SSE      := -msse2 -mfpmath=sse -ffp-contract=off
WARN     := -Wall -Wextra
TOOLF    := -std=c99 $(WARN) -O2 $(SSE) -I$(OWDIR)

APP_SRC  := $(filter-out app/win_main.c,$(wildcard app/*.c)) $(addprefix $(OWDIR)/,ow_canvas.c ow_ui.c ow_kv.c ow_replay.c ow_crc.c ow_log.c)
APP_H    := $(wildcard app/*.h) sx_api.h $(wildcard $(OWDIR)/*.h)
STAND    := nds/sx_run.c nds/sx_ds.c nds/sx_gx.c nds/sx_play.c
STAND_H  := sx_api.h nds/nds.h nds/fat.h nds/sx_int.h nds/sx_heap.h

all: test

# $(1) library=game:checkout[:size], $(2) target, $(3) ending
name_of   = $(firstword $(subst =, ,$(1)))
part_of   = $(word $(2),$(subst :, ,$(word 2,$(subst =, ,$(1)))))
define lib_rule
.PHONY: $(2)-$(call name_of,$(1))
$(2)-$(call name_of,$(1)):
	+@$(MAKE) --no-print-directory -f lib.mk TARGET=$(2) GAME=$(call part_of,$(1),1) SRC=$(call part_of,$(1),2) PROG=$(call part_of,$(1),3) \
	    WIN=$(WIN) OUT=$(B)/$(if $(filter win,$(2)),games,host)/$(call name_of,$(1)).$(3)
	+@$(MAKE) --no-print-directory -f lib.mk TARGET=$(2) GAME=$(call part_of,$(1),1) SRC=$(call part_of,$(1),2) PC=1 \
	    WIN=$(WIN) OUT=$(B)/$(if $(filter win,$(2)),games,host)/$(call name_of,$(1))-pc.$(3)
endef
$(foreach l,$(LIBS),$(eval $(call lib_rule,$(l),win,dll)))
$(foreach l,$(LIBS),$(eval $(call lib_rule,$(l),host,so)))
NAMES := $(foreach l,$(LIBS),$(call name_of,$(l)))

windows: $(B)/Studio-X.exe $(addprefix win-,$(NAMES))
# the exe always sits at its own fixed place, so its own memory covers the address of the DSi's registers (app/win_main.c)
$(B)/Studio-X.exe: app/win_main.c $(APP_SRC) $(APP_H) $(wildcard $(OWDIR)/plat/ow_win*)
	@mkdir -p $(B)
	$(WIN)gcc $(TOOLF) -mwindows -static -s -Wl,--disable-dynamicbase -Wl,--image-base,0x03C00000 \
	    app/win_main.c $(APP_SRC) $(OWDIR)/plat/ow_win.c $(OWDIR)/plat/ow_win_audio.c -o $@ \
	    -lopengl32 -lgdi32 -luser32 -lshell32 -lwinmm

# ---- checks, on Linux
$(B)/test_gx: tests/test_gx.c $(STAND) $(STAND_H)
	@mkdir -p $(B)
	$(CC) -std=gnu99 $(WARN) -O2 $(SSE) -Inds -I$(OWDIR) tests/test_gx.c $(STAND) -o $@
$(B)/test_studio $(B)/test_play $(B)/test_numbers $(B)/test_pair $(B)/heavy_scenes: $(B)/%: tests/%.c tests/host.h $(APP_SRC) $(APP_H)
	@mkdir -p $(B)
	$(CC) -m32 $(TOOLF) -D_GNU_SOURCE $< $(APP_SRC) -o $@ -ldl
TESTS := $(B)/test_studio $(B)/test_play $(B)/test_numbers $(B)/test_pair

# each on its own, so -j runs them side by side
test: $(TESTS:$(B)/%=test-%) test-gx
shots: $(TESTS:$(B)/%=shots-%) test-gx
test-gx: $(B)/test_gx
	$(B)/test_gx
$(TESTS:$(B)/%=test-%): test-%: $(B)/% $(addprefix host-,$(NAMES))
	$< $(B)/host
$(TESTS:$(B)/%=shots-%): shots-%: $(B)/% $(addprefix host-,$(NAMES))
	@mkdir -p $(B)/shots
	$< $(B)/host $(B)/shots

.PHONY: all test windows shots test-gx $(TESTS:$(B)/%=test-%) $(TESTS:$(B)/%=shots-%)
