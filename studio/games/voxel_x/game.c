/* Voxel X in Studio-X: its name, its own meters, its pictures, its stress scenes, replays, scenes to jump to and its saved
 * worlds. The game itself is built from its repo unchanged; this file only reads, but for scenes and replays, which run on
 * a scratch copy, the save a recording starts from, which is the game's own, and the numbers the player changes, in memory only.
 * SPDX-License-Identifier: MIT */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MAKE_DIR(p) mkdir(p, 0777)
#endif
#include "app/app.h"                          /* Voxel X's */
#include "core/sim_int.h"
#include "sx_int.h"

/* 2.0.1 keeps each player in a record of their own, and its limits in a list; before it there was one player, in the Sim */
#ifdef PEOPLE_MAX
#define YOU(s)  (&(s)->who[0])
#define CREATURE_MAX ow_most_creatures
#define VEHICLE_MAX  ow_most_vehicles
#else
#define YOU(s)  (s)
#endif

/* plat/ds/main.c is built with app_scene renamed to this, so the world it draws can be read without asking twice */
static World *world;
static int in_game;
/* the game's own save and how it hears that edited land is leaving memory, as it set them when it opened its first world */
static Save *app_save;
static void (*app_leaving)(void *, const Column *);
void sx_voxel_scene(Scene *s);
void sx_voxel_scene(Scene *s)
{
    app_scene(s);
    if (s->w) world = s->w;
    in_game = s->draw3d;
#ifdef SX_PC
    in_game = in_game && s->w->save;          /* the scene behind its menus is a world too, never a saved one */
#endif
    if (in_game && world->save && !app_save) { app_save = world->save; app_leaving = world->checkpoint; }
}

#ifdef SX_PC
/* its PC version keeps its worlds next to the .exe: here that is its own scratch card */
void sx_voxel_init(const Platform *p);
void sx_voxel_init(const Platform *p)
{
    Platform q = *p;
    snprintf(q.data_dir, sizeof(q.data_dir), "%svoxel-x", sx_card);
    MAKE_DIR(q.data_dir);
    app_init(&q);
#ifdef GAME_LIMITS
    sim_machine = OW_DSI;                       /* Voxel X 2.1: a PC keeps more land alive. Side by side with the DSi it plays by the DSi's list */
#endif
}
#endif

static int meter(int i, SxMeter *m)
{
    if (i || !world || world->chunks_total <= 0) return 0;
    m->name = "Ground shapes";                /* the pool every section's mesh is cut from */
    m->unit = "pieces";
    m->used = (uint32_t)(world->chunks_total - world->chunks_free);
    m->max = (uint32_t)world->chunks_total;
    return 1;
}

/* ---------------------------------------------------------------- pictures */
static int tex_count(void) { return T_COUNT + I_END - I_STICK; }

static void tex_label(int t, char *out, int n)
{
    static const char *const SIDE[6] = { "side", "side", "top", "bottom", "front", "front" };
    int b, f;
    for (b = 1; b < STATE_MAX; b++) for (f = 0; f < 6; f++) if (BLOCKS[b].name && BLOCKS[b].tex[f] == t) {
        int x0 = BLOCKS[b].tex[0];                      /* Voxel X 1.3.1 widened tex to 16 bits: read it by value */
        int all = BLOCKS[b].tex[1] == x0 && BLOCKS[b].tex[2] == x0 && BLOCKS[b].tex[3] == x0 && BLOCKS[b].tex[4] == x0
               && BLOCKS[b].tex[5] == x0;
        snprintf(out, (size_t)n, all ? "%.28s" : "%.28s (%s)", BLOCKS[b].name, SIDE[f]);
        return;
    }
    snprintf(out, (size_t)n, "Texture %d", t);
}

static int tex_get(int i, SxTex *t)
{
    int w, h;
    if (i < 0 || i >= tex_count()) return 0;
    memset(t, 0, sizeof(*t));
    t->w = t->h = 16;
    if (i < T_COUNT) {
        tex_label(i, t->name, sizeof(t->name));
        tex_generate(i, t->pc);
        if (tint_kind(i)) t->tint = tint_plain(i);
    } else {
        const ItemInfo *it = item_info((item_t)(I_STICK + i - T_COUNT));
        snprintf(t->name, sizeof(t->name), "%.38s", it && it->name ? it->name : "Item");
        item_icon((item_t)(I_STICK + i - T_COUNT), t->pc);
    }
    /* gfx_setup makes the block textures first and the item pictures next, so texture names run in the same order */
#ifdef SX_PC
    (void)w; (void)h;
#else
    t->has_dsi = sx_gx_texture(i + 1, SX_TEX_SIDE, t->dsi, &w, &h, &t->dsi_bytes, &t->dsi_pal_bytes, &t->dsi_format)
                 && w == t->w && h == t->h;
#endif
    return 1;
}

/* ---------------------------------------------------------------- the stress test */
static const char *const SCENES[] = { "Turning at the start", "High over the trees", "Sprinting into new land", "24 creatures close by",
                                      "Thunderstorm at night", "30 TNT going off", "Down in the Ashlands", NULL };
enum { TURN, HIGH, SPRINT, CROWD, STORM, BOOM, NETHER };
#define STRESS_SEED 20261224u

/* the highest block at x, z that isn't air, -1 if the land isn't in yet */
static int ground(int32_t x, int32_t z)
{
    int y;
    if (!world_column(world, x >> 4, z >> 4) || !world_column(world, x >> 4, z >> 4)->loaded) return -1;
    for (y = WORLD_H - 1; y > 0 && world_get(world, x, y, z) == B_AIR; y--) ;
    return y;
}
static void stand(Sim *s, fx32 x, fx32 y, fx32 z)
{
    YOU(s)->pl.x = x; YOU(s)->pl.y = y; YOU(s)->pl.z = z;
    YOU(s)->pl.vx = YOU(s)->pl.vy = YOU(s)->pl.vz = 0;
    YOU(s)->fall_top = y;
}

/* from the title into any world, with the buttons, in a fixed shuffle, so a new menu layout doesn't matter; then the
 * world is made over from one seed, so every version is tested on the same land */
#ifdef SX_PC
/* the PC's menus by the mouse: Play, Create a world, then Create world at the bottom right; or Create where 1.1 has it,
 * which is where 1.9.8 has Quit on the title */
static int into(int frame, SxInput *in)
{
    static const int16_t AT[][2] = { { 256, 148 }, { 130, 66 }, { 470, 352 }, { 256, 148 }, { 256, GEN_VERSION < 12 ? 295 : 148 } };
    const int16_t *p = AT[frame / 16 % 5];
    if (in_game && world) return 0;
    in->touch_x = p[0]; in->touch_y = p[1];
    if (frame % 16 >= 6 && frame % 16 < 9) in->keys = SX_TOUCH;
    return 1;
}
#else
static int into(int frame, SxInput *in)
{
    static uint32_t r;
    static int downs, t;
    if (!frame) { r = 7; downs = t = 0; }
    if (in_game && world) return 0;
    if (t == 0) { r = r * 1103515245u + 12345u; downs = (int)(r >> 16 & 7); }
    if (t < downs * 5) in->keys = t % 5 < 2 ? SX_DOWN : 0;
    else in->keys = t < downs * 5 + 3 ? ((r >> 20 & 7) > 1 ? SX_A : r >> 20 & 1 ? SX_START : SX_B) : 0;
    if (++t > downs * 5 + 16) t = 0;
    return 1;
}
#endif
static int enter(int frame, SxInput *in)
{
    static int ready;
    if (!frame) ready = 0;
    if (into(frame, in)) { ready = 0; return frame < 20000; }
    if (!ready++) {
        int gen = GEN_VERSION < 6 ? GEN_VERSION : 6;     /* 6: the land of 0.9.5 to 1.x, the same in all of them */
        world_reset(world, STRESS_SEED, NULL);
        world->gen = (uint16_t)gen;
        sim_init(app_sim(), 1);
        app_sim()->time = 6000;
        YOU(app_sim())->pl.flying = 1;
        stand(app_sim(), FXI(8), FXI(100), FXI(8));
    }
    if (ready == 190 && ground(8, 8) > 0) {              /* down onto the land, to play from there */
        YOU(app_sim())->pl.flying = 0;
        YOU(app_sim())->pl.pitch = 0;
        stand(app_sim(), FXI(8) + 2048, FXI(ground(8, 8) + 1), FXI(8) + 2048);
    }
    return ready < 200;
}

