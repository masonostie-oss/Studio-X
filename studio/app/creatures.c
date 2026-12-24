/* The creature viewer: any creature of the game on an empty stage, turned and posed, drawn by the game itself on a scratch copy,
 * with its size beside the player's and what one costs the DSi. New creatures are in the list as soon as the game has them.
 * SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <string.h>

#define LIST_W SX_W
#define ROWS 12
#define BOX_Y (TOP_Y + ROWS * 20 + 4)
#define ROW_Y (TOP_Y + SX_WIDE_H + 3)
#define WIDE_X (PANEL_X + 3)
#define TURNS 8                               /* a cost is the most of so many sides */
#define SETTLE 8

void creatures_leave(Studio *s)
{
    Zoo *z = &s->zoo;
    int i;
    for (i = 0; i < 2; i++) { if (z->g[i]) s->host->close(i + 1); z->g[i] = NULL; z->ready[i] = z->frame[i] = 0; }
    z->why[0] = 0;
}
void creatures_forget(Studio *s) { creatures_leave(s); memset(&s->zoo, 0, sizeof(s->zoo)); }

/* the DSi's copy (0) or the PC's (1), opened and brought to the stage: 1 = there */
static int stage(Studio *s, int k, uint32_t since)
{
    Zoo *z = &s->zoo;
    const char *why = "";
    if (z->ready[k]) return 1;
    if (!z->g[k]) {
        if (!(z->g[k] = s->host->open(s->which + (k ? PC_SIDE : 0), k + 1, &why))) { snprintf(z->why, sizeof(z->why), "%s", why); return 0; }
        z->frame[k] = 0;
    }
    while (s->host->us() - since < 12000) {
        SxInput in;
        memset(&in, 0, sizeof(in));
        if (z->frame[k] > 20000 || z->g[k]->stats->fatal) { snprintf(z->why, sizeof(z->why), "It never got into the game."); return 0; }
        if (!z->g[k]->info->show(-1, 0, 0, 0, z->frame[k]++, &in)) {
            z->g[k]->listen(SX_GIVE);                     /* no steps are ever given, so from here on everything stands still */
            return z->ready[k] = 1;
        }
        if (k) in.keys |= SX_UNSEEN;
        z->g[k]->step(&in);
    }
    return 0;
}
static int32_t good_distance(const SxCreature *c) { int32_t n = c->wide > c->tall ? c->wide : c->tall; return n < 5000 ? 7000 : n * 5 / 4 + 1500; }
static void pose(Zoo *z, int k, int which, int what, int32_t turn, int32_t away)
{
    SxInput in;
    memset(&in, 0, sizeof(in));
    z->g[k]->info->show(which, what, turn, away, z->frame[k]++, &in);
    z->g[k]->step(&in);
}
/* what each costs: the stage with it, less the stage without, from the side where that is most */
static int measure(Studio *s, uint32_t since)
{
    Zoo *z = &s->zoo;
    const SxStats *t = z->g[0]->stats;
    while (z->measured < z->n && s->host->us() - since < 14000) {
        ZooCost *q = &z->cost[z->measured];
        int32_t away = good_distance(&z->c[z->measured]);
        int i = z->m_frame++;
        if (!i) memset(q, 0, sizeof(*q));
        if (i < SETTLE) {                                 /* nobody there, seen from the same place */
            pose(z, 0, -2 - z->measured, 0, 0, away);
            q->empty = t->polys;
            q->empty_verts = t->verts;
        } else {
            pose(z, 0, z->measured, 0, (i - SETTLE) / 2 * (65536 / TURNS) + 3000, away);
            if (t->polys - q->empty > q->polys) q->polys = t->polys - q->empty;
            if (t->verts - q->empty_verts > q->verts) q->verts = t->verts - q->empty_verts;
        }
        if (z->m_frame >= SETTLE + TURNS * 2) { z->m_frame = 0; z->measured++; }
    }
    return z->measured >= z->n;
}

static void blocks(char *b, size_t n, int32_t v) { snprintf(b, n, "%d.%d", (int)((v + 205) / 4096), (int)((v + 205) % 4096 * 10 / 4096)); }
/* its size next to the player's, and what it costs */
static void about(Studio *s, OwCanvas *c, int i)
{
    Zoo *z = &s->zoo;
    const SxCreature *q = &z->c[i];
    const ZooCost *k = &z->cost[i];
    int x = SCREEN_X + 8, y = BOX_Y + 7, foot = BOX_Y + 88, px;
    int32_t big = q->tall > 7373 ? q->tall : 7373;        /* the player is 1.8 blocks tall, 0.6 wide */
    char w[16], t[16], b[64];
    ow_fill(c, SCREEN_X, BOX_Y, LIST_W, TOP_Y + BODY_H - BOX_Y, PANEL);
    st_text(c, x, y, q->name, INK);
    blocks(w, sizeof(w), q->wide); blocks(t, sizeof(t), q->tall);
    snprintf(b, sizeof(b), "%s blocks tall", t);
    st_text(c, x, y + 16, b, DIM);
    snprintf(b, sizeof(b), "%s across", w);
    st_text(c, x, y + 28, b, DIM);
    px = SCREEN_X + 150;
#define PIX(v) ((int)((int64_t)(v) * 72 / big))
    ow_fill(c, px - 6, foot, 108, 1, LINE);
    ow_fill(c, px, foot - PIX(7373), PIX(2458) > 2 ? PIX(2458) : 2, PIX(7373), DIM);
    {
        int wide = PIX(q->wide) > 72 ? 72 : PIX(q->wide);
        ow_fill(c, px + PIX(2458) + 8, foot - PIX(q->tall), wide < 2 ? 2 : wide, PIX(q->tall) < 1 ? 1 : PIX(q->tall), GOOD);
    }
#undef PIX
    st_text(c, px - 4, foot + 4, "you", DIM);
    if (z->measured <= i) return;
    snprintf(b, sizeof(b), "One costs %d polygons", k->polys);
    st_text(c, x, foot + 18, b, INK);
    if (k->polys > 0) snprintf(b, sizeof(b), "%d up close would fill the DSi", SX_POLY_MAX / k->polys);
    else snprintf(b, sizeof(b), "Nothing of it is seen");
    st_text(c, x, foot + 31, b, DIM);
    snprintf(b, sizeof(b), "The game has at most %d at once", q->most);
    st_text(c, x, foot + 44, b, DIM);
}

