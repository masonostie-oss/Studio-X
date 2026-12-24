/* Jump to a scene: pick a place, a time, what you carry, and be there. It opens in a practice world on its own scratch card,
 * never one of the player's. What can be picked comes from the game. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_NAME "scenes.txt"
#define LIST_W 292
#define ROWS 17
#define RIGHT_X (8 + LIST_W + 8)
#define RIGHT_W (STUDIO_W - RIGHT_X - 8)

/* ---------------------------------------------------------------- picks, by name in files and by number here */
static int options(const SxChoice *c) { int n = 0; while (c->option[n]) n++; return n; }
static void name_picks(const SxGame *g, const int *pick, char out[SX_CHOICES][PICK_LEN])
{
    const SxChoice *c = g->info->choices();
    int i;
    for (i = 0; i < SX_CHOICES && c[i].name; i++) snprintf(out[i], PICK_LEN, "%s", c[i].option[pick[i]]);
}
/* 1 = this version has them all; gone (or NULL) marks the ones it doesn't, which stay at the first option */
static int find_picks(const SxGame *g, char name[SX_CHOICES][PICK_LEN], int *pick, int *gone)
{
    const SxChoice *c = g->info->choices();
    char have[PICK_LEN];
    int i, k, all = 1;
    for (i = 0; i < SX_CHOICES; i++) { pick[i] = 0; if (gone) gone[i] = 0; }
    for (i = 0; i < SX_CHOICES && c[i].name; i++) {
        if (!name[i][0]) continue;
        for (k = 0; c[i].option[k]; k++) { snprintf(have, sizeof(have), "%s", c[i].option[k]); if (!strcmp(have, name[i])) break; }
        if (c[i].option[k]) pick[i] = k;
        else { all = 0; if (gone) gone[i] = 1; }
    }
    return all;
}
static void set_pick(const SxGame *g, SavedScene *q, const char *what)       /* "Place=Desert" */
{
    const SxChoice *c = g->info->choices();
    size_t n = strcspn(what, "=");
    int i;
    for (i = 0; what[n] && i < SX_CHOICES && c[i].name; i++)
        if (strlen(c[i].name) == n && !memcmp(c[i].name, what, n)) snprintf(q->pick[i], PICK_LEN, "%s", what + n + 1);
}