static int scene(int i, int frame, SxInput *in)
{
    static int32_t cx, cz;
    static int down, len;
    Sim *s = app_sim();
    int k;
    if (i < 0) return enter(frame, in);
    if (!world || !in_game) return 0;
    if (!frame) {
        cx = i == NETHER ? NETHER_MID + 8 : 8;
        cz = 8;
        down = 0;
        len = i == SPRINT ? 900 : 480;
        memset(s->mob, 0, sizeof(s->mob));
        memset(s->fall, 0, sizeof(s->fall));
        memset(s->drop, 0, sizeof(s->drop));
        s->time = 6000;
        s->raining = s->thundering = 0;
        YOU(s)->pl.flying = 1;
        YOU(s)->pl.pitch = 0;
        stand(s, FXI(cx) + 2048, FXI(100), FXI(cz) + 2048);
    }
    if (!down) {                                          /* wait in the air for the land, then come down onto it */
        int g = ground(cx, cz);
        if (frame > 1500) return 0;
        if (g < 0 || world_missing(world)) { stand(s, FXI(cx) + 2048, FXI(100), FXI(cz) + 2048); YOU(s)->pl.flying = 1; return 1; }
        if (i == NETHER) {                                /* a gap in the rock, from the middle up */
            for (g = 40; g < 110 && (world_get(world, cx, g, cz) != B_AIR || world_get(world, cx, g + 1, cz) != B_AIR
                                     || world_get(world, cx, g + 2, cz) != B_AIR); g++) ;
            g--;
        }
        down = frame + 1;
        YOU(s)->pl.flying = i == HIGH || i == NETHER;
        stand(s, FXI(cx) + 2048, FXI(g + (i == HIGH ? 22 : 1)), FXI(cz) + 2048);
        if (i == CROWD) for (k = 0; k < CREATURE_MAX; k++) {
            static const uint8_t KIND[8] = { MOB_PIG, MOB_COW, MOB_SHEEP, MOB_CHICKEN, MOB_WOLF, MOB_SPIDER, MOB_COW, MOB_SHEEP };
            Mob *m = &s->mob[k];
            int32_t x = cx + k % 6 * 2 - 5, z = cz + 4 + k / 6 * 2;
            m->kind = KIND[k % 8];
            m->health = 10;
            m->b.x = FXI(x) + 2048; m->b.z = FXI(z) + 2048;
            m->b.y = FXI(ground(x, z) + 1);
            m->b.yaw = (uint16_t)(k * 9000);
        }
        if (i == BOOM) for (k = 0; k < 30; k++) {
            Fall *f = &s->fall[k];
            int32_t x = cx + k % 6 * 2 - 5, z = cz + 8 + k / 6 * 2;
            f->id = B_TNT;
            f->fuse = (uint8_t)(20 + k * 4);
            f->x = FXI(x) + 2048; f->z = FXI(z) + 2048;
            f->y = FXI(ground(x, z) + 1);
        }
        if (i == STORM) {
            s->time = 18000;
            s->raining = s->thundering = 1;
            s->rain_end = s->thunder_end = s->time + 24000;
        }
    }
    k = frame - down;
    if (k >= len) return 0;
    YOU(s)->health = HEALTH_MAX;
    switch (i) {
    case CROWD: YOU(s)->pl.yaw = (uint16_t)fx_sin((uint16_t)(k * 256)); break;    /* a little to each side; they are toward +z */
    case BOOM: YOU(s)->pl.yaw = 0; break;
    case SPRINT:
        YOU(s)->pl.yaw = (uint16_t)(k / 300 * 8192);
        in->keys = SX_UP | (k % 40 < 3 ? SX_A : 0) | (k == 5 ? SX_SELECT : 0);
        break;
    default: YOU(s)->pl.yaw = (uint16_t)(k * 65536 / len); break;
    }
    if (i == HIGH || i == NETHER) {
        YOU(s)->pl.vx = YOU(s)->pl.vy = YOU(s)->pl.vz = 0;
        YOU(s)->pl.flying = 1;
        YOU(s)->pl.pitch = i == HIGH ? -4000 : 0;
    }
    return 2;
}

/* ---------------------------------------------------------------- replays
 * core/stats.c is built with sim_step renamed to sx_voxel_step, so every tick the player makes passes here. A step is that
 * tick's SimIn. Recipes and creative items are kept by name, since their numbers move when a version adds some */
#define STEP 20
static int open_now;                          /* while steps are given: what the Sim has open, hidden from the menus */

static uint32_t name_sum(uint32_t h, const char *t)
{
    for (; t && *t; t++) h = (h ^ (uint8_t)*t) * 16777619u;
    return (h ^ '|') * 16777619u;
}
static uint32_t recipe_sum(int k)                 /* of the recipe as the game has it, before any of its numbers was changed */
{
    static uint32_t sum[1024];
    static int ready;
    int i, r;
    if (!ready++) for (r = 0; r < RECIPE_N && r < 1024; r++) {
        const Recipe *q = &RECIPES[r];
        uint32_t h = name_sum(2166136261u, item_id_name(q->out)) + q->nout;
        for (i = 0; i < RECIPE_IN; i++) if (q->n[i]) h = name_sum(h, item_id_name(q->in[i])) + q->n[i];
        if (q->table == 2) h = name_sum(h, "stonecutter");   /* 1.4.1: the same cut as a hand recipe stays apart */
        sum[r] = h;
    }
    return k < 1024 ? sum[k] : 0;
}
static void put_step(uint8_t o[STEP], const SimIn *in)
{
    uint32_t key = 0;
    o[0] = (uint8_t)in->fwd; o[1] = (uint8_t)in->strafe; o[2] = in->jump; o[3] = in->down;
    o[4] = in->held; o[5] = in->press; o[6] = in->sel; o[7] = !!in->craft;
    ow_w16(o + 8, in->yaw); ow_w16(o + 10, (uint16_t)in->pitch);
    o[12] = in->op; o[13] = in->a; o[14] = in->b; o[15] = 0;
    if (in->craft && in->craft <= RECIPE_N) key = recipe_sum(in->craft - 1);
    else if (in->op == OP_PICK) key = name_sum(1, item_id_name((item_t)(in->a | in->b << 8)));
    ow_w32(o + 16, key);
}
static void get_step(const uint8_t o[STEP], SimIn *in)
{
    uint32_t key = ow_r32(o + 16);
    int i;
    memset(in, 0, sizeof(*in));
    in->fwd = (int8_t)o[0]; in->strafe = (int8_t)o[1]; in->jump = o[2]; in->down = o[3];
    in->held = o[4]; in->press = o[5]; in->sel = o[6];
    in->yaw = (uint16_t)ow_r16(o + 8); in->pitch = (int16_t)ow_r16(o + 10);
    in->op = o[12]; in->a = o[13]; in->b = o[14];
    if (o[7]) for (i = 0; i < RECIPE_N && i < 1024; i++) if (recipe_sum(i) == key) { in->craft = (uint16_t)(i + 1); break; }   /* 16 bits from Voxel X 1.4.1 */
    if (in->op == OP_PICK) for (i = 1; i < I_END; i++) if (item_info((item_t)i) && name_sum(1, item_id_name((item_t)i)) == key) {
        in->a = (uint8_t)i; in->b = (uint8_t)(i >> 8);
        break;
    }
}

uint32_t sx_voxel_step(World *w, Sim *s, const SimIn *in);
uint32_t sx_voxel_step(World *w, Sim *s, const SimIn *in)
{
    static const uint32_t OPENS = SIM_EV_OPEN_TABLE | SIM_EV_OPEN_CHEST | SIM_EV_OPEN_FURNACE | SIM_EV_OPEN_SIGN;
    uint8_t b[STEP];
    uint32_t ev;
    static SimIn again;
    static int stalled;
    if (sx_mode() != SX_GIVE) {
        ev = sim_step(w, s, in);
        if (sx_mode() == SX_TAKE && !(ev & SIM_EV_STALL)) { put_step(b, in); sx_took(b, s->ticks); }
        return ev;
    }
    if (!stalled) {
        const uint8_t *q = sx_next();
        if (!q) { s->snd_n = 0; return 0; }              /* nothing to play: the world waits, and last tick's sounds are over */
        get_step(q, &again);
    }
    YOU(s)->open = (uint8_t)open_now;
    ev = sim_step(w, s, &again);
    open_now = YOU(s)->open;
    YOU(s)->open = OPEN_NONE;                                 /* or the game would show its chest screen, and stop */
    stalled = !!(ev & SIM_EV_STALL);
    if (!stalled) sx_took(NULL, 0);
    return ev & ~(OPENS | (uint32_t)SIM_EV_DIED);        /* 2.0: nor its death screen: the steps go on from where the player woke */
}
/* Voxel X 1.6.5: deep ground far under the eye waits to be made, so the world is told where the player stands */
static void eye_at(fx32 y)
{
#ifdef DEEP_NEAR
    world_set_eye(world, fx_floor(y));
#else
    (void)y;
#endif
}

