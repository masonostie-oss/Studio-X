# Voxel X: how to build its DSi front end for Studio-X. SRC is a checkout of the Voxel-X repo.
GAME_SRC     := $(wildcard $(SRC)/core/*.c) $(wildcard $(SRC)/ow-core/*.c) $(wildcard $(SRC)/app/*.c) $(SRC)/plat/ds/main.c
GAME_VERSION := $(shell sed -n 's/^.define VERSION "\(.*\)"/\1/p' $(SRC)/app/app.c)
# as in its Makefile.ds: one machine's limits, the DSi's (ow_limits.h; from 2.0.1 on). But for NUMBERS_LIVE: core/numbers.h's
# numbers can change while it runs (older versions have no such list, and nothing changes in them); app_scene goes through
# game.c so the world it draws can be read
GAME_FLAGS   := -std=gnu2x -DLIGHT_Q=8192 -DNUMBERS_LIVE -DOW_ONE_MACHINE=OW_DSI
FRONT_FLAGS  := -Dapp_scene=sx_voxel_scene
FRONT        := $(SRC)/plat/ds/main.c
# the tick goes through game.c too, for replays
TICK_FLAGS   := -Dsim_step=sx_voxel_step
TICK         := $(SRC)/core/stats.c
# the PC version, next to it: its own front end and settings, as in its Makefile, where its card is told to it by game.c
PC_FRONT     := $(wildcard $(SRC)/plat/win/main.c)
PC_SRC       := $(if $(PC_FRONT),$(filter-out $(SRC)/plat/%,$(GAME_SRC)) $(PC_FRONT))
PC_FLAGS     := -std=gnu99 -DNUMBERS_LIVE -DSX_PC
PC_FRONT_FLAGS := -Dapp_scene=sx_voxel_scene -Dapp_init=sx_voxel_init
