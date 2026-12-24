/* The world viewer: a saved world as a map from above, to drag and zoom. It only ever reads. See studio.h.
 * SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIST_W 208
#define MAP_X (LIST_W + 14)
#define MAP_Y 26
#define MAP_W (STUDIO_W - MAP_X - 8)
#define MAP_H (STUDIO_H - MAP_Y - 24)
#define LIST_ROWS 9
#define WORLDS_MAX 64

void worlds_forget(Studio *s)
{
    if (s->world_open && s->game && s->game->world_close) s->game->world_close();
    s->world_open = s->listed = s->nworlds = s->world_scroll = 0;
}

static void read_list(Studio *s)
{
    s->listed = 1;
    s->nworlds = 0;
    if (!s->worlds && !(s->worlds = (SxWorld *)malloc(WORLDS_MAX * sizeof(SxWorld)))) return;
    while (s->nworlds < WORLDS_MAX && s->game->world_list("sd/", s->nworlds, &s->worlds[s->nworlds])) s->nworlds++;
}

static void open_world(Studio *s, const char *path)
{
    if (s->world_open) s->game->world_close();
    s->world_open = 0;
    if (!s->tiles && !(s->tiles = (MapTile *)malloc(TILE_CACHE * sizeof(MapTile)))) return;
    memset(s->tiles, 0, TILE_CACHE * sizeof(MapTile));
    if (!s->game->world_open(path, &s->info)) { studio_say(s, "That isn't a world this version of the game can open."); return; }
    s->world_open = 1;
    s->mx = s->info.places ? s->info.place[0].x * 16 + 8 : 8;
    s->mz = s->info.places ? s->info.place[0].z * 16 + 8 : 8;
}

static MapTile *slot(Studio *s, int32_t tx, int32_t tz) { return &s->tiles[(tx & 127) | (tz & 63) << 7]; }

/* the tiles in view that aren't made yet, from the middle outwards, for about 9 ms a frame */
static void fill(Studio *s)
{
    uint32_t t = s->host->us();
    int32_t cx = s->mx >> 8, cz = s->mz >> 8;             /* 16 x 16 blocks, in sixteenths */
    int px = s->zoom < 0 ? 8 : 16 << s->zoom, rx = MAP_W / 2 / px + 1, rz = MAP_H / 2 / px + 1, ring, i;
    s->loading = 0;
    for (ring = 0; ring <= (rx > rz ? rx : rz); ring++) for (i = 0; i < (ring ? ring * 8 : 1); i++) {
        int side = ring ? i / (ring * 2) : 0, a = ring ? i % (ring * 2) - ring : 0;
        int dx = side == 0 ? a : side == 1 ? ring : side == 2 ? -a : -ring, dz = side == 0 ? -ring : side == 1 ? a : side == 2 ? ring : -a;
        MapTile *q;
        if (dx < -rx || dx > rx || dz < -rz || dz > rz) continue;
        q = slot(s, cx + dx, cz + dz);
        if (q->state && q->x == cx + dx && q->z == cz + dz) continue;
        if (s->host->us() - t > 9000) { s->loading = 1; return; }
        q->x = cx + dx; q->z = cz + dz;
        q->state = (uint8_t)(1 + s->game->world_tile(q->x, q->z, q->px));
    }
}

static void draw_map(Studio *s, OwCanvas *c)
{
    int x, y, sh = s->zoom + 1, i, k;                        /* two blocks take 1 << sh pixels */
    int32_t left = s->mx - (MAP_W / 2 * 32 >> sh), top = s->mz - (MAP_H / 2 * 32 >> sh);
    for (y = 0; y < MAP_H; y++) {
        int32_t bz = (top + (y * 32 >> sh)) >> 4, last = 0x7FFFFFFF;
        const MapTile *q = NULL;
        uint16_t *out = c->px + (MAP_Y + y) * c->w + MAP_X;
        for (x = 0; x < MAP_W; x++) {
            int32_t bx = (left + (x * 32 >> sh)) >> 4;
            uint16_t v = BACK;
            if (bx >> 4 != last) { last = bx >> 4; q = slot(s, last, bz >> 4); if (q->state < 2 || q->x != last || q->z != bz >> 4) q = NULL; }
            if (q) {
                v = q->px[(bz & 15) << 4 | (bx & 15)];
                if (s->show_saved && q->state == 2) v = (uint16_t)(v >> 1 & 0x3DEF);       /* untouched land, darker */
            }
            out[x] = v | 0x8000;
        }
    }
    for (k = 0; k < 2; k++) for (i = 0; i < s->info.places; i++) {      /* the marks, then their names over them */
        int px, py, w = ow_text_w(s->info.place[i].name, 1);
        int64_t dx = ((int64_t)s->info.place[i].x * 16 + 8 - left) * (1 << sh), dz = ((int64_t)s->info.place[i].z * 16 + 8 - top) * (1 << sh);
        if (dx < 0 || dz < 0 || dx / 32 >= MAP_W - 4 || dz / 32 >= MAP_H - 4) continue;
        px = MAP_X + (int)(dx / 32); py = MAP_Y + (int)(dz / 32);
        if (px < MAP_X + 4 || py < MAP_Y + 16) continue;
        if (!k) {
            ow_fill(c, px - 3, py - 3, 7, 7, 0x8000);
            ow_fill(c, px - 2, py - 2, 5, 5, i ? AMBER : RED);
        } else if (px + 8 + w < MAP_X + MAP_W && py + 8 < MAP_Y + MAP_H)
            st_text(c, i ? px + 7 : px - 3, i ? py - 3 : py - 14, s->info.place[i].name, INK);
    }
}