static int run(const uint8_t *step)
{
    Sim *s = app_sim();
    SimIn in;
    uint32_t ev;
    get_step(step, &in);
    world_set_center(world, floor_shift(fx_floor(YOU(s)->pl.x), 4), floor_shift(fx_floor(YOU(s)->pl.z), 4));
    eye_at(YOU(s)->pl.y);
    while (world_stream(world, 1)) ;
    YOU(s)->open = (uint8_t)open_now;
    ev = sim_step(world, s, &in);
    open_now = YOU(s)->open;
    YOU(s)->open = OPEN_NONE;
    if (ev & SIM_EV_STALL) return 0;
    sx_took(NULL, 0);
    return 1;
}

/* what a player would notice. Blocks, items and creatures count by name or place, never by numbers a version may move */
enum { F_X, F_Y, F_Z, F_HEALTH, F_HUNGER, F_ITEMS, F_WHICH, F_MOBS, F_WHERE, F_BLOCKS, F_TIME, F_WEATHER };
static const SxFact FACTS[] = { { "Where you are, east", SX_FINE }, { "Height", SX_FINE }, { "Where you are, south", SX_FINE },
    { "Health", SX_NUMBER }, { "Hunger", SX_NUMBER }, { "Items you carry", SX_NUMBER }, { "Which items", SX_SAME },
    { "Creatures", SX_NUMBER }, { "What creatures do", SX_SAME }, { "Blocks near you", SX_SAME }, { "Time of day", SX_NUMBER },
    { "Weather", SX_NUMBER }, { NULL, 0 } };
static void look(int32_t v[SX_FACTS])
{
    static uint32_t sum[STATE_MAX];
    const Sim *s = app_sim();
    uint32_t h = 1;
    int32_t cx = fx_floor(YOU(s)->pl.x) & ~15, cz = fx_floor(YOU(s)->pl.z) & ~15;
    int i, x, y, z, low;
    v[F_X] = YOU(s)->pl.x; v[F_Y] = YOU(s)->pl.y; v[F_Z] = YOU(s)->pl.z;
    v[F_HEALTH] = YOU(s)->health; v[F_HUNGER] = YOU(s)->food;
    for (i = 0; i < INV_N + ARMOR_N; i++) {
        const Slot *k = i < INV_N ? &YOU(s)->inv.s[i] : &YOU(s)->armor[i - INV_N];
        h = h * 31 + (k->count ? name_sum((uint32_t)i, item_id_name(k->item)) + k->count + k->used * 256u : 0);
        v[F_ITEMS] += k->count;
    }
    v[F_WHICH] = (int32_t)h;
    for (h = 0, i = 0; i < MOB_MAX; i++) if (s->mob[i].health) {        /* whatever order they are kept in */
        const Mob *m = &s->mob[i];
        uint32_t k = (((m->kind * 31u + (uint32_t)m->b.x) * 31 + (uint32_t)m->b.y) * 31 + (uint32_t)m->b.z) * 31 + m->health;
        h += (k ^ k >> 15) * 2654435761u;
        v[F_MOBS]++;
    }
    v[F_WHERE] = (int32_t)h;
    if (!sum[1]) for (i = 1; i < STATE_MAX && BLOCKS[i].id_name; i++) sum[i] = name_sum(name_sum(2166136261u, BLOCKS[i].id_name), BLOCKS[i].props) | 1;
    low = 0;
#ifdef DEEP_NEAR
    low = (DEEP_LOW(fx_floor(YOU(s)->pl.y)) + 1) * 16;         /* deeper ground is made when you come near, sooner or later: not a difference */
    if (low < 0) low = 0;
#endif
    for (h = 1, z = -16; z < 32; z++) for (x = -16; x < 32; x++) {
        if (!world_column(world, (cx + x) >> 4, (cz + z) >> 4)) continue;
        for (y = low; y < WORLD_H; y++) h = h * 31 + sum[world_get(world, cx + x, y, cz + z)];
    }
    v[F_BLOCKS] = (int32_t)h;
    v[F_TIME] = (int32_t)(s->time % DAY_TICKS);
    v[F_WEATHER] = s->raining + s->thundering;
}

static void eye(int32_t v[2], int set)
{
    Sim *s = app_sim();
    if (set) { YOU(s)->pl.yaw = (uint16_t)v[0]; YOU(s)->pl.pitch = (int16_t)v[1]; }
    else { v[0] = YOU(s)->pl.yaw; v[1] = YOU(s)->pl.pitch; }
}
static int busy(void)
{
    const Sim *s = app_sim();
    return YOU(s)->digging || YOU(s)->open != OPEN_NONE || YOU(s)->portal || YOU(s)->port_build || s->bolt;
}
static const char *save_now(uint8_t x[SX_EXTRA])
{
    const Sim *s = app_sim();
    if (!in_game || !world || !app_save || world->save != app_save || app_save->readonly) return NULL;
    app_suspend();                                       /* as when the lid is shut */
    if (app_save->unsafe || !app_save->has_player || app_save->dir[0] == 0) return NULL;
    memset(x, 0, SX_EXTRA);                              /* what the save leaves out because nobody would miss it */
    x[0] = 1;
    x[1] = YOU(s)->pl.flying; x[2] = YOU(s)->pl.on_ground; x[3] = YOU(s)->pl.in_water;
    ow_w32(x + 4, s->ticks);
    ow_w32(x + 8, (uint32_t)YOU(s)->pl.vx); ow_w32(x + 12, (uint32_t)YOU(s)->pl.vy); ow_w32(x + 16, (uint32_t)YOU(s)->pl.vz);
    x[20] = (uint8_t)YOU(s)->break_wait; x[21] = (uint8_t)YOU(s)->place_wait;
    return app_save->dir;
}
static void carry_on(const Save *from, const uint8_t x[SX_EXTRA])
{
    Sim *s = app_sim();
    *s = from->sim;
    s->creative = from->meta.creative;
#if DATA_VERSION >= 20
    s->limited = from->meta.limited;                     /* as the app sets it when it opens a world */
#endif
    YOU(s)->open = OPEN_NONE;
    open_now = OPEN_NONE;
    if (x[0] != 1) return;
    YOU(s)->pl.flying = x[1]; YOU(s)->pl.on_ground = x[2]; YOU(s)->pl.in_water = x[3];
    s->ticks = ow_r32(x + 4);
    YOU(s)->pl.vx = (fx32)ow_r32(x + 8); YOU(s)->pl.vy = (fx32)ow_r32(x + 12); YOU(s)->pl.vz = (fx32)ow_r32(x + 16);
    YOU(s)->break_wait = (int8_t)x[20]; YOU(s)->place_wait = (int8_t)x[21];
}
/* what a save leaves out and only the player's own game has: how far this cart ride has come, the last lightning, the notes in
 * the air. It goes on, so recording never shows */
static void keep_own(Sim *s, const Sim *was)
{
    memcpy(s->note_fx, was->note_fx, sizeof(s->note_fx)); s->note_n = was->note_n;
    memcpy(s->snd, was->snd, sizeof(s->snd)); s->snd_n = was->snd_n;
    memcpy(YOU(s)->ach, YOU(was)->ach, sizeof(YOU(s)->ach)); YOU(s)->ach_n = YOU(was)->ach_n;
    memcpy(s->rs_burn, was->rs_burn, sizeof(s->rs_burn)); s->rs_burn_n = was->rs_burn_n;
    YOU(s)->snd_walk = YOU(was)->snd_walk;
    YOU(s)->ach_cart = YOU(was)->ach_cart; YOU(s)->ach_pig = YOU(was)->ach_pig; YOU(s)->ach_pig_top = YOU(was)->ach_pig_top;
    YOU(s)->ach_cart_x = YOU(was)->ach_cart_x; YOU(s)->ach_cart_z = YOU(was)->ach_cart_z;
    s->bolt = was->bolt; s->bolt_x = was->bolt_x; s->bolt_y = was->bolt_y; s->bolt_z = was->bolt_z;
    YOU(s)->sprinting = YOU(was)->sprinting;
}
static int start_from(const char *dir, const uint8_t x[SX_EXTRA], int how)
{
    static Save *copy;
    static Sim was;
    if (!world || !app_save) return 0;
    if (how == SX_GO_ON) {                               /* the land in memory is what was just saved; only the rest is read back */
        if (!copy && !(copy = (Save *)calloc(1, sizeof(Save)))) return 0;
        if (!save_open(copy, dir) || !copy->has_player || copy->sim.time != app_sim()->time) return 0;
        was = *app_sim();
        carry_on(copy, x);
        keep_own(app_sim(), &was);
        return 1;
    }
    if (!save_open(app_save, dir) || !app_save->has_player) return 0;
    world_reset(world, app_save->meta.seed, app_save);
    world->checkpoint = app_leaving;
    carry_on(app_save, x);
    world_set_center(world, floor_shift(fx_floor(YOU(app_sim())->pl.x), 4), floor_shift(fx_floor(YOU(app_sim())->pl.z), 4));
    eye_at(YOU(app_sim())->pl.y);
    while (world_stream(world, 1)) ;
    return 1;
}