/* ---------------------------------------------------------------- the list: the game's own, then the player's */
static SavedScene *more(Studio *s) { return s->nsaved < SAVED_MAX ? memset(&s->saved_scene[s->nsaved++], 0, sizeof(SavedScene)) : NULL; }
static void select_scene(Studio *s, int i)
{
    s->scene_sel = i;
    if (i < s->nsaved) find_picks(s->game, s->saved_scene[i].pick, s->pick, s->gone);
}
/* a line "[Voxel X] name": the name if it is this game's, "" if another's, NULL if it is no such line */
static const char *head_of(const char *line, const char *game)
{
    const char *e;
    if (line[0] != '[' || !(e = strchr(line, ']'))) return NULL;
    if ((size_t)(e - line - 1) != strlen(game) || memcmp(line + 1, game, strlen(game)) || e[1] != ' ') return "";
    return e + 2;
}
static void read_scenes(Studio *s)
{
    const SxGameInfo *info = s->game->info;
    SavedScene *q = NULL;
    char line[256], *t;
    const char *h;
    FILE *f;
    int i;
    s->nsaved = s->scene_scroll = 0;
    s->scenes_of = s->which + 1;
    if (!s->saved_scene && !(s->saved_scene = (SavedScene *)malloc(SAVED_MAX * sizeof(SavedScene)))) return;
    for (i = 0; info->ready && info->ready[i] && (q = more(s)); i++) {
        snprintf(line, sizeof(line), "%s", info->ready[i]);
        q->ready = 1;
        t = strtok(line, "|");
        snprintf(q->name, sizeof(q->name), "%.31s", t ? t : "");
        while ((t = strtok(NULL, "|")) != NULL) set_pick(s->game, q, t);
    }
    if ((f = fopen(FILE_NAME, "rb")) != NULL) {
        for (q = NULL; fgets(line, sizeof(line), f); ) {
            line[strcspn(line, "\r\n")] = 0;
            if ((h = head_of(line, info->name)) != NULL) {
                q = h[0] ? more(s) : NULL;
                if (q) snprintf(q->name, sizeof(q->name), "%.31s", h);
            } else if (q) set_pick(s->game, q, line);
        }
        fclose(f);
    }
    if (s->nsaved) select_scene(s, 0);
}
/* the file again: other games' scenes as they were, then this one's */
static int write_scenes(Studio *s)
{
    const SxGameInfo *info = s->game->info;
    const SxChoice *c = info->choices();
    char line[256];
    FILE *f = fopen(FILE_NAME ".new", "wb"), *old = fopen(FILE_NAME, "rb");
    const char *h;
    int i, k, ours = 0, ok;
    if (!f) { if (old) fclose(old); return 0; }
    while (old && fgets(line, sizeof(line), old)) {
        if ((h = head_of(line, info->name)) != NULL) ours = h[0] != 0;
        if (!ours) fputs(line, f);
    }
    if (old) fclose(old);
    for (i = 0; i < s->nsaved; i++) if (!s->saved_scene[i].ready) {
        fprintf(f, "[%s] %s\r\n", info->name, s->saved_scene[i].name);
        for (k = 0; k < SX_CHOICES && c[k].name; k++) if (s->saved_scene[i].pick[k][0]) fprintf(f, "%s=%s\r\n", c[k].name, s->saved_scene[i].pick[k]);
        fputs("\r\n", f);
    }
    ok = !ferror(f);
    if (fclose(f) || !ok) return 0;
    remove(FILE_NAME);
    return !rename(FILE_NAME ".new", FILE_NAME);
}
void scene_save(Studio *s, const char *name)
{
    SavedScene *q = NULL;
    char b[96];
    int i;
    for (i = 0; i < s->nsaved; i++) if (!s->saved_scene[i].ready && !strcmp(s->saved_scene[i].name, name)) q = &s->saved_scene[i];
    if (!q) q = more(s);
    if (!q) { studio_say(s, "The list is full. Delete one first."); return; }
    q->state = 0;
    snprintf(q->name, sizeof(q->name), "%.31s", name);
    name_picks(s->game, s->pick, q->pick);
    s->scene_sel = (int)(q - s->saved_scene);
    if (s->scene_sel >= s->scene_scroll + ROWS) s->scene_scroll = s->scene_sel - ROWS + 1;
    memset(s->gone, 0, sizeof(s->gone));
    snprintf(b, sizeof(b), write_scenes(s) ? "Scene saved: %.40s" : "Could not write scenes.txt. Is the folder writable?", q->name);
    studio_say(s, b);
}

