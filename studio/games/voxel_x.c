/* Voxel X in Studio-X: its name, its own meters, and its pictures for the texture viewer. The game itself is built
 * from its repo unchanged; this file only reads. SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include "app/app.h"                          /* Voxel X's */
#include "../nds/sx_int.h"

const char sx_game_name[] = "Voxel X", sx_game_version[] = SX_GAME_VERSION;

/* plat/ds/main.c is built with app_scene renamed to this, so the world it draws can be read without asking twice */
static const World *world;
void sx_voxel_scene(Scene *s);
void sx_voxel_scene(Scene *s) { app_scene(s); if (s->w) world = s->w; }

int sx_game_meter(int i, SxMeter *m)
{
    if (i || !world || world->chunks_total <= 0) return 0;
    m->name = "Ground shapes";                /* the pool every section's mesh is cut from */
    m->unit = "pieces";
    m->used = (uint32_t)(world->chunks_total - world->chunks_free);
    m->max = (uint32_t)world->chunks_total;
    return 1;
}

int sx_game_tex_count(void) { return T_COUNT + I_END - I_STICK; }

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

int sx_game_tex_get(int i, SxTex *t)
{
    int w, h;
    if (i < 0 || i >= sx_game_tex_count()) return 0;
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