/* ---------------------------------------------------------------- jump to a scene
 * A new world on the scratch card, saved like any other, so a recording can start from it. Lists are by name, and what a
 * version doesn't have is left out or said */
enum { C_PLACE, C_TIME, C_WEATHER, C_MODE, C_KIT, C_MOB, C_COUNT };
static const char *const PLACE[] = { "Plains", "Forest", "Desert", "Rainforest", "Swamp", "Savanna", "Pine forest", "Snow", "Beach", "River",
                                     "High in the air", "In a cave", "The Ashlands", NULL };
static const int16_t PLACE_BIOME[] = { BIOME_PLAINS, BIOME_FOREST, BIOME_DESERT, BIOME_RAINFOREST, BIOME_SWAMP, BIOME_SAVANNA, BIOME_TAIGA,
                                       BIOME_TUNDRA, BIOME_BEACH, BIOME_RIVER, BIOME_PLAINS, BIOME_PLAINS, -1 };
enum { P_AIR = 10, P_CAVE, P_ASH };
static const char *const TIME[] = { "Morning", "Noon", "Sunset", "Midnight", NULL };
static const uint16_t TIME_AT[] = { 1000, 6000, 12500, 18000 };
static const char *const WEATHER[] = { "Clear", "Rain", "Thunderstorm", NULL };
static const char *const MODE[] = { "Survival", "Creative", NULL };
static const char *const COUNT_NAME[] = { "1", "3", "8", "24", NULL };
static const uint8_t COUNT_IS[] = { 1, 3, 8, 24 };
/* name count, in the hotbar first; a piece of armor is worn */
#if DATA_VERSION >= 24                                    /* Voxel X 1.9.8: five materials, the saw, a shovel that tills, no TNT */
#define TOOL_KIT "copper_pickaxe 1 copper_saw 1 copper_shovel 1 copper_sword 1"
#define SPARK_KIT "signal_flare 16"
#define FARM_TOOL "diamond_shovel 1"
#else
#define TOOL_KIT "stone_pickaxe 1 stone_axe 1 stone_shovel 1 stone_sword 1"
#define SPARK_KIT "tnt 16"
#define FARM_TOOL "diamond_hoe 1"
#endif
static const struct { const char *name, *items; } KIT[] = {
    { "Nothing", "" },
    { "Tools and food", TOOL_KIT " torch 32 cooked_porkchop 8 bread 8 crafting_table 1 furnace 1 coal 16" },
    { "Fighting gear", "diamond_sword 1 bow 1 arrow 64 cooked_porkchop 16 golden_apple 2 iron_helmet 1 iron_chestplate 1 iron_leggings 1 iron_boots 1" },
    { "Building blocks", "cobblestone 64 oak_planks 64 glass 64 bricks 64 sandstone 64 torch 64 oak_door 4 ladder 32 oak_fence 32 white_wool 64 painting 16" },
    { "Spark dust kit", "redstone 64 redstone_torch 32 repeater 32 piston 16 sticky_piston 16 lever 16 stone_button 16 redstone_lamp 16 note_block 8 dispenser 4 rail 64 powered_rail 32 minecart 1 " SPARK_KIT " flint_and_steel 1" },
    { "Farm and fishing", FARM_TOOL " wheat_seeds 64 bone_meal 64 water_bucket 1 fishing_rod 1 oak_sapling 16 shears 1 bucket 1 boat 1" } };
#define KITS ((int)(sizeof(KIT) / sizeof(KIT[0])))
static const char *kit_name[KITS + 1], *mob_list[MOB_KINDS + 4];
enum { M_NONE, M_ANIMALS, M_MONSTERS, M_FIRST };
static const SxChoice *choices(void)
{
    static const SxChoice C[] = { { "Place", PLACE }, { "Time", TIME }, { "Weather", WEATHER }, { "Mode", MODE }, { "You carry", kit_name },
                                  { "Creatures", mob_list }, { "How many", COUNT_NAME }, { NULL, NULL } };
    int i;
    for (i = 0; i < KITS; i++) kit_name[i] = KIT[i].name;
    mob_list[M_NONE] = "None added"; mob_list[M_ANIMALS] = "Farm animals"; mob_list[M_MONSTERS] = "Night monsters";
    for (i = 0; i < MOB_KINDS; i++) mob_list[M_FIRST + i] = mob_name(i);
    return C;
}

static const char *const READY[] = {
    "Storm at night, monsters|Place=Plains|Time=Midnight|Weather=Thunderstorm|You carry=Fighting gear|Creatures=Night monsters|How many=8",
    "Farm in the sun|Place=Plains|Time=Noon|You carry=Farm and fishing|Creatures=Farm animals|How many=8",
    "Spark dust workshop|Place=Desert|Time=Noon|Mode=Creative|You carry=Spark dust kit",
    "Cave with torches|Place=In a cave|Time=Noon|You carry=Tools and food|Creatures=Night monsters|How many=3",
    "Building by the sea|Place=Beach|Time=Morning|Mode=Creative|You carry=Building blocks",
    "Down in the Ashlands|Place=The Ashlands|Time=Noon|You carry=Fighting gear", NULL };