/* ---------------------------------------------------------------- going there */
void scene_home(Studio *s)
{
    if (!s->home) return;
    studio_end_replay(s);
    tape_open(&s->tape, NULL, s->host->us);
    s->host->close(3);
    s->game = s->home;
    s->home = NULL;
    studio_fresh(s);
}
int scene_go(Studio *s, const int pick[SX_CHOICES])
{
    const char *why = "";
    int keep[SX_CHOICES];
    memcpy(keep, pick, sizeof(keep));                     /* it may be place_pick itself */
    scenes_leave(s);
    studio_end_replay(s);
    if (s->home && s->game->stats->fatal) scene_home(s);
    if (s->home) { s->place_g = s->game; tape_open(&s->tape, NULL, s->host->us); }
    else if (!(s->place_g = s->host->open(s->which, 3, &why))) { studio_say(s, why); return 0; }
    numbers_give(&s->nums, s->place_g);                   /* creatures put there are as they are now */
    memcpy(s->place_pick, keep, sizeof(keep));
    s->placing = 1;
    s->place_frame = 0;
    return 1;
}
static int check_next(Studio *s)              /* the next in the list on the copy; 0 = that was all */
{
    if (++s->place_i >= s->nsaved) return 0;
    s->place_frame = 0;
    if (!find_picks(s->game, s->saved_scene[s->place_i].pick, s->place_pick, NULL)) {
        s->saved_scene[s->place_i].state = 2;
        snprintf(s->saved_scene[s->place_i].why, sizeof(s->saved_scene[0].why), "this version doesn't have all of it");
        return check_next(s);
    }
    return 1;
}
static void check_scenes(Studio *s)
{
    const char *why = "";
    int i;
    scenes_leave(s);
    if (!(s->place_g = s->host->open(s->which, 1, &why))) { studio_say(s, why); return; }
    for (i = 0; i < s->nsaved; i++) s->saved_scene[i].state = 0;
    s->place_i = -1;
    s->placing = 2;
    if (!check_next(s)) scenes_leave(s);
}
void scenes_leave(Studio *s)
{
    if (s->placing == 2) s->host->close(1);
    if (s->placing == 1) {
        if (s->home) scene_home(s); else s->host->close(3);
    }
    s->placing = 0;
    s->place_g = NULL;
}
void scenes_work(Studio *s)
{
    uint32_t t = s->host->us();
    const char *why = "";
    char b[64];
    while (s->placing && s->host->us() - t < 12000) {
        const SxGame *g = s->place_g;
        SxInput in;
        int r;
        memset(&in, 0, sizeof(in));
        if (s->placing == 2 && s->place_frame < 0) {      /* there: half a second of it, then the look */
            g->step(&in);
            if (++s->place_frame < 0 && !g->stats->fatal) continue;
            r = g->stats->fatal ? -1 : 0;
        } else r = g->stats->fatal ? -1 : g->info->place(s->place_pick, s->place_frame++, &in);
        if (r > 0) { g->step(&in); continue; }
        if (s->placing == 2 && !r && s->place_frame > 0) { s->place_frame = -30; continue; }
        if (s->placing == 1) {
            if (r < 0) {
                snprintf(b, sizeof(b), "Couldn't get there: %.40s", g->stats->fatal ? g->stats->fatal : "no such place near the start.");
                scenes_leave(s);
                studio_say(s, b);
                return;
            }
            if (!s->home) s->home = s->game;
            s->game = s->place_g;
            s->placing = 0;
            s->place_g = NULL;
            studio_fresh(s);
            s->tab = TAB_PLAY;
            return;
        } else {
            SavedScene *q = &s->saved_scene[s->place_i];
            snprintf(q->why, sizeof(q->why), "%s", g->stats->fatal ? "the game stopped" : "no such place near the start");
            q->state = r == 0 && (!g->info->place_right || g->info->place_right(s->place_pick, q->why, sizeof(q->why))) ? 1 : 2;
            if (g->stats->fatal && !(s->place_g = s->host->open(s->which, 1, &why))) { s->placing = 0; return; }
            if (!check_next(s)) {
                int i, bad = 0;
                scenes_leave(s);
                for (i = 0; i < s->nsaved; i++) bad += s->saved_scene[i].state != 1;
                if (bad) snprintf(b, sizeof(b), "%d of %d scenes need a look.", bad, s->nsaved);
                else snprintf(b, sizeof(b), "All %d scenes open as they should.", s->nsaved);
                studio_say(s, b);
            }
        }
    }
}
void scenes_forget(Studio *s) { s->scenes_of = 0; }