void worlds_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const SxGame *g = s->game;
    char b[96];
    int i, y = TOP_Y, over;
    ow_fill(c, 8, y, LIST_W, BODY_H, PANEL);
    if (!g->world_list) { st_text(c, 16, y + 8, "This game has no", INK); st_text(c, 16, y + 20, "worlds to show.", INK); return; }
    if (!s->listed) read_list(s);
    if (in->dropped && in->dropped[0]) open_world(s, in->dropped);

    st_text(c, 16, y + 8, "Saved worlds", INK);
    if (ow_ui_button(&s->ui, c, 8 + LIST_W - 66, y + 3, 62, 18, "Refresh")) read_list(s);
    y += 26;
    over = in->ptr_x < 8 + LIST_W;
    if (over) s->world_scroll -= in->wheel;
    if (s->world_scroll > s->nworlds - LIST_ROWS) s->world_scroll = s->nworlds - LIST_ROWS;
    if (s->world_scroll < 0) s->world_scroll = 0;
    for (i = s->world_scroll; i < s->nworlds && i < s->world_scroll + LIST_ROWS; i++, y += 20) {
        snprintf(b, sizeof(b), "%.30s", s->worlds[i].name);
        if (ow_ui_button_lit(&s->ui, c, 14, y, LIST_W - 12, 19, b, s->world_open && !strcmp(s->worlds[i].path, s->info.path))) open_world(s, s->worlds[i].path);
    }
    if (!s->nworlds) { st_text(c, 16, y + 2, "None in the sd folder yet.", DIM); y += 16; }
    y += 6;
    st_text(c, 16, y, "Or drop a world's folder on", DIM);
    st_text(c, 16, y + 12, "this window, from a DSi's SD", DIM);
    st_text(c, 16, y + 24, "card or the PC game.", DIM);
    y += 44;
    if (!s->world_open) {
        st_text(c, MAP_X + 8, MAP_Y + 8, "Pick a world to see it from above.", INK);
        st_text(c, MAP_X + 8, MAP_Y + 24, "Worlds are only read here, never changed.", DIM);
        return;
    }
    ow_fill(c, 14, y - 5, LIST_W - 12, 1, LINE);
    st_text(c, 16, y + 2, s->info.name, INK);
    y += 16;
    for (i = 0; i < SX_WORLD_LINES && s->info.line[i][0]; i++, y += 12) {
        snprintf(b, sizeof(b), "%.31s", s->info.line[i]);
        st_text(c, 16, y, b, DIM);
    }

    /* dragging, the wheel and the arrow keys */
    over = ow_ui_inside(in->ptr_x, in->ptr_y, MAP_X, MAP_Y, MAP_W, MAP_H);
    if (!in->ptr_down) s->map_grab = 0;
    else if (over && s->ui.press_x == in->ptr_x && s->ui.press_y == in->ptr_y && !s->map_grab) {
        s->map_grab = 1;
        s->grab_x = in->ptr_x; s->grab_y = in->ptr_y;
        s->grab_mx = s->mx; s->grab_mz = s->mz;
    }
    if (s->map_grab) {
        s->mx = s->grab_mx - ((in->ptr_x - s->grab_x) * 32 >> (s->zoom + 1));
        s->mz = s->grab_mz - ((in->ptr_y - s->grab_y) * 32 >> (s->zoom + 1));
    }
    s->mx += in->dx * (48 * 32 >> (s->zoom + 1));
    s->mz += in->dy * (48 * 32 >> (s->zoom + 1));
    if (over && in->wheel) {
        int z = s->zoom + (in->wheel > 0 ? 1 : -1), dx = in->ptr_x - MAP_X - MAP_W / 2, dy = in->ptr_y - MAP_Y - MAP_H / 2;
        if (z >= -1 && z <= 2) {                          /* the block under the pointer stays there */
            s->mx += (dx * 32 >> (s->zoom + 1)) - (dx * 32 >> (z + 1));
            s->mz += (dy * 32 >> (s->zoom + 1)) - (dy * 32 >> (z + 1));
            s->zoom = z;
        }
    }
    fill(s);
    draw_map(s, c);

    y = MAP_Y + MAP_H + 2;
    ow_fill(c, MAP_X, y, MAP_W, 20, PANEL);
    if (over) snprintf(b, sizeof(b), "x %d, z %d", (int)((s->mx + ((in->ptr_x - MAP_X - MAP_W / 2) * 32 >> (s->zoom + 1))) >> 4),
                       (int)((s->mz + ((in->ptr_y - MAP_Y - MAP_H / 2) * 32 >> (s->zoom + 1))) >> 4));
    else snprintf(b, sizeof(b), s->loading ? "Drawing the map..." : "Drag to move, wheel to zoom");
    st_text(c, MAP_X + 8, y + 6, b, over ? INK : DIM);
    i = MAP_X + 184;
    for (over = 0; over < s->info.places; over++) {
        int w = ow_text_w(s->info.place[over].name, 1) + 14;
        if (ow_ui_button(&s->ui, c, i, y + 1, w, 18, s->info.place[over].name)) { s->mx = s->info.place[over].x * 16 + 8; s->mz = s->info.place[over].z * 16 + 8; }
        i += w + 3;
    }
    if (ow_ui_button(&s->ui, c, STUDIO_W - 72, y + 1, 30, 18, "-") && s->zoom > -1) s->zoom--;
    if (ow_ui_button(&s->ui, c, STUDIO_W - 40, y + 1, 30, 18, "+") && s->zoom < 2) s->zoom++;
    if (ow_ui_button_lit(&s->ui, c, STUDIO_W - 206, y + 1, 130, 18, "Dim unsaved land", s->show_saved)) s->show_saved = !s->show_saved;
}