#define SCENE_SEED 4711u
/* the k-th step of a walk round and round, outwards from the middle */
static void spiral(int k, int32_t *x, int32_t *z)
{
    int ring = 0, side, a;
    while (k >= (ring ? ring * 8 : 1)) k -= ring ? ring * 8 : 1, ring++;
    side = ring ? k / (ring * 2) : 0;
    a = ring ? k % (ring * 2) - ring : 0;
    *x = side == 0 ? a : side == 1 ? ring : side == 2 ? -a : -ring;
    *z = side == 0 ? -ring : side == 1 ? a : side == 2 ? ring : -a;
}
/* the middle of a stretch of one biome, the nearest to the start: 0 = none near */
static int find_biome(int want, int32_t *x, int32_t *z)
{
    int k, r = want == BIOME_RIVER || want == BIOME_BEACH ? 3 : 14;
    for (k = 0; k < 60000; k++) {
        int32_t cx, cz;
        spiral(k, &cx, &cz);
        cx = cx * 32 + 8; cz = cz * 32 + 8;
        if (gen_biome_at(SCENE_SEED, GEN_VERSION, cx, cz) != want || gen_biome_at(SCENE_SEED, GEN_VERSION, cx + r, cz) != want
            || gen_biome_at(SCENE_SEED, GEN_VERSION, cx - r, cz) != want || gen_biome_at(SCENE_SEED, GEN_VERSION, cx, cz + r) != want
            || gen_biome_at(SCENE_SEED, GEN_VERSION, cx, cz - r) != want) continue;
        *x = cx; *z = cz;
        return 1;
    }
    return 0;
}
static int solid(int32_t x, int y, int32_t z) { return BLOCKS[world_get(world, x, y, z)].solid; }
static int room(int32_t x, int y, int32_t z)
{
    return world_get(world, x, y, z) == B_AIR && world_get(world, x, y + 1, z) == B_AIR;
}
/* the floor to stand on at x, z: the top, or under a roof the nearest below from */
static int floor_at(int32_t x, int32_t z, int from, int under)
{
    int y;
    for (y = from; y > 5; y--) if (solid(x, y - 1, z) && !BLOCKS[world_get(world, x, y, z)].solid && (!under || room(x, y, z))) return y;
    return -1;
}
static void give_kit(Sim *s, const char *t)
{
    char name[40];
    int n, used, at = 0;
    while (sscanf(t, "%39s %d%n", name, &n, &used) == 2) {
        int id = item_from_name(name);
        const ItemInfo *q = id < 0 ? NULL : item_info((item_t)id);
        t += used;
        if (!q) continue;                                /* not in this version */
        if (q->tool == TOOL_ARMOR && q->tier < ARMOR_N) { YOU(s)->armor[q->tier].item = (item_t)id; YOU(s)->armor[q->tier].count = 1; continue; }
        if (at < INV_N) { YOU(s)->inv.s[at].item = (item_t)id; YOU(s)->inv.s[at].count = (uint8_t)(n > q->stack ? q->stack : n); at++; }
    }
}
static int kind_of(int pick, int i)
{
    static const uint8_t FARM[4] = { MOB_COW, MOB_SHEEP, MOB_PIG, MOB_CHICKEN }, NIGHT[4] = { MOB_ZOMBIE, MOB_SKELETON, MOB_CREEPER, MOB_SPIDER };
    return pick == M_ANIMALS ? FARM[i % 4] : pick == M_MONSTERS ? NIGHT[i % 4] : pick - M_FIRST;
}
static int32_t asked[2];                      /* the middle of the place that was picked */
static int mobs_put;
/* round the player, from a few blocks off outwards, each on ground it fits on */
static void put_mobs(Sim *s, int pick, int count, int32_t x, int y, int32_t z, int under)
{
    int k, i, want = COUNT_IS[count];
    mobs_put = 0;
    if (pick == M_NONE) return;
    for (k = 0; k < 220 && mobs_put < want; k++) {
        static const int8_t D[8][2] = { { 0, 1 }, { 1, 1 }, { -1, 1 }, { 1, 0 }, { -1, 0 }, { 1, -1 }, { -1, -1 }, { 0, -1 } };
        int r = 3 + k / 8, kind = kind_of(pick, mobs_put), wet = kind == MOB_SQUID || kind == MOB_BOAT;
        int32_t mx = x + D[k % 8][0] * r + (k * 7 % 3) - 1, mz = z + D[k % 8][1] * r + (k * 5 % 3) - 1;
        int my = floor_at(mx, mz, under ? y + 3 : WORLD_H - 1, under);
        if (kind == MOB_GHAST) my = my < 0 ? -1 : my + 8;
        if (wet) for (my = WORLD_H - 1; my > 0 && BLOCKS[world_get(world, mx, my, mz)].liquid != LIQ_WATER; my--) if (solid(mx, my, mz)) { my = 0; break; }
        if (my <= 0 || (under && (my > y + 3 || my < y - 3))) continue;
        if (!mob_add(s, kind, mx, my, mz)) break;
        mobs_put++;
    }
    for (i = 0; i < MOB_MAX; i++) if (s->mob[i].health) s->mob[i].b.yaw = (uint16_t)(i * 9000);
}
static void worlds_folder(char *out, size_t n)
{
    char *e;
    snprintf(out, n, "%s", app_save->dir);
    e = strrchr(out, '/');
    if (e) *e = 0;
}
static int place(const int *pick, int frame, SxInput *in)
{
    static int stage, since;
    static int32_t x, z;
    static int made;
    Sim *s = app_sim();
    int y = -1, i, k, under = pick[C_PLACE] >= P_CAVE;
    if (!frame) stage = since = 0;
    if (!stage) {
        char dir[SAVE_PATH_MAX + 16];
        WorldMeta m;
        if (into(frame, in)) return frame < 20000 ? 1 : -1;
        x = 8; z = 8;
        if (PLACE_BIOME[pick[C_PLACE]] >= 0 && !find_biome(PLACE_BIOME[pick[C_PLACE]], &x, &z)) return -1;
        if (pick[C_PLACE] == P_ASH) { x = NETHER_MID + 8; z = 8; }
        asked[0] = x; asked[1] = z;
        if (!app_save) return -1;
        worlds_folder(dir, SAVE_PATH_MAX);
        sprintf(dir + strlen(dir), "/scene%d", ++made % 1000);
        memset(&m, 0, sizeof(m));
        m.seed = SCENE_SEED;
        m.creative = (uint8_t)(pick[C_MODE] == 1);
        m.gen_version = GEN_VERSION;
        strcpy(m.name, "Scene");
        MAKE_DIR(dir);
        if (!save_create(app_save, dir, &m)) return -1;
        world_reset(world, m.seed, app_save);
        world->checkpoint = app_leaving;
        sim_init(s, m.creative);
        YOU(s)->pl.flying = 1;
        stand(s, FXI(x) + 2048, FXI(110), FXI(z) + 2048);
        s->spawn_x = x; s->spawn_y = 100; s->spawn_z = z;
        open_now = OPEN_NONE;
        stage = 1;
    }
    if (stage == 1) {                                     /* the land first, and somewhere to stand on it */
        int32_t bx = 0, bz = 0;
        int best = -1;
        world_set_center(world, floor_shift(x, 4), floor_shift(z, 4));
        eye_at(0);                                        /* the ground looked through is all made */
        while (world_stream(world, 1)) ;
        for (k = 0; k < 25 * 25 && best < 0; k++) {
            int32_t tx, tz;
            spiral(k, &tx, &tz);
            tx += x; tz += z;
            if (!under) {
                i = floor_at(tx, tz, WORLD_H - 1, 0);
                if (i > 0 && !BLOCKS[world_get(world, tx, i, tz)].liquid) { best = i; bx = tx; bz = tz; }
                continue;
            }
            for (y = pick[C_PLACE] == P_CAVE ? 50 : 100; y > 8 && best < 0; y--) {
                int open = 0;
                if (!room(tx, y, tz) || !solid(tx, y - 1, tz)) continue;
                for (i = 0; i < 49; i++) open += room(tx + i % 7 - 3, y, tz + i / 7 - 3);
                if (open > 30) { best = y; bx = tx; bz = tz; }
            }
        }
        if (best < 0) {                                   /* none here: a cave further on */
            if (!under || ++since > 60) return -1;
            x += 24;
            return 1;
        }
        x = bx; z = bz; y = best;
        YOU(s)->pl.flying = 0;
        stand(s, FXI(x) + 2048, FXI(y), FXI(z) + 2048);
        YOU(s)->pl.yaw = 0; YOU(s)->pl.pitch = 0;
        s->spawn_x = x; s->spawn_y = y; s->spawn_z = z;
        s->time = TIME_AT[pick[C_TIME]];
        weather_set(world, s, pick[C_WEATHER] > 0, pick[C_WEATHER] > 1);
        s->rain_end = s->thunder_end = s->time + 24000;
        give_kit(s, KIT[pick[C_KIT]].items);
        memset(s->mob, 0, sizeof(s->mob));
        put_mobs(s, pick[C_MOB], pick[C_COUNT], x, y, z, under);
        if (pick[C_PLACE] == P_AIR) {
            YOU(s)->pl.flying = s->creative;
            stand(s, FXI(x) + 2048, FXI(y + 40 < WORLD_H - 3 ? y + 40 : WORLD_H - 3), FXI(z) + 2048);
            YOU(s)->pl.pitch = -5000;
        }
        world_set_center(world, floor_shift(x, 4), floor_shift(z, 4));
        eye_at(YOU(s)->pl.y);                                  /* where you stand now, so the ground under you is made */
        while (world_stream(world, 1)) ;
        stage = 2;
        since = frame;
        app_suspend();
        return 0;
    }
    return 0;
}
static int place_right(const int *pick, char *why, int n)
{
    const Sim *s = app_sim();
    int32_t x = fx_floor(YOU(s)->pl.x), z = fx_floor(YOU(s)->pl.z), t = (int32_t)(s->time % DAY_TICKS) - TIME_AT[pick[C_TIME]];
    int i, k, biome = PLACE_BIOME[pick[C_PLACE]];
    const char *bad = NULL;
    if (!in_game || world->save != app_save || !app_save->has_player) bad = "it is not in the world";
    else if (t < 0 || t > 200) bad = "the time is wrong";
    else if (s->raining != (pick[C_WEATHER] > 0) || s->thundering != (pick[C_WEATHER] > 1)) bad = "the weather is wrong";
    else if (s->creative != (pick[C_MODE] == 1)) bad = "the mode is wrong";
    else if (IN_NETHER(x) != (pick[C_PLACE] == P_ASH)) bad = "the place is wrong";
    else if (biome >= 0 && pick[C_PLACE] < P_AIR && gen_biome_at(world->seed, world->gen, asked[0], asked[1]) != biome) bad = "the place is wrong";
    else if (pick[C_PLACE] == P_CAVE && world_light(world, x, fx_floor(YOU(s)->pl.y) + 1, z) >> 4) bad = "it is not under ground";
    else if (pick[C_KIT] && !YOU(s)->inv.s[0].count) bad = "you carry nothing";
    else if (mobs_put < (pick[C_MOB] ? COUNT_IS[pick[C_COUNT]] : 0)) {
        for (i = k = 0; i < MOB_MAX; i++) k += s->mob[i].health > 0;
        snprintf(why, (size_t)n, "only %d of %d creatures fit there", mobs_put, COUNT_IS[pick[C_COUNT]]);
        return 0;
    }
    if (bad) snprintf(why, (size_t)n, "%s", bad);
    return !bad;
}