void creatures_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    Zoo *z = &s->zoo;
    const SxGameInfo *info = s->game->info;
    const SxCreature *q;
    uint32_t t = s->host->us();
    char b[64];
    int i, x, k, there = 0;
    ow_fill(c, SCREEN_X, TOP_Y, LIST_W, BODY_H, PANEL);
    ow_fill(c, PANEL_X, TOP_Y, PANEL_W, SX_WIDE_H, PANEL);
    if (!info->creature || !info->show || !s->game->listen) { st_text(c, SCREEN_X + 10, TOP_Y + 10, "This game has no creatures to show yet.", INK); return; }
    if (z->of != s->which + 1) {                          /* another version: its own list */
        creatures_forget(s);
        z->of = s->which + 1;
        z->turning = 1;
        z->turn = 5000;
        while (z->n < ZOO_MAX && info->creature(z->n, &z->c[z->n])) z->n++;
        if (z->n) z->away = good_distance(&z->c[0]);
    }
    if (!z->n) return;
    i = z->sel + in->dy;                                  /* the arrow keys go through them */
    if (i >= 0 && i < z->n && i != z->sel) {
        z->sel = i;
        if (i < z->scroll) z->scroll = i;
        if (i >= z->scroll + ROWS) z->scroll = i - ROWS + 1;
        z->pose = 0;
        z->away = good_distance(&z->c[i]);
    }
    if (in->ptr_x < PANEL_X) z->scroll -= in->wheel;
    else if (in->wheel) { z->away -= z->away / 8 * in->wheel; z->away = z->away < 4000 ? 4000 : z->away > 7 * 4096 ? 7 * 4096 : z->away; }
    if (z->scroll > z->n - ROWS) z->scroll = z->n - ROWS;
    if (z->scroll < 0) z->scroll = 0;
    for (i = z->scroll; i < z->n && i < z->scroll + ROWS; i++) {
        if (i < z->measured) snprintf(b, sizeof(b), "%d", z->cost[i].polys);
        else b[0] = 0;
        if (st_row(s, c, SCREEN_X, TOP_Y + (i - z->scroll) * 20, LIST_W, z->c[i].name, b, DIM, i == z->sel)) {
            z->sel = i;
            z->pose = 0;
            z->away = good_distance(&z->c[i]);
        }
    }
    about(s, c, z->sel);
    q = &z->c[z->sel];

    /* a press on the picture turns it by hand */
    if (s->touching == 4) {
        if (z->grabbed) z->turn = (z->turn + (in->ptr_x - z->grab_x) * 300) & 65535;
        z->turning = 0;
        z->grab_x = in->ptr_x;
        z->grabbed = 1;
    } else z->grabbed = 0;
    if (z->turning) z->turn = (z->turn + 180) & 65535;

    k = z->pc;
    if (z->why[0]) st_text(c, WIDE_X + 14, TOP_Y + 14, z->why, AMBER);
    else if (!stage(s, 0, t)) st_text(c, WIDE_X + 14, TOP_Y + 14, "Setting up an empty stage...", INK);
    else if (!measure(s, t)) {
        snprintf(b, sizeof(b), "Counting what each one costs, %d of %d...", z->measured, z->n);
        st_text(c, WIDE_X + 14, TOP_Y + 14, b, INK);
    } else if (!stage(s, k, t)) st_text(c, WIDE_X + 14, TOP_Y + 14, z->why[0] ? z->why : "Getting the PC version ready...", INK);
    else there = 1;
    if (there) {
        pose(z, k, z->sel, z->pose, z->turn, z->away);
        if (z->g[k]->stats->fatal) snprintf(z->why, sizeof(z->why), "%.90s", z->g[k]->stats->fatal);
        if (k) st_blit(c, WIDE_X, TOP_Y, z->g[k]->wide, SX_WIDE_W, SX_WIDE_H); else st_twice(c, WIDE_X, TOP_Y, z->g[k]->top);
    }

    if (in->picture && there) studio_tab_picture(s, c, "creature");
    for (i = 0, x = WIDE_X; q->pose && q->pose[i]; i++) {
        int w = ow_text_w(q->pose[i], 1) + 14;
        if (ow_ui_button_lit(&s->ui, c, x, ROW_Y, w, 18, q->pose[i], i == z->pose)) z->pose = i;
        x += w + 3;
    }
    if (ow_ui_button_lit(&s->ui, c, STUDIO_W - 8 - 54, ROW_Y, 54, 18, "Turning", z->turning)) z->turning = !z->turning;
    if (studio_file(s->host, s->which + PC_SIDE) && ow_ui_button_lit(&s->ui, c, STUDIO_W - 8 - 148, ROW_Y, 90, 18, z->pc ? "Show the DSi" : "Show the PC", z->pc)) { z->pc = !z->pc; z->why[0] = 0; }
}
