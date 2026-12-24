/* Ironfall (Unit-X) in Studio-X: its name, its meters, its stress scenes and replays. The game is built from its repo unchanged.
 * SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#else
#define MAKE_DIR(p) mkdir(p, 0777)
#endif
#include "ow_game.h"                          /* Ironfall's */
#include "sx_int.h"

/* nds_main.c is built with ow_step renamed to this, so the run can be read as it is played, recorded and played again */
static ow_game *game;
#define STEP 8
static void put_step(uint8_t o[STEP], const ow_input *in)
{
    o[0] = (uint8_t)in->mx; o[1] = (uint8_t)in->my;
    o[2] = (uint8_t)in->dyaw; o[3] = (uint8_t)(in->dyaw >> 8);
    o[4] = (uint8_t)in->dpitch; o[5] = (uint8_t)(in->dpitch >> 8);
    o[6] = in->buttons; o[7] = 0;
}
static void get_step(const uint8_t o[STEP], ow_input *in)
{
    memset(in, 0, sizeof(*in));
    in->mx = (int8_t)o[0]; in->my = (int8_t)o[1];
    in->dyaw = (int16_t)(o[2] | o[3] << 8); in->dpitch = (int16_t)(o[4] | o[5] << 8);
    in->buttons = o[6];
}
void sx_iron_step(ow_game *g, const ow_input *in);
void sx_iron_step(ow_game *g, const ow_input *in)
{
    static uint32_t number;                              /* its own tick starts over with each run, which a replay can hold */
    const uint8_t *q;
    uint8_t b[STEP];
    ow_input again;
    game = g;
    if (sx_mode() == SX_GIVE) {
        if (!(q = sx_next())) return;
        get_step(q, &again);
        ow_step(g, &again);
        sx_took(NULL, 0);
        return;
    }
    ow_step(g, in);
    put_step(b, in);
    sx_took(b, ++number);
}

/* ---------------------------------------------------------------- replays: the whole run is one plain struct with no pointers */
static const SxFact FACTS[] = { { "Where you are, across", SX_FINE }, { "Height", SX_FINE }, { "Where you are, along", SX_FINE },
    { "Speed", SX_FINE }, { "Targets left", SX_NUMBER }, { "Finished", SX_NUMBER }, { NULL, 0 } };
static void look(int32_t v[SX_FACTS])
{
    int i;
    if (!game) return;
    v[0] = game->p.pos.x; v[1] = game->p.pos.y; v[2] = game->p.pos.z;
    v[3] = ow_speed(game);
    for (i = 0; i < game->n_targets; i++) v[4] += game->targets[i].alive;
    v[5] = game->done;
}
static int run(const uint8_t *step)
{
    ow_input in;
    get_step(step, &in);
    ow_step(game, &in);
    sx_took(NULL, 0);
    return 1;
}
static int into(int frame, SxInput *in) { (void)in; return !game || frame < 10; }
static const char *save_now(uint8_t extra[SX_EXTRA])
{
    static char dir[64];
    char path[96], root[32];
    FILE *f;
    int ok;
    if (!game || !ow_nds_storage(root, sizeof(root))) return NULL;
    memset(extra, 0, SX_EXTRA);
    snprintf(dir, sizeof(dir), "%sironfall-run", root);
    MAKE_DIR(dir);
    snprintf(path, sizeof(path), "%s/run.bin", dir);
    if (!(f = fopen(path, "wb"))) return NULL;
    ok = fwrite(game, sizeof(*game), 1, f) == 1;
    return !fclose(f) && ok ? dir : NULL;
}
static int start_from(const char *dir, const uint8_t extra[SX_EXTRA], int how)
{
    static ow_game g;
    char path[600];
    FILE *f;
    int ok;
    (void)extra; (void)how;
    snprintf(path, sizeof(path), "%.560s/run.bin", dir);
    if (!game || !(f = fopen(path, "rb"))) return 0;
    ok = fread(&g, sizeof(g), 1, f) == 1 && fgetc(f) == EOF;          /* of this very shape, or not at all */
    fclose(f);
    if (!ok || g.n_solids < 0 || g.n_solids > OW_MAX_SOLIDS || g.n_targets < 0 || g.n_targets > OW_MAX_TARGETS) return 0;
    *game = g;
    return 1;
}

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
    .meter = meter, .scene_names = SCENES, .scene = scene,
    .step_bytes = STEP, .steps_a_second = OW_TICK_HZ, .facts = FACTS, .look = look, .run = run, .into = into, .save_now = save_now, .start_from = start_from
};