/* ---------------------------------------------------------------- the creature viewer: a small lawn high in the sky at noon, one
 * creature on it, and the player's eye in front. Nothing ticks, as no steps are given */
enum { AS_IS, HURT, WALKING, SADDLED, SHORN, DYED, FUSE, CHARGED, BURNING, TAME, SITTING, SIZE1, SIZE2, SIZE4, CHEST, FURNACE, LIT };
static const char *const DO_ALL[] = { "Standing", "Hurt", "Moving", NULL }, *const DO_PIG[] = { "Standing", "Hurt", "Moving", "Saddled", NULL },
    *const DO_SHEEP[] = { "Standing", "Hurt", "Moving", "Shorn", "Dyed", NULL }, *const DO_CREEPER[] = { "Standing", "Hurt", "Moving", "About to blow", "Charged", NULL },
    *const DO_BURNS[] = { "Standing", "Hurt", "Moving", "Burning", NULL }, *const DO_WOLF[] = { "Standing", "Hurt", "Moving", "Tame", "Sitting", NULL },
    *const DO_SLIME[] = { "Big", "Middle", "Small", "Hurt", "Moving", NULL }, *const DO_BOAT[] = { "Empty", "Moving", NULL },
    *const DO_CART[] = { "Empty", "Moving", "Chest", "Furnace", "Furnace, lit", NULL };
static const uint8_t IS_ALL[] = { AS_IS, HURT, WALKING }, IS_PIG[] = { AS_IS, HURT, WALKING, SADDLED }, IS_SHEEP[] = { AS_IS, HURT, WALKING, SHORN, DYED },
    IS_CREEPER[] = { AS_IS, HURT, WALKING, FUSE, CHARGED }, IS_BURNS[] = { AS_IS, HURT, WALKING, BURNING }, IS_WOLF[] = { AS_IS, HURT, WALKING, TAME, SITTING },
    IS_SLIME[] = { SIZE4, SIZE2, SIZE1, HURT, WALKING }, IS_BOAT[] = { AS_IS, WALKING }, IS_CART[] = { AS_IS, WALKING, CHEST, FURNACE, LIT };
static const char *const *poses(int kind, const uint8_t **is)
{
#define DO(k) do { *is = IS_##k; return DO_##k; } while (0)
    switch (kind) {
    case MOB_PIG: DO(PIG);
    case MOB_SHEEP: DO(SHEEP);
    case MOB_CREEPER: DO(CREEPER);
    case MOB_ZOMBIE: case MOB_SKELETON: DO(BURNS);
    case MOB_WOLF: DO(WOLF);
    case MOB_SLIME: DO(SLIME);
    case MOB_BOAT: DO(BOAT);
    case MOB_MINECART: DO(CART);
    default: DO(ALL);
    }
#undef DO
}
static void posed(Mob *m, int kind, int pose, int frame)
{
    const uint8_t *is;
    const char *const *name = poses(kind, &is);
    int n = 0, p;
    while (name[n]) n++;
    p = is[pose >= 0 && pose < n ? pose : 0];
    memset(m, 0, sizeof(*m));
    m->kind = (uint8_t)kind;
    m->health = 10;
    if (kind == MOB_SLIME) m->size = (uint8_t)(p == SIZE1 ? 1 : p == SIZE2 ? 2 : 4);
    switch (p) {
    case HURT: m->hurt = 5; break;
    case SADDLED: m->extra = MX_SADDLE; break;
    case SHORN: m->flags = MF_SHEARED; break;
    case DYED: m->extra = (uint8_t)((frame / 40 & 15) << 4); break;      /* each colour in turn */
    case FUSE: m->fuse = (uint8_t)(frame / 3 % 30 + 1); break;
    case CHARGED: m->extra = MX_CHARGED; break;
    case BURNING: m->flags = MF_BURNING; break;
    case TAME: m->flags = MF_TAMED; break;
    case SITTING: m->flags = MF_TAMED | MF_SIT; break;
    case CHEST: m->extra = CART_STORAGE << 4; break;
    case FURNACE: case LIT: m->extra = CART_POWERED << 4; m->timer = p == LIT ? 100 : 0; break;
    default: break;
    }
}
/* the i-th creature still in the game: a number whose creature has left (named "(gone)") is passed over */
static int kind_at(int i)
{
    int k;
    if (i >= 0) for (k = 0; k < MOB_KINDS; k++) if (strcmp(mob_name(k), "(gone)") && !i--) return k;
    return -1;
}
static int creature(int i, SxCreature *c)
{
    const MobBox *b;
    const uint8_t *is;
    Mob m;
    int n, k, scale, wide = 0, tall = 0, low = 0;
    if ((i = kind_at(i)) < 0) return 0;
    posed(&m, i, 0, 0);
    n = mob_model(&m, &b, &scale);
    for (k = 0; k < n; k++) {
        int x = b[k].x1 > -b[k].x0 ? b[k].x1 : -b[k].x0, z = b[k].z1 > -b[k].z0 ? b[k].z1 : -b[k].z0;
        if (x * 2 > wide) wide = x * 2;
        if (z * 2 > wide) wide = z * 2;
        if (b[k].y1 > tall) tall = b[k].y1;
        if (b[k].y0 < low) low = b[k].y0;
    }
    c->name = mob_name(i);
    c->wide = wide * scale * 256;
    c->tall = (tall - low) * scale * 256;
    c->most = IS_VEHICLE(i) ? VEHICLE_MAX : CREATURE_MAX;
    c->pose = poses(i, &is);
    return 1;
}
#define LAWN 118
static int show(int i, int pose, int32_t turn, int32_t away, int frame, SxInput *in)
{
    static int ready;
    const uint8_t *is;
    Sim *s = app_sim();
    SxCreature c;
    fx32 cx = FXI(8) + 2048, cz = FXI(8) + 2048, mid;
    int x, z;
    if (!frame) ready = 0;
    if (!ready) {
        if (into(frame, in)) return 1;
        world_set_center(world, 0, 0);
        while (world_stream(world, 1)) ;
        for (z = 3; z <= 13; z++) for (x = 3; x <= 13; x++) world_set(world, x, LAWN - 1, z, B_GRASS);
        s->creative = 1;                                  /* no hearts over it */
        ready = 1;
    }
    s->time = 6000;
    s->raining = s->thundering = 0;
    memset(s->mob, 0, sizeof(s->mob));
    memset(s->drop, 0, sizeof(s->drop));
    memset(s->arrow, 0, sizeof(s->arrow));
    if (!creature(i < -1 ? -2 - i : i, &c)) return 0;
    if (i >= 0) {
        Mob *m = &s->mob[0];
        posed(m, kind_at(i), pose, frame);
        poses(kind_at(i), &is);
        m->b.x = cx; m->b.y = FXI(LAWN); m->b.z = cz;
        m->b.yaw = (uint16_t)turn;
        if (is[pose < 0 ? 0 : pose] == WALKING) {         /* round a small circle, facing the way it goes */
            uint16_t a = (uint16_t)(frame * 220);
            m->b.x += fx_cos(a) * 5 / 4; m->b.z += fx_sin(a) * 5 / 4;
            m->b.yaw = yaw_toward(-fx_sin(a), fx_cos(a));
        }
    }
    mid = c.tall / 2;
    YOU(s)->pl.flying = 1;
    YOU(s)->pl.vx = YOU(s)->pl.vy = YOU(s)->pl.vz = 0;
    YOU(s)->pl.x = cx; YOU(s)->pl.z = cz - away;
    YOU(s)->pl.y = FXI(LAWN) + mid + away / 12 - EYE_H;
    YOU(s)->pl.yaw = 0;
    YOU(s)->pl.pitch = -860;                                   /* down a twelfth */
    return 0;
}

