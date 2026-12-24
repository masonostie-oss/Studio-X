/* Voxel X in Studio-X: its name, its own meters, its pictures, its stress scenes and its saved worlds. The game itself is
 * built from its repo unchanged; this file only reads, but for the stress scenes, which run on a scratch copy.
 * SPDX-License-Identifier: MIT */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app/app.h"                          /* Voxel X's */
#include "sx_int.h"

/* plat/ds/main.c is built with app_scene renamed to this, so the world it draws can be read without asking twice */
static World *world;
static int in_game;
void sx_voxel_scene(Scene *s);
void sx_voxel_scene(Scene *s) { app_scene(s); if (s->w) world = s->w; in_game = s->draw3d; }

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
        const uint8_t *x = BLOCKS[b].tex;
        int all = x[0] == x[1] && x[0] == x[2] && x[0] == x[3] && x[0] == x[4] && x[0] == x[5];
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
    t->has_dsi = sx_gx_texture(i + 1, SX_TEX_SIDE, t->dsi, &w, &h, &t->dsi_bytes, &t->dsi_pal_bytes, &t->dsi_format)
                 && w == t->w && h == t->h;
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
    s->pl.x = x; s->pl.y = y; s->pl.z = z;
    s->pl.vx = s->pl.vy = s->pl.vz = 0;
    s->fall_top = y;
}

/* from the title into any world, with the buttons, in a fixed shuffle, so a new menu layout doesn't matter; then the
 * world is made over from one seed, so every version is tested on the same land */
static int enter(int frame, SxInput *in)
{
    static uint32_t r;
    static int downs, t, ready;
    if (!frame) { r = 7; downs = t = ready = 0; }
    if (!in_game || !world) {
        ready = 0;
        if (t == 0) { r = r * 1103515245u + 12345u; downs = (int)(r >> 16 & 7); }
        if (t < downs * 5) in->keys = t % 5 < 2 ? SX_DOWN : 0;
        else in->keys = t < downs * 5 + 3 ? ((r >> 20 & 7) > 1 ? SX_A : r >> 20 & 1 ? SX_START : SX_B) : 0;
        if (++t > downs * 5 + 16) t = 0;
        return frame < 20000;
    }
    if (!ready++) {
        int gen = GEN_VERSION < 6 ? GEN_VERSION : 6;     /* 6: the land of 0.9.5 to 1.x, the same in all of them */
        world_reset(world, STRESS_SEED, NULL);
        world->gen = (uint16_t)gen;
        sim_init(app_sim(), 1);
        app_sim()->time = 6000;
        app_sim()->pl.flying = 1;
        stand(app_sim(), FXI(8), FXI(100), FXI(8));
    }
    if (ready == 190 && ground(8, 8) > 0) {              /* down onto the land, to play from there */
        app_sim()->pl.flying = 0;
        app_sim()->pl.pitch = 0;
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
        s->pl.flying = 1;
        s->pl.pitch = 0;
        stand(s, FXI(cx) + 2048, FXI(100), FXI(cz) + 2048);
    }
    if (!down) {                                          /* wait in the air for the land, then come down onto it */
        int g = ground(cx, cz);
        if (frame > 1500) return 0;
        if (g < 0 || world_missing(world)) { stand(s, FXI(cx) + 2048, FXI(100), FXI(cz) + 2048); s->pl.flying = 1; return 1; }
        if (i == NETHER) {                                /* a gap in the rock, from the middle up */
            for (g = 40; g < 110 && (world_get(world, cx, g, cz) != B_AIR || world_get(world, cx, g + 1, cz) != B_AIR
                                     || world_get(world, cx, g + 2, cz) != B_AIR); g++) ;
            g--;
        }
        down = frame + 1;
        s->pl.flying = i == HIGH || i == NETHER;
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
    s->health = HEALTH_MAX;
    switch (i) {
    case CROWD: s->pl.yaw = (uint16_t)fx_sin((uint16_t)(k * 256)); break;    /* a little to each side; they are toward +z */
    case BOOM: s->pl.yaw = 0; break;
    case SPRINT:
        s->pl.yaw = (uint16_t)(k / 300 * 8192);
        in->keys = SX_UP | (k % 40 < 3 ? SX_A : 0) | (k == 5 ? SX_SELECT : 0);
        break;
    default: s->pl.yaw = (uint16_t)(k * 65536 / len); break;
    }
    if (i == HIGH || i == NETHER) {
        s->pl.vx = s->pl.vy = s->pl.vz = 0;
        s->pl.flying = 1;
        s->pl.pitch = i == HIGH ? -4000 : 0;
    }
    return 2;
}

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
    if (!save && !(save = (Save *)malloc(sizeof(Save)))) return 0;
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
        snprintf(w->line[n++], sizeof(w->line[0]), "You're at %d, %d, %d", (int)fx_floor(s->pl.x), (int)fx_floor(s->pl.y), (int)fx_floor(s->pl.z));
    } else snprintf(w->line[n++], sizeof(w->line[0]), "Not played yet");
    snprintf(w->line[n++], sizeof(w->line[0]), "%d saved region%s", save->nlv, save->nlv == 1 ? "" : "s");
    if (save->readonly && save->meta.data_version > DATA_VERSION)
        snprintf(w->line[n++], sizeof(w->line[0]), "Made by a newer version of the game");
    if (save->has_player) {
        strcpy(w->place[w->places].name, "You");
        w->place[w->places].x = fx_floor(s->pl.x);
        w->place[w->places++].z = fx_floor(s->pl.z);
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
    .world_list = world_list, .world_open = world_open, .world_tile = world_tile, .world_close = world_close
};
