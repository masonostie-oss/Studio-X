# Ironfall: how to build its DSi front end for Studio-X. SRC is a checkout of the Unit-X repo.
GAME_SRC     := $(SRC)/core/ow_game.c $(SRC)/ow-core/ow_fx.c $(SRC)/ow-core/ow_crc.c $(SRC)/nds/nds_main.c $(wildcard $(SRC)/ow-core/ow_fxmath.c)
GAME_VERSION := prototype
# as in its Makefile.ds; ow_step goes through game.c so the run can be read
GAME_FLAGS   := -std=gnu11 -I$(SRC)/core
FRONT_FLAGS  := -Dow_step=sx_iron_step
FRONT        := $(SRC)/nds/nds_main.c