/* ---------------------------------------------------------------- numbers to change while it runs
 * core/numbers.h lists the single ones and the creatures (from after 1.2.5; lib.mk's NUMBERS_LIVE makes them variables, which
 * live here). Blocks, items and recipes are the game's own tables */
#define SPEED 20, 4096, 2, "blocks/s"
#define SHARE 100, 4096, 0, "%"
#define TICKS 1, 20, 2, "seconds"
#if HEALTH_MAX >= 100                                    /* Voxel X 1.9.8: health and food are points of 100, not half hearts and drumsticks */
#define HEARTS 1, 1, 0, "points"
#define FOODS 100, 1, 1, 1, 0, "points"
#define MOB_MOST 255
#define HIT_MOST 100
#define FOOD_NOTE "Food is in points of 100. Digs is how much faster than a hand."
#else
#define HEARTS 1, 2, 1, "hearts"
#define FOODS 20, 1, 1, 2, 1, "drumsticks"
#define MOB_MOST 200
#define HIT_MOST 40
#define FOOD_NOTE "Food is in drumsticks. Digs is how much faster than a hand."
#endif
#define PLAIN 1, 1, 0, ""
#define ONE_IN 1, 1, 0, "to 1"
#define TIRED 1, 1, 0, ""
#ifdef GAME_NUMBERS
#define N(name, value, lowest, highest, unit, group, what) int name = value;
GAME_NUMBERS(N)
#undef N
#define N(name, value, lowest, highest, unit, group, what) { &name, #name, group, { what, lowest, highest, 1, unit } },
static const struct { int *at; const char *id, *group; SxColumn q; } DIAL[] = { GAME_NUMBERS(N) };
#undef N
#define DIALS ((int)(sizeof(DIAL) / sizeof(DIAL[0])))
static const char *dial_id(int r) { return DIAL[r].id; }
static const char *dial_name(int r) { return DIAL[r].q.name; }
static const char *dial_group(int r) { return DIAL[r].group; }
static const SxColumn *dial_cell(int r, int c) { (void)c; return &DIAL[r].q; }
static int dial_get(int r, int c, int32_t *v) { (void)c; *v = *DIAL[r].at; return 1; }
static void dial_set(int r, int c, int32_t v) { (void)c; *DIAL[r].at = (int)v; }

static const SxColumn MOB_COL[] = { { "Health", 1, MOB_MOST, 1, HEARTS }, { "Hits for", 0, HIT_MOST, 1, HEARTS }, { "Speed", 0, 3000, 10, SPEED },
                                    { "Drops", 0, 16, 1, PLAIN }, { "Attacks", 0, 1, 1, 1, 1, SX_YES_NO, "" }, { NULL } };
static const char *mob_id(int r) { return MOBS[r].name; }
static int mob_get(int r, int c, int32_t *v)
{
    const MobInfo *m = &MOBS[r];
    *v = c == 0 ? m->health : c == 1 ? m->dmg : c == 2 ? m->speed : c == 3 ? m->most : m->hostile;
    if (IS_VEHICLE(r)) return c == 0;
    if (r == MOB_SLIME && c < 2) return 0;                /* they go by its size */
    return 1;
}
static void mob_set(int r, int c, int32_t v)
{
    MobInfo *m = &MOBS[r];
    if (c == 0) m->health = (uint8_t)v;
    else if (c == 1) m->dmg = (uint8_t)v;
    else if (c == 2) m->speed = v;
    else if (c == 3) m->most = (uint8_t)v;
    else m->hostile = (uint8_t)v;
}

/* items: every plain one, and a block's item where a stack or fuel can be told apart */
static const SxColumn ITEM_COL[] = { { "Stack", 1, 64, 1, PLAIN }, { "Lasts", 1, 5000, 1, 1, 1, 0, "uses" }, { "Digs", 1, 40, 1, 1, 1, 0, "times a hand" },
                                     { "Food", 1, FOODS }, { "Burns", 20, 32000, 20, 1, 20, 0, "seconds" }, { NULL } };
static uint8_t item_fits[I_END];                          /* bits: which columns say something about it, as it was made */
static const ItemInfo *item_at(int r) { return item_info((item_t)r); }
static int item_get(int r, int c, int32_t *v)
{
    static int ready;
    const ItemInfo *t;
    int i;
    if (!ready++) for (i = 1; i < I_END; i++) if ((t = item_at(i)) != NULL && t->stack)
        item_fits[i] = (uint8_t)(1 | (t->uses ? 2 : 0) | (t->tool >= TOOL_PICK && t->tool <= TOOL_SHOVEL ? 4 : 0) | (t->tool == TOOL_SHEARS ? 4 : 0) | (t->food ? 8 : 0) | (t->burn ? 16 : 0));
    if (!(item_fits[r] >> c & 1)) return 0;
    t = item_at(r);
    *v = c == 0 ? t->stack : c == 1 ? t->uses : c == 2 ? t->speed : c == 3 ? t->food : t->burn;
    return 1;
}
static void item_set(int r, int c, int32_t v)
{
    ItemInfo *t = (ItemInfo *)(uintptr_t)item_at(r);      /* not const in this build (NUM_TABLE) */
    if (c == 0) t->stack = (uint8_t)v;
    else if (c == 1) t->uses = (uint16_t)v;
    else if (c == 2) t->speed = (uint8_t)v;
    else if (c == 3) t->food = (uint8_t)v;
    else t->burn = (uint16_t)v;
}
static const char *item_id(int r) { const ItemInfo *t = item_at(r); static char b[48]; snprintf(b, sizeof(b), "%s%.40s", r < B_COUNT ? "block " : "", t ? t->id_name : "?"); return b; }
static const char *item_name(int r) { const ItemInfo *t = item_at(r); return t ? t->name : "?"; }

static const SxColumn RECIPE_COL[] = { { "Makes", 1, 64, 1, PLAIN }, { "First", 1, 64, 1, PLAIN }, { "Second", 1, 64, 1, PLAIN }, { "Third", 1, 64, 1, PLAIN },
                                       { "Fourth", 1, 64, 1, PLAIN }, { NULL } };
static const char *recipe_id(int r)
{
    static char b[128];
    int i, n = snprintf(b, sizeof(b), "%.30s from", item_id_name(RECIPES[r].out));
    for (i = 0; i < RECIPE_IN; i++) if (RECIPES[r].n[i]) n += snprintf(b + n, sizeof(b) - (size_t)n, " %.22s", item_id_name(RECIPES[r].in[i]));
    if (RECIPES[r].table == 2) snprintf(b + n, sizeof(b) - (size_t)n, " at stonecutter");
    return b;
}
static const char *recipe_name(int r) { return item_name(RECIPES[r].out); }
static const char *recipe_word(int r, int c)
{
    static char b[32];
    int i;
    if (!c) return NULL;
    snprintf(b, sizeof(b), "%.30s", item_name(RECIPES[r].in[c - 1]));
    for (i = 0; b[i]; i++) if (b[i] >= 'A' && b[i] <= 'Z') b[i] = (char)(b[i] + 32);
    return b;
}
static int recipe_get(int r, int c, int32_t *v)
{
    if (RECIPES[r].in[0] == B_FIRE) return 0;             /* the ones nobody can make */
    *v = c ? RECIPES[r].n[c - 1] : RECIPES[r].nout;
    return *v > 0;
}
static void recipe_set(int r, int c, int32_t v)
{
    recipe_sum(r);                                        /* steps know a recipe by how it was made */
    if (c) RECIPES[r].n[c - 1] = (uint8_t)v; else RECIPES[r].nout = (uint8_t)v;
}

