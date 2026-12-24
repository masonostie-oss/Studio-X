/* Ironfall (Unit-X) in Studio-X: its name, its meters and its stress scenes. The game is built from its repo unchanged.
 * SPDX-License-Identifier: MIT */
#include <string.h>
#include "ow_game.h"                          /* Ironfall's */
#include "sx_int.h"

/* nds_main.c is built with ow_step renamed to this, so the run can be read as it is played */
static ow_game *game;
void sx_iron_step(ow_game *g, const ow_input *in);
void sx_iron_step(ow_game *g, const ow_input *in) { game = g; ow_step(g, in); }

static int meter(int i, SxMeter *m)
{
    if (!game || i > 1) return 0;
    m->unit = "";
    m->name = i ? "Targets in the room" : "Boxes in the room";
    m->used = (uint32_t)(i ? game->n_targets : game->n_solids);
    m->max = i ? OW_MAX_TARGETS : OW_MAX_SOLIDS;
    return 1;
}

static const char *const SCENES[] = { "Turning round the room", "Running the floor", "Up in a corner", "Every target slot full", NULL };
enum { TURN, RUN, CORNER, FULL };

static int scene(int i, int frame, SxInput *in)
{
    if (i < 0) return !game || frame < 10;               /* it starts in the room, once its first step has run */
    if (!game || frame >= 360) return 0;
    if (!frame) ow_init_gauntlet(game);
    if (i == RUN) in->keys = SX_UP | (frame % 60 < 4 ? SX_R : 0) | (frame % 90 > 60 ? SX_B : 0);
    if (i == RUN) game->p.yaw = (uint16_t)(frame * 90);
    if (i == TURN || i == FULL) game->p.yaw = (uint16_t)(frame * 65536 / 360);
    if (i == CORNER) {
        game->p.pos.x = game->p.pos.z = -31 * FX_ONE;
        game->p.pos.y = 17 * FX_ONE;
        game->p.vel.y = 0;
        game->p.yaw = (uint16_t)(8192 + fx_sin((uint16_t)(frame * 182)));
        game->p.pitch = (uint16_t)-5000;
    }
    if (i == FULL && !frame) while (game->n_targets < OW_MAX_TARGETS) {
        ow_target *t = &game->targets[game->n_targets];
        *t = game->targets[0];
        t->pos.x += (game->n_targets - 6) * 6 * FX_ONE;
        t->alive = 1;
        game->n_targets++;
    }
    return 2;
}

const SxGameInfo sx_info = {
    .name = "Ironfall", .version = SX_GAME_VERSION, .about = "Unit-X: run the walls, clear the room", .cover = 60,
    .meter = meter, .scene_names = SCENES, .scene = scene
};