/* ---------------------------------------------------------------- the screen */
void scenes_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const SxGameInfo *info = s->game->info;
    const SxChoice *ch;
    char b[96];
    int i, y = TOP_Y, x = RIGHT_X + 10, busy = s->placing != 0;
    if (!info->choices || !info->place) { st_text(c, 14, 34, "This game has no scenes to jump to yet.", INK); return; }
    if (s->scenes_of != s->which + 1) read_scenes(s);
    ch = info->choices();
    ow_fill(c, 8, y, LIST_W, BODY_H, PANEL);
    ow_fill(c, RIGHT_X, y, RIGHT_W, BODY_H, PANEL);

    st_text(c, 16, y + 8, "Scenes", INK);
    if (ow_ui_button(&s->ui, c, 8 + LIST_W - 114, y + 3, 110, 18, s->placing == 2 ? "Stop" : "Check them all")) {
        if (s->placing == 2) scenes_leave(s); else check_scenes(s);
    }
    y += 26;
    if (in->ptr_x < RIGHT_X) s->scene_scroll -= in->wheel;
    if (s->scene_scroll > s->nsaved - ROWS) s->scene_scroll = s->nsaved - ROWS;
    if (s->scene_scroll < 0) s->scene_scroll = 0;
    for (i = s->scene_scroll; i < s->nsaved && i < s->scene_scroll + ROWS; i++, y += 20) {
        const SavedScene *q = &s->saved_scene[i];
        int now = s->placing == 2 && i == s->place_i;
        if (st_row(s, c, 14, y, LIST_W - 12, q->name, now ? "..." : q->state == 1 ? "fine" : q->state ? "look" : q->ready ? "" : "yours",
                   q->state == 1 ? GOOD : q->state ? AMBER : DIM, i == s->scene_sel)) select_scene(s, i);
    }

    y = TOP_Y + 8;
    st_text(c, x, y, s->scene_sel < s->nsaved ? s->saved_scene[s->scene_sel].name : "A scene", INK);
    y += 20;
    for (i = 0; i < SX_CHOICES && ch[i].name; i++, y += 24) {
        int n = options(&ch[i]), over = ow_ui_inside(in->ptr_x, in->ptr_y, x, y, RIGHT_W - 20, 22), d = 0;
        st_text(c, x, y + 6, ch[i].name, DIM);
        d -= ow_ui_button(&s->ui, c, x + 110, y, 26, 20, "<");
        d += ow_ui_button(&s->ui, c, x + 330, y, 26, 20, ">");
        if (over && in->wheel) d = in->wheel < 0 ? 1 : -1;
        if (d) { s->pick[i] = (s->pick[i] + d + n) % n; s->gone[i] = 0; }
        ow_fill(c, x + 138, y, 190, 20, BACK);
        st_text(c, x + 138 + (190 - ow_text_w(ch[i].option[s->pick[i]], 1)) / 2, y + 6, ch[i].option[s->pick[i]], INK);
        if (s->gone[i]) st_text(c, x + 362, y + 6, "not in this one", AMBER);
    }
    y += 8;
    if (ow_ui_button_lit(&s->ui, c, x, y, 150, 24, s->placing == 1 ? "On the way..." : "Go there", 1) && !busy) scene_go(s, s->pick);
    if (ow_ui_button(&s->ui, c, x + 158, y, 120, 24, "Save this scene")) ask(s, ASK_SCENE, s->scene_sel < s->nsaved && !s->saved_scene[s->scene_sel].ready ? s->saved_scene[s->scene_sel].name : "");
    if (s->scene_sel < s->nsaved && !s->saved_scene[s->scene_sel].ready && !busy && ow_ui_button(&s->ui, c, x + 286, y, 70, 24, "Delete")) {
        memmove(&s->saved_scene[s->scene_sel], &s->saved_scene[s->scene_sel + 1], (size_t)(s->nsaved - s->scene_sel - 1) * sizeof(SavedScene));
        s->nsaved--;
        write_scenes(s);
        select_scene(s, s->scene_sel ? s->scene_sel - 1 : 0);
        return;
    }
    y += 34;
    if (s->scene_sel < s->nsaved && s->saved_scene[s->scene_sel].state == 2) {
        snprintf(b, sizeof(b), "Last check: %s.", s->saved_scene[s->scene_sel].why);
        st_text(c, x, y, b, AMBER);
        y += 16;
    }
    st_text(c, x, y, "It opens in a practice world, so your own worlds aren't touched.", DIM);
    st_text(c, x, y + 12, "Click < and >, or roll the wheel over a row, to change it.", DIM);
    st_text(c, x, y + 24, "Check them all opens each one and makes sure it came out as picked.", DIM);
    if (s->placing == 2 && s->place_g) {
        y = TOP_Y + BODY_H - 106;
        snprintf(b, sizeof(b), "Checking %d of %d: %s", s->place_i + 1, s->nsaved, s->saved_scene[s->place_i].name);
        st_text(c, x, y, b, INK);
        for (i = 0; i < 84; i++) memcpy(c->px + (y + 14 + i) * c->w + x, s->place_g->top + (i + 54) * SX_W, SX_W * 2);
    }
}