/* blocks: a block and all its states that had the same number */
#if DATA_VERSION >= 24                                   /* Voxel X 1.9.8: five materials */
#define TIERS 5
#define TIER_WORDS "any", "wood", "copper", "iron", "tungsten", "diamond"
#else
#define TIERS 4
#define TIER_WORDS "any", "wood", "stone", "iron", "diamond"
#endif
static const SxColumn BLOCK_COL[] = { { "Hardness", 0, 254, 1, 1, 10, 1, "" }, { "Gives light", 0, 15, 1, PLAIN }, { "Needs tool", 0, TIERS, 1, 1, 1, 0, "" }, { NULL } };
static const char *block_word(int r, int c)
{
    static const char *const TIER[TIERS + 1] = { TIER_WORDS };
    return c == 2 ? TIER[BLOCKS[r + 1].tier <= TIERS ? BLOCKS[r + 1].tier : TIERS] : NULL;
}
extern uint8_t EMIT_LV[STATE_MAX];            /* core/light.c */
static const char *block_id(int r) { return BLOCKS[r + 1].id_name; }
static const char *block_name(int r) { return BLOCKS[r + 1].name; }
static int block_get(int r, int c, int32_t *v)
{
    const BlockInfo *b = &BLOCKS[r + 1];
    *v = c == 0 ? b->hard : c == 1 ? b->emit : b->tier;
    if (b->liquid || b->hard == 255) return 0;            /* water, lava, bedrock: nothing digs them */
    return c != 2 || b->tool != TOOL_NONE;
}
static void block_set(int r, int c, int32_t v)
{
    int i, was;
    block_get(r, c, &was);
    for (i = 1; i < STATE_COUNT; i++) {
        BlockInfo *b = &BLOCKS[i];
        if (state_base((bid_t)i) != r + 1) continue;
        if (c == 0) { if (b->hard == was) b->hard = (uint8_t)v; }
        else if (c == 2) { if (b->tier == was) b->tier = (uint8_t)v; }
        else if (b->emit == was || i == r + 1) {
            b->emit = (uint8_t)v;
            EMIT_LV[i] = (uint8_t)v;                      /* the light's own copy, once it has one */
            BLOCK_FL[i] = (uint8_t)(v ? BLOCK_FL[i] | BFL_EMIT : BLOCK_FL[i] & ~BFL_EMIT);
        }
    }
}

static SxTable TABLES[] = {
    { "How it plays", NULL, NULL, DIALS, dial_id, dial_name, dial_group, dial_cell, NULL, dial_get, dial_set },
    { "Creatures", "New health is for new ones. Drops: the most they leave.", MOB_COL, MOB_KINDS, mob_id, mob_id, NULL, NULL, NULL, mob_get, mob_set },
    { "Blocks", "Harder takes longer to dig. Light shows on ones placed after.", BLOCK_COL, B_COUNT - 1, block_id, block_name, NULL, NULL, block_word, block_get, block_set },
    { "Items", FOOD_NOTE, ITEM_COL, I_END, item_id, item_name, NULL, NULL, NULL, item_get, item_set },
    { "Recipes", "How many of each part, and how many you get.", RECIPE_COL, 0, recipe_id, recipe_name, NULL, NULL, recipe_word, recipe_get, recipe_set },
    { NULL } };
static void __attribute__((constructor)) count_recipes(void) { TABLES[4].rows = RECIPE_N; }
#else
#define TABLES NULL                           /* older ones have them spread out, fixed in the code */
#endif
#undef SPEED
#undef SHARE
#undef TICKS
#undef HEARTS
#undef FOODS
#undef PLAIN
#undef ONE_IN
#undef TIRED

/* ---------------------------------------------------------------- saved worlds: read only */
static Save *save;
static int save_ok;

static int world_list(const char *sd, int i, SxWorld *w)
{
    char dir[512], path[800];
    WorldMeta m;
    struct dirent *e;
    DIR *d;
    int n = 0;
    snprintf(dir, sizeof(dir), "%svoxel-x/saves", sd);
    if (!(d = opendir(dir))) return 0;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        if (strlen(path) >= sizeof(w->path)) continue;
        if (!save_read_meta(path, &m) || n++ < i) continue;
        strcpy(w->path, path);
        snprintf(w->name, sizeof(w->name), "%.31s", m.name[0] ? m.name : e->d_name);
        closedir(d);
        return 1;
    }
    closedir(d);
    return 0;
}

static void world_close(void) { save_ok = 0; }

static int world_open(const char *path, SxWorld *w)
{
    const Sim *s;
    const char *slash = strrchr(path, '/');
    int n = 0, i;
    save_ok = 0;
    if (!save && !(save = (Save *)calloc(1, sizeof(Save)))) return 0;
    if (!save_open(save, path)) return 0;
    save_ok = 1;
    s = &save->sim;
    memset(w, 0, sizeof(*w));
    snprintf(w->path, sizeof(w->path), "%s", path);
    snprintf(w->name, sizeof(w->name), "%.31s", save->meta.name[0] ? save->meta.name : slash ? slash + 1 : path);
    snprintf(w->line[n++], sizeof(w->line[0]), "%s, terrain %d", save->meta.creative ? "Creative" : "Survival", save->meta.gen_version);
    snprintf(w->line[n++], sizeof(w->line[0]), "Seed %llu", (unsigned long long)save->meta.seed);
    if (save->has_player) {
        snprintf(w->line[n++], sizeof(w->line[0]), "Day %u", (unsigned)(s->time / DAY_TICKS + 1));
        snprintf(w->line[n++], sizeof(w->line[0]), "You're at %d, %d, %d", (int)fx_floor(YOU(s)->pl.x), (int)fx_floor(YOU(s)->pl.y), (int)fx_floor(YOU(s)->pl.z));
    } else snprintf(w->line[n++], sizeof(w->line[0]), "Not played yet");
    snprintf(w->line[n++], sizeof(w->line[0]), "%d saved region%s", save->nlv, save->nlv == 1 ? "" : "s");
    if (save->readonly && save->meta.data_version > DATA_VERSION)
        snprintf(w->line[n++], sizeof(w->line[0]), "Made by a newer version of the game");
    if (save->has_player) {
        strcpy(w->place[w->places].name, "You");
        w->place[w->places].x = fx_floor(YOU(s)->pl.x);
        w->place[w->places++].z = fx_floor(YOU(s)->pl.z);
        strcpy(w->place[w->places].name, "Start");
        w->place[w->places].x = s->spawn_x;
        w->place[w->places++].z = s->spawn_z;
    } else { strcpy(w->place[0].name, "Start"); w->place[0].x = w->place[0].z = 0; w->places = 1; }
    strcpy(w->place[w->places].name, "Ashlands");
    w->place[w->places].x = NETHER_MID;
    w->place[w->places++].z = 0;
    for (i = 0; i < n; i++) w->line[i][sizeof(w->line[0]) - 1] = 0;
    return 1;
}

static int world_tile(int32_t tx, int32_t tz, uint16_t px[256])
{
    static bid_t sec[WORLD_SECS_Y][SEC_CELLS];
    static int16_t high[256];
    int sy, i, saved = 0, x, z, y, nether = IN_NETHER(tx * 16);
    if (!save_ok) return 0;
    for (sy = 0; sy < WORLD_SECS_Y; sy++) {
        if (save_load_section(save, tx, sy, tz, sec[sy]) == SAVE_OK) saved = 1;
        else gen_section(save->meta.seed, save->meta.gen_version, tx, sy, tz, sec[sy]);
    }
    for (z = 0; z < 16; z++) for (x = 0; x < 16; x++) {
#define AT(y) sec[(y) >> 4][CIDX(x, (y) & 15, z)]
        y = WORLD_H - 1;
        if (nether) while (y > 0 && AT(y) != B_AIR) y--;     /* the Nether has a roof: look at the floor under it */
        while (y > 0 && (AT(y) == B_AIR || map_colour_of(AT(y)) == MC_NONE)) y--;
        high[z << 4 | x] = (int16_t)y;
        i = map_colour_of(AT(y));
        px[z << 4 | x] = (uint16_t)i;
    }
    for (i = 0; i < 256; i++) {                              /* shaded by the step up or down from the block to the north */
        int up = i >= 16 ? high[i] - high[i - 16] : 0;
        uint8_t c[3];
        map_rgb(px[i] * 4 + (up > 0 ? 2 : up < 0 ? 0 : 1), c);
        px[i] = (uint16_t)(0x8000 | c[0] >> 3 | (c[1] >> 3) << 5 | (c[2] >> 3) << 10);
    }
    return saved ? 2 : 1;
}

const SxGameInfo sx_info = {
    .name = "Voxel X", .version = SX_GAME_VERSION, .about = "Dig, build and survive", .cover = 100,
    .meter = meter, .tex_count = tex_count, .tex_get = tex_get, .scene_names = SCENES, .scene = scene,
    .world_list = world_list, .world_open = world_open, .world_tile = world_tile, .world_close = world_close,
    .step_bytes = STEP, .steps_a_second = 20, .facts = FACTS, .look = look, .run = run, .into = into, .busy = busy,
    .save_now = save_now, .start_from = start_from, .choices = choices, .place = place, .place_right = place_right, .ready = READY, .tables = TABLES, .creature = creature, .show = show, .eye = eye
};
