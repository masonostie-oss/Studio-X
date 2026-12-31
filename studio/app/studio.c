/* Studio-X's frame, its tabs, the game picker and the preview. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ran_off;                           /* texts that did not fit, for the checks */
int studio_ran_off(void) { return ran_off; }
void st_text(OwCanvas *c, int x, int y, const char *t, uint16_t col)
{
    if (x < 0 || x + ow_text_w(t, 1) > c->w - 6) ran_off++;
    ow_text_shadow(c, x, y, t, col, 0, 1);
}
void st_right(OwCanvas *c, int x_end, int y, const char *t, uint16_t col) { st_text(c, x_end - ow_text_w(t, 1), y, t, col); }
void st_blit(OwCanvas *c, int x, int y, const uint16_t *px, int w, int h)
{
    int i;
    for (i = 0; i < h; i++) memcpy(c->px + (y + i) * c->w + x, px + i * w, (size_t)w * 2);
}
void st_number(char *out, size_t n, uint32_t v)
{
    if (v >= 1000000) snprintf(out, n, "%u,%03u,%03u", (unsigned)(v / 1000000), (unsigned)(v / 1000 % 1000), (unsigned)(v % 1000));
    else if (v >= 1000) snprintf(out, n, "%u,%03u", (unsigned)(v / 1000), (unsigned)(v % 1000));
    else snprintf(out, n, "%u", (unsigned)v);
}
uint16_t st_colour(int pc) { return pc >= STUDIO_HOT ? RED : pc >= STUDIO_WARN ? AMBER : GOOD; }
int st_percent(uint32_t used, uint32_t max)
{
    uint64_t p = max ? ((uint64_t)used * 100 + max / 2) / max : 0;
    return p > 999 ? 999 : (int)p;
}
void st_value(char *out, size_t n, const StudioBar *b, uint32_t v) { st_number(out, n, b->kb ? (v + 1023) / 1024 : v); }

/* 1.10 is newer than 1.9 */
static int newer(const char *a, const char *b)
{
    while (*a || *b) {
        long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
        if (x != y) return x > y;
        while (*a && (*a < '0' || *a > '9')) a++;
        while (*b && (*b < '0' || *b > '9')) b++;
    }
    return 0;
}
int studio_is_pc(const char *file)
{
    const char *e = strrchr(file, '.');
    return e && e - file > 3 && !strncmp(e - 3, "-pc", 3);
}
const char *studio_file(const StudioHost *h, int i)
{
    static char pc[270];
    const char *f = i >= 0 && i % PC_SIDE < h->n ? h->g[i % PC_SIDE].file : NULL, *e = f ? strrchr(f, '.') : NULL;
    if (i < PC_SIDE || !e) return f;
    snprintf(pc, sizeof(pc), "%.*s-pc%s", (int)(e - f), f, e);
    return fs_is_file(pc) ? pc : NULL;
}
int studio_add(StudioHost *h, const char *file, const SxGameInfo *info)
{
    int i = 0, d;
    if (h->n >= GAMES_MAX) return 0;
    for (; i < h->n; i++) {
        d = strcmp(h->g[i].name, info->name);
        if (d > 0 || (!d && newer(info->version, h->g[i].version))) break;
    }
    memmove(&h->g[i + 1], &h->g[i], (size_t)(h->n - i) * sizeof(h->g[0]));
    h->n++;
    snprintf(h->g[i].file, sizeof(h->g[i].file), "%s", file);
    snprintf(h->g[i].name, sizeof(h->g[i].name), "%.31s", info->name);
    snprintf(h->g[i].version, sizeof(h->g[i].version), "%.19s", info->version);
    snprintf(h->g[i].about, sizeof(h->g[i].about), "%.63s", info->about);
    return 1;
}

void studio_init(Studio *s, StudioHost *h)
{
    memset(s, 0, sizeof(*s));
    ow_ui_init(&s->ui);
    s->host = h;
    s->sound = 1;
    s->which = -1;
    s->pair_i[0] = s->pair_i[1] = s->stress_i = s->check_on = -1;
    s->tape.us = h->us;
}

void studio_say(Studio *s, const char *t) { snprintf(s->toast, sizeof(s->toast), "%s", t); s->toast_ms = 4000; }

int st_row(Studio *s, OwCanvas *c, int x, int y, int w, const char *name, const char *right, uint16_t col, int lit)
{
    int focused, hit = ow_ui_area(&s->ui, x, y, w, 19, &focused);
    ow_fill(c, x, y, w, 19, lit ? GOOD : focused ? OW_RGB(12, 14, 18) : LINE);
    st_text(c, x + 7, y + 6, name, INK);
    if (right[0]) st_right(c, x + w - 7, y + 6, right, lit ? INK : col == GOOD ? GOOD_INK : col);
    return hit;
}

/* ---------------------------------------------------------------- the budget bars */
static int add_bar(StudioBar *bar, int n, const char *name, const char *unit, uint32_t used, uint32_t max, int kb, int est)
{
    if (n >= STUDIO_BARS || !max) return n;
    snprintf(bar[n].name, sizeof(bar[n].name), "%s", name);
    snprintf(bar[n].unit, sizeof(bar[n].unit), "%s", unit);
    bar[n].used = used;
    bar[n].max = max;
    bar[n].kb = kb;
    bar[n].estimated = est;
    return n + 1;
}
int st_measure(const SxGame *g, StudioBar bar[STUDIO_BARS])
{
    const SxStats *t = g->stats;
    SxMeter m;
    int i, n = 0;
    n = add_bar(bar, n, "Memory", "KB", t->prog + t->heap, SX_RAM_MAX, 1, !t->prog_measured);
    n = add_bar(bar, n, "Program", "KB", t->prog, SX_PROG_MAX, 1, !t->prog_measured);
    n = add_bar(bar, n, "Textures", "KB", t->tex_used, t->tex_max, 1, 0);
    n = add_bar(bar, n, "Texture palettes", "KB", t->pal_used, t->pal_max, 1, 0);
    n = add_bar(bar, n, "Vertices", "", (uint32_t)t->verts, SX_VERT_MAX, 0, 0);
    n = add_bar(bar, n, "Polygons", "", (uint32_t)t->polys, SX_POLY_MAX, 0, 0);
    for (i = 0; g->info->meter && g->info->meter(i, &m); i++) n = add_bar(bar, n, m.name, m.unit, m.used, m.max, 0, 0);
    return n;
}
static void peaks_clear(Studio *s) { memset(s->peak, 0, sizeof(s->peak)); s->lost_peak = 0; }

static void draw_bar(OwCanvas *c, const StudioBar *b, int x, int y, int w)
{
    char t[64], u[16], m[16];
    int pc = st_percent(b->used, b->max), in = w - 2, fill, tick;
    uint16_t col = st_colour(pc);
    snprintf(t, sizeof(t), "%s%s", b->name, b->estimated ? " (estimate)" : "");
    st_text(c, x, y, t, INK);
    st_value(u, sizeof(u), b, b->used);
    st_value(m, sizeof(m), b, b->max);
    snprintf(t, sizeof(t), "%s of %s%s%s  %3d%%", u, m, b->unit[0] ? " " : "", b->unit, pc);
    st_right(c, x + w, y, t, pc >= STUDIO_WARN ? col : DIM);
    ow_fill(c, x, y + 11, w, 8, LINE);
    ow_fill(c, x + 1, y + 12, in, 6, BACK);
    fill = (int)((uint64_t)(b->used < b->max ? b->used : b->max) * (unsigned)in / b->max);
    ow_fill(c, x + 1, y + 12, fill, 6, col);
    tick = (int)((uint64_t)(b->peak < b->max ? b->peak : b->max) * (unsigned)in / b->max);
    if (b->peak > b->used) ow_fill(c, x + (tick > 1 ? tick : 1), y + 11, 1, 8, INK);
}

/* one line for the tightest thing, or what went wrong */
static uint16_t warning(const Studio *s, char *a, size_t n)
{
    const SxStats *t = s->game->stats;
    int i, worst = -1, pc = 0;
    if (t->fatal) { snprintf(a, n, "The game stopped: %.60s", t->fatal); return RED; }
    if (t->heap_refused) {
        snprintf(a, n, "Out of memory: %u KB more was asked for.", (unsigned)((t->heap_refused + 1023) / 1024));
        return RED;
    }
    if (s->lost_peak) {
        snprintf(a, n, "Too much to draw: up to %d polygons left out of a frame, as on a DSi.", s->lost_peak);
        return RED;
    }
    for (i = 0; i < s->nbar; i++) {
        int p = st_percent(s->bar[i].used, s->bar[i].max);
        if (p > pc) { pc = p; worst = i; }
    }
    if (worst >= 0 && pc >= STUDIO_WARN) {
        snprintf(a, n, "%s: %s its limit, %d%% used.", s->bar[worst].name, pc >= 100 ? "past" : pc >= STUDIO_HOT ? "right at" : "getting near", pc);
        return st_colour(pc);
    }
    if (t->unsupported) { snprintf(a, n, "Not shown: %.60s.", t->unsupported); return AMBER; }
    snprintf(a, n, "Everything fits.");
    return GOOD;
}

/* ---------------------------------------------------------------- opening games */
static void stop_clip(Studio *s)
{
    int secs;
    char b[96];
    if (!s->clip) return;
    secs = clip_seconds(s->clip);
    if (clip_end(s->clip)) snprintf(b, sizeof(b), "Clip saved, %d seconds: %.60s", secs, s->saved);
    else snprintf(b, sizeof(b), "The clip could not be finished. Is the disk full?");
    s->clip = NULL;
    studio_say(s, b);
}

void studio_fresh(Studio *s)
{
    stop_clip(s);
    pair_leave(s);
    s->paused = s->touching = s->nbar = 0;
    s->snd_w = s->snd_r = 0;
    peaks_clear(s);
    tape_open(&s->tape, s->game, s->host->us);
    if (s->game && s->nums.tables) { numbers_give(&s->nums, s->game); s->nums.g = s->game; }
    s->tape.nums = &s->nums;
    s->finding = 0;
}
void studio_end_replay(Studio *s)
{
    char b[80];
    int own = s->tape.want < 0, secs;
    if (!s->tape.want && !s->tape.recording) return;
    secs = tape_stop(&s->tape);
    s->replay_listed = 0;
    if (secs > 0) snprintf(b, sizeof(b), "%s, %d:%02d. It's in the Replays tab.", own ? "The replay ended with that world" : "Replay saved", secs / 60, secs % 60);
    else snprintf(b, sizeof(b), secs ? "The replay could not be written. Is the disk full?" : "Nothing was recorded.");
    studio_say(s, b);
}
static void close_game(Studio *s)
{
    stop_clip(s);
    pair_leave(s);
    studio_end_replay(s);
    creatures_forget(s);
    worlds_forget(s);
    scenes_leave(s);
    scenes_forget(s);
    replays_leave(s);
    replays_forget(s);
    check_free(&s->check);
    scene_home(s);
    tape_open(&s->tape, NULL, s->host->us);
    if (s->game) s->host->close(0);
    s->game = NULL;
}
/* the numbers of the game that was open, by name, for another version of it */
typedef struct { char key[KEY_LEN]; int32_t v; } Carried;
static Carried *carry(Studio *s, int *n)
{
    Carried *q = s->nums.changed ? (Carried *)malloc((size_t)s->nums.changed * sizeof(Carried)) : NULL;
    int i = 0, t, r, c;
    *n = 0;
    while (q && numbers_next(&s->nums, &i, &t, &r, &c)) {
        numbers_key(&s->nums, t, r, c, q[*n].key);
        q[(*n)++].v = numbers_get(&s->nums, t, r, c);
    }
    return q;
}
int studio_open(Studio *s, int i)
{
    static const SxInput NOTHING;
    const char *why = "The game could not be opened.";
    char was[32] = "";
    int n = 0, k, lost = 0, kept = s->nums_kept;
    Carried *q = NULL;
    if (s->nums.g && s->which >= 0) snprintf(was, sizeof(was), "%s", s->host->g[s->which].name);
    if (i >= 0 && i < s->host->n && !strcmp(was, s->host->g[i].name)) q = carry(s, &n);
    else tune_keep(s);
    close_game(s);
    numbers_close(&s->nums);
    s->ntex = 0;
    s->which = i;
    if (i >= 0 && i < s->host->n) s->game = s->host->open(i, 0, &why);
    numbers_open(&s->nums, s->game);
    s->num_table = s->num_scroll = s->num_sort = s->num_row = s->num_col = s->num_only = s->find[0] = 0;
    for (k = 0; s->game && k < n; k++) lost += !numbers_set_key(&s->nums, q[k].key, q[k].v);
    free(q);
    s->nums_kept = kept && !lost;
    studio_fresh(s);
    if (!s->game) { s->problem = why; s->which = -1; return 0; }
    if (lost) { snprintf(was, sizeof(was), "%d", lost); studio_say(s, "Some of your changed numbers aren't in this version."); }
    s->game->step(&NOTHING);                  /* past its start-up, so every tab has something to read */
    return 1;
}
void studio_quit(Studio *s)
{
    picker_leave(s);
    compare_leave(s);
    tune_keep(s);
    close_game(s);
    numbers_close(&s->nums);
    fs_drop_scratch(TAPE_DIR);
}

/* ---------------------------------------------------------------- the picker: a card a game, its versions as buttons */
#define CARD_W 254
#define CARD_H 196
#define PIC_H 130                             /* the middle of the top screen */
static int first_of(const StudioHost *h, int i)          /* the first library of the same game */
{
    int k;
    for (k = 0; k < i; k++) if (!strcmp(h->g[k].name, h->g[i].name)) return k;
    return i;
}
void picker_leave(Studio *s)
{
    if (s->cover_g) s->host->close(1);
    s->cover_g = NULL;
}
/* plays the next game on a copy, some frames at a time, up to the moment for its picture */
static void make_covers(Studio *s)
{
    StudioHost *h = s->host;
    uint32_t t = h->us();
    const char *why;
    while (s->covers < h->n && first_of(h, s->covers) != s->covers) s->covers++;
    if (s->covers >= h->n) return;
    if (!s->cover_g) {
        if (!(s->cover_g = h->open(s->covers, 1, &why))) { s->covers++; return; }
        s->cover_scene = s->cover_g->info->cover && s->cover_g->info->scene ? -1 : 1;
        s->cover_frame = 0;
    }
    do {
        const SxGame *g = s->cover_g;
        SxInput in;
        int i = s->cover_frame++, over = g->stats->fatal != NULL;
        memset(&in, 0, sizeof(in));
        if (s->cover_scene > 0) over |= i >= 60;                       /* its title */
        else {
            int k = g->info->scene(s->cover_scene, i, &in);
            if (s->cover_scene < 0 && !k) { s->cover_scene = s->cover_frame = 0; continue; }
            if (!s->cover_scene) over |= !k;
            over |= i > 20000 || (!s->cover_scene && k == 2 && ++s->cover_ready >= g->info->cover);
        }
        if (over) {
            uint16_t *px = (uint16_t *)malloc(SX_W * SX_H * 2);
            if (px) memcpy(px, g->top, SX_W * SX_H * 2);
            s->cover[s->covers++] = px;
            s->cover_ready = 0;
            picker_leave(s);
            return;
        }
        g->step(&in);
    } while (h->us() - t < 10000);
}
void picker_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const StudioHost *h = s->host;
    char b[40];
    int i, k, n = 0, rows;
    if (!h->n) {
        st_text(c, 24, 60, "No games found.", INK);
        st_text(c, 24, 76, "Games go in the \"games\" folder beside Studio-X.exe.", DIM);
        return;
    }
    make_covers(s);
    st_text(c, 10, 28, "Pick a game to play its DSi version here.", INK);
    for (i = 0; i < h->n; i++) n += first_of(h, i) == i;
    rows = (n + 2) / 3;
    s->picker_scroll -= in->wheel;
    if (s->picker_scroll > rows - 2) s->picker_scroll = rows - 2;
    if (s->picker_scroll < 0) s->picker_scroll = 0;
    for (i = n = 0; i < h->n; i++) {
        int x, y, bx;
        if (first_of(h, i) != i) continue;
        x = 10 + n % 3 * (CARD_W + 9);
        y = 44 + (n / 3 - s->picker_scroll) * (CARD_H - 2);
        n++;
        if (y < 44 || y + CARD_H - 6 > STUDIO_H) continue;
        ow_fill(c, x, y, CARD_W, CARD_H - 8, PANEL);
        if (s->cover[i]) {
            for (k = 0; k < PIC_H; k++) memcpy(c->px + (y + 2 + k) * c->w + x + 2, s->cover[i] + (k + (SX_H - PIC_H) / 2) * SX_W + 3, (CARD_W - 4) * 2);
        } else {
            ow_fill(c, x + 2, y + 2, CARD_W - 4, PIC_H, BACK);
            if (s->covers <= i) st_text(c, x + 8, y + 8, "Taking its picture...", DIM);
        }
        st_text(c, x + 8, y + PIC_H + 7, h->g[i].name, INK);
        if (s->which >= 0 && !strcmp(h->g[s->which].name, h->g[i].name)) st_right(c, x + CARD_W - 8, y + PIC_H + 7, "open", GOOD);
        snprintf(b, sizeof(b), "%.38s", h->g[i].about);
        st_text(c, x + 8, y + PIC_H + 19, b, DIM);
        for (k = i, bx = x + 6; k < h->n && bx < x + CARD_W - 50; k++) {
            int w;
            if (strcmp(h->g[k].name, h->g[i].name)) continue;
            w = ow_text_w(h->g[k].version, 1) + 16;
            if (ow_ui_button_lit(&s->ui, c, bx, y + PIC_H + 33, w, 20, h->g[k].version, k == s->which)) {
                if (k == s->which && s->game) s->tab = TAB_PLAY;
                else if (studio_open(s, k)) s->tab = TAB_PLAY;
                else studio_say(s, s->problem);
            }
            bx += w + 4;
        }
        if (s->ui.released && ow_ui_tapped(&s->ui, x, y, CARD_W, PIC_H + 30)) {     /* the picture: the newest */
            if ((s->which >= 0 && s->game && !strcmp(h->g[s->which].name, h->g[i].name)) || studio_open(s, i)) s->tab = TAB_PLAY;
            else studio_say(s, s->problem);
        }
    }
}

/* ---------------------------------------------------------------- the preview */
static void take_picture(Studio *s)
{
    char when[32], b[96];
    s->host->stamp(when, sizeof(when));
    snprintf(s->saved, sizeof(s->saved), "captures/%.20s %.20s.png", s->game->info->name, when);
    snprintf(b, sizeof(b), "%s: %.70s", cap_picture(s->saved, s->game->top, s->game->bottom, s->layout) ? "Picture saved" : "Could not save", s->saved);
    studio_say(s, b);
}
void st_twice(OwCanvas *c, int x, int y, const uint16_t *px)
{
    int i, j;
    for (j = 0; j < SX_H * 2; j++) {
        uint16_t *o = c->px + (y + j) * c->w + x;
        const uint16_t *q = px + j / 2 * SX_W;
        for (i = 0; i < SX_W; i++) o[i * 2] = o[i * 2 + 1] = q[i];
    }
}
void studio_tab_picture(Studio *s, const OwCanvas *c, const char *what)
{
    char when[32], b[96];
    s->host->stamp(when, sizeof(when));
    snprintf(s->saved, sizeof(s->saved), "captures/%.20s %.12s %.20s.png", s->game->info->name, what, when);
    snprintf(b, sizeof(b), "%s: %.70s", cap_piece(s->saved, c->px + TOP_Y * c->w + SCREEN_X, c->w, c->w - SCREEN_X * 2, BODY_H) ? "Picture saved" : "Could not save", s->saved);
    studio_say(s, b);
}
static void toggle_clip(Studio *s)
{
    char when[32];
    if (s->clip) { stop_clip(s); return; }
    s->host->stamp(when, sizeof(when));
    snprintf(s->saved, sizeof(s->saved), "captures/%.20s %.20s.avi", s->game->info->name, when);
    s->clip = clip_start(s->saved, s->layout, SX_AUDIO_RATE);
    if (!s->clip) studio_say(s, "The clip could not be started. Is the folder writable?");
}

/* the frame just played: its sound to the window's queue, and both to a clip being made */
static void after_step(Studio *s)
{
    static int16_t a[2048];
    int n = s->game->audio(a, 2048), i;
    for (i = 0; i < n; i++) {
        if (s->snd_w - s->snd_r >= 8192) s->snd_r++;
        s->snd[s->snd_w++ % 8192] = a[i];
    }
    if (s->clip && !clip_frame(s->clip, s->game->top, s->game->bottom, a, n)) stop_clip(s);
}
int studio_sound(Studio *s, int16_t *out, int n)
{
    int i, play = s->sound && s->game && !s->paused && STUDIO_PLAYS(s);
    if (s->snd_w - s->snd_r > (uint32_t)n + 3000) s->snd_r = s->snd_w - (uint32_t)n - 1000;    /* too far behind: catch up */
    for (i = 0; i < n; i++) {
        out[i] = 0;
        if (s->snd_r != s->snd_w) { int16_t v = s->snd[s->snd_r++ % 8192]; if (play) out[i] = v; }
    }
    return play;
}

static void toggle_replay(Studio *s)
{
    char when[32];
    if (s->tape.recording || s->tape.want) { studio_end_replay(s); return; }
    if (!tape_can(s->game)) { studio_say(s, "This game can't record replays yet."); return; }
    if (s->tape.too_big) { studio_say(s, "This world is too big to record (over 64 MB)."); return; }
    s->host->stamp(when, sizeof(when));
    tape_record(&s->tape, when);
}

void studio_restart(Studio *s)
{
    if (s->home) { if (scene_go(s, s->place_pick)) s->tab = TAB_SCENES; }
    else if (!studio_open(s, s->which)) studio_say(s, s->problem);
}
void studio_keys(Studio *s, const StudioInput *in, OwCanvas *c)
{
    if (in->picture) take_picture(s);
    if (in->clip) toggle_clip(s);
    if (in->replay) toggle_replay(s);
    if (in->bug) bug_press(s);
    st_blit(c, SCREEN_X, TOP_Y, s->game->top, SX_W, SX_H);
    st_blit(c, SCREEN_X, BOTTOM_Y, s->game->bottom, SX_W, SX_H);
}
static void preview(Studio *s, const StudioInput *in, OwCanvas *c)
{
    static const char *const KEYS[][2] = {
        { "Arrows, WASD", "D-pad" }, { "Space  Shift", "A  B" }, { "R  F", "X  Y" }, { "Q  E", "L  R" },
        { "Enter  Tab", "START  SELECT" }, { "Mouse", "Stylus" }, { "F5 F6 F7", "Restart, pause, replay" }, { "F8 F9 F12", "Bug, clip, picture" } };
    char a[120];
    int i, y = TOP_Y, x = PANEL_X + 10, w = PANEL_W - 20;
    uint16_t col;
    studio_keys(s, in, c);
    s->nbar = st_measure(s->game, s->bar);
    if (s->game->stats->lost > s->lost_peak) s->lost_peak = s->game->stats->lost;
    for (i = 0; i < s->nbar; i++) {
        if (s->bar[i].used > s->peak[i]) s->peak[i] = s->bar[i].used;
        s->bar[i].peak = s->peak[i];
    }

    ow_fill(c, PANEL_X, y, PANEL_W, BODY_H, PANEL);
    st_text(c, x, y + 7, "DSi budget", INK);
    if (ow_ui_button(&s->ui, c, x + w - 84, y + 3, 84, 18, "Clear peaks")) peaks_clear(s);
    y += 26;
    for (i = 0; i < s->nbar; i++, y += 24) draw_bar(c, &s->bar[i], x, y, w);
    col = warning(s, a, sizeof(a));
    ow_fill(c, x, y + 1, 3, 12, col);
    st_text(c, x + 9, y + 2, a, col);

    y = TOP_Y + BODY_H - 148;
    if (ow_ui_button(&s->ui, c, x, y, 70, 20, s->paused ? "Go on" : "Pause")) s->paused = !s->paused;
    if (ow_ui_button(&s->ui, c, x + 75, y, 70, 20, "Restart") || in->restart) {
        studio_restart(s);
        return;
    }
    if (ow_ui_button(&s->ui, c, x + 150, y, 60, 20, s->sound ? "Sound" : "Muted")) s->sound = !s->sound;
    if (ow_ui_button(&s->ui, c, x + 226, y, 70, 20, "Picture")) take_picture(s);
    if (s->clip) snprintf(a, sizeof(a), "Stop %d:%02d", clip_seconds(s->clip) / 60, clip_seconds(s->clip) % 60);
    else snprintf(a, sizeof(a), "Clip");
    if (ow_ui_button_lit(&s->ui, c, x + 301, y, 84, 20, a, !!s->clip)) toggle_clip(s);
    if (ow_ui_button(&s->ui, c, x + 390, y, w - 390, 20, CAP_LAYOUT_NAME[s->layout])) {
        if (s->clip) studio_say(s, "Stop the clip first, then change its layout.");
        else s->layout = (s->layout + 1) % CAP_LAYOUTS;
    }
    y += 24;
    i = tape_seconds(&s->tape);
    if (s->tape.recording) snprintf(a, sizeof(a), "Stop replay %d:%02d", i / 60, i % 60);
    else snprintf(a, sizeof(a), s->tape.want ? "Open a world to start" : "Record replay");
    if (ow_ui_button_lit(&s->ui, c, x, y, 145, 20, a, s->tape.recording || s->tape.want)) toggle_replay(s);
    if (ow_ui_button(&s->ui, c, x + 150, y, 146, 20, "Report a bug")) bug_press(s);
    if (s->home) {
        if (ow_ui_button_lit(&s->ui, c, x + 301, y, w - 301, 20, "Back to your own worlds", 1)) { scene_home(s); return; }
    } else if (s->last_bug[0] && s->host->show && ow_ui_button(&s->ui, c, x + 301, y, w - 301, 20, "Show the bug's file")) s->host->show(s->last_bug);
    y += 28;
    for (i = 0; i < 8; i++) {
        st_text(c, x + i % 2 * 230, y + i / 2 * 12, KEYS[i][0], DIM);
        st_text(c, x + i % 2 * 230 + (i % 2 ? 84 : 90), y + i / 2 * 12, KEYS[i][1], INK);
    }
    y += 55;
    ow_fill(c, x, y - 4, w, 1, LINE);
    st_text(c, x, y + 1, "Counted from the game's own DSi code, close to a DSi but not exact. Memory is", DIM);
    st_text(c, x, y + 12, s->game->stats->prog_measured ? "worked out on PC; Program is the real DSi build's size. Speed and the game's own" :
                          "worked out on PC, Program is a rough estimate. Speed and the game's own", DIM);
    st_text(c, x, y + 23, "fps reading are a PC's: only your DSi can tell you that.", DIM);
}

/* ---------------------------------------------------------------- a frame */
static int over_bottom(const StudioInput *in, int sx)
{
    return in->ptr_x >= sx && in->ptr_x < sx + SX_W && in->ptr_y >= BOTTOM_Y && in->ptr_y < BOTTOM_Y + SX_H;
}
void studio_frame(Studio *s, const StudioInput *in, OwCanvas *c)
{
    static const char *const TABS[TAB_COUNT] = { "Games", "Play", "PC + DSi", "Numbers", "Creatures", "Scenes", "Replays", "Before/after", "Stress test", "Textures", "Worlds" };
    static const int TAB_W[TAB_COUNT] = { 48, 38, 60, 58, 68, 50, 56, 82, 74, 60, 48 };
    static StudioInput still;
    const StudioInput *real = in;
    OwUiInput u;
    char b[64];
    int i, x, was = s->tab;

    if (s->tab != TAB_PAIR && s->twin.stage) pair_leave(s);          /* left by another way than its button up here */
    if (s->tab != TAB_CREATURES && (s->zoo.g[0] || s->zoo.g[1])) creatures_leave(s);
    if (s->ask) {                                        /* a text is being typed: all else holds still */
        memset(&still, 0, sizeof(still));
        still.ptr_x = still.ptr_y = -1;
        in = &still;
        s->keys_off = 1;
    } else if (s->finding) s->keys_off = 1;
    else if (!in->keys) s->keys_off = 0;
    if (in->pause && STUDIO_PLAYS(s)) s->paused = !s->paused;
    if (!in->ptr_down) s->touching = 0;
    else if (!s->ui.was_down) {                          /* a press that began on a bottom screen */
        if ((STUDIO_PLAYS(s) || s->tab == TAB_COMPARE) && over_bottom(in, SCREEN_X)) s->touching = 1;
        else if (s->tab == TAB_COMPARE && over_bottom(in, SCREEN2_X)) s->touching = 2;
        else if (s->tab == TAB_PAIR && !s->twin.flip && in->ptr_x >= PANEL_X + 3 && in->ptr_x < PANEL_X + 3 + SX_WIDE_W
                 && in->ptr_y >= TOP_Y && in->ptr_y < TOP_Y + SX_WIDE_H) s->touching = 3;
        else if (s->tab == TAB_CREATURES && in->ptr_x >= PANEL_X + 3 && in->ptr_x < PANEL_X + 3 + SX_WIDE_W
                 && in->ptr_y >= TOP_Y && in->ptr_y < TOP_Y + SX_WIDE_H) s->touching = 4;
    }
    if (s->game && STUDIO_PLAYS(s) && !s->paused && !s->ask) {
        SxInput g;
        g.keys = s->keys_off ? 0 : in->keys & ~(uint32_t)SX_TOUCH;
        if (s->touching == 1) g.keys |= SX_TOUCH;
        g.touch_x = in->ptr_x - SCREEN_X;
        g.touch_y = in->ptr_y - BOTTOM_Y;
        s->game->step(&g);
        after_step(s);
        tape_frame(&s->tape);
        if (s->tab == TAB_PAIR) pair_frame(s, in, 1);
        if (s->tape.want < 0) studio_end_replay(s);
    }
    if (s->placing) scenes_work(s);
    if (in->dropped && in->dropped[0] && s->host->n) {
        if (!s->game && !studio_open(s, 0)) studio_say(s, s->problem);
        else if (!tune_drop(s, in->dropped) && !replay_drop(s, in->dropped)) s->tab = TAB_WORLDS;
    }

    memset(&u, 0, sizeof(u));
    u.ptr_down = in->ptr_down && !s->touching;
    u.ptr_x = in->ptr_x;
    u.ptr_y = in->ptr_y;
    u.ptr_moved = in->ptr_moved;
    ow_ui_begin(&s->ui, &u);
    ow_fill(c, 0, 0, c->w, c->h, BACK);
    ow_fill(c, 0, 0, c->w, 20, PANEL);
    for (i = 0, x = 8; i < TAB_COUNT; x += TAB_W[i++] + 3)
        if (ow_ui_button_lit(&s->ui, c, x, 1, TAB_W[i], 18, TABS[i], s->tab == i)) s->tab = i;
    if (s->game) {
        snprintf(b, sizeof(b), "%.12s%s", s->game->info->version, s->paused && STUDIO_PLAYS(s) ? "  PAUSED" : s->home ? "  practice" : "");
        st_right(c, c->w - 8, 5, b, INK);
    }
    if (s->tab != was) {
        if (!STUDIO_PLAYS(s)) stop_clip(s);
        if (was == TAB_PAIR) pair_leave(s);
        if (was == TAB_CREATURES) creatures_leave(s);
        s->finding = 0;
        picker_leave(s);
        if (was == TAB_STRESS || was == TAB_COMPARE) compare_leave(s);
        if (was == TAB_SCENES) scenes_leave(s);
        if (was == TAB_REPLAYS) replays_leave(s);
        if (!s->game && s->tab != TAB_GAMES && s->host->n && !studio_open(s, 0)) studio_say(s, s->problem);
    }
    if (s->tab == TAB_GAMES || !s->game) { picker_tab(s, in, c); if (s->tab != TAB_GAMES) picker_leave(s); }
    else if (s->tab == TAB_PLAY) preview(s, in, c);
    else if (s->tab == TAB_PAIR) pair_tab(s, in, c);
    else if (s->tab == TAB_NUMBERS) tune_tab(s, in, c);
    else if (s->tab == TAB_CREATURES) creatures_tab(s, in, c);
    else if (s->tab == TAB_SCENES) scenes_tab(s, in, c);
    else if (s->tab == TAB_REPLAYS) replays_tab(s, in, c);
    else if (s->tab == TAB_TEXTURES) textures_tab(s, in, c);
    else if (s->tab == TAB_STRESS) stress_tab(s, in, c);
    else if (s->tab == TAB_COMPARE) compare_tab(s, in, c);
    else worlds_tab(s, in, c);
    if (s->toast_ms > 0) {
        int w = ow_text_w(s->toast, 1) + 16;
        s->toast_ms -= 17;
        ow_fill(c, (c->w - w) / 2, c->h - 24, w, 18, LINE);
        st_text(c, (c->w - w) / 2 + 8, c->h - 20, s->toast, INK);
    }
    ow_ui_end(&s->ui);
    if (real != in) ask_box(s, real, c);
}

/* Voxel X 2.0 stops on a screen of its own when the player dies. A check that plays by itself calls this each frame: when the
 * day stands still it lets go of every button, presses Respawn as a player would, and comes back once the day goes on. So a
 * death takes nothing off the time the check plays, and none of its buttons can land on Save and Quit */
static int day_now(const Studio *s, int32_t *day)
{
    int32_t v[SX_FACTS];
    int i;
    if (!s->game || !s->game->info->look || !s->game->info->facts) return 0;
    memset(v, 0, sizeof(v));
    s->game->info->look(v);
    for (i = 0; s->game->info->facts[i].name && strcmp(s->game->info->facts[i].name, "Time of day"); i++) ;
    if (!s->game->info->facts[i].name) return 0;
    *day = v[i];
    return 1;
}
void studio_wake(Studio *s, OwCanvas *c)
{
    static int32_t last;
    static int still;
    int32_t day;
    StudioInput in;
    int i;
    if (!day_now(s, &day)) return;
    if (day != last) { last = day; still = 0; return; }
    if (still++ % 240 != 8) return;                      /* another screen can hold the day too: then the check plays on */
    memset(&in, 0, sizeof(in));
    in.ptr_x = SCREEN_X + 128; in.ptr_y = BOTTOM_Y + 109;
    for (i = 0; i < 120 && day_now(s, &day) && day == last; i++) {
        in.ptr_moved = i >= 60 && i < 66;
        in.ptr_down = i >= 60 && i < 63;
        studio_frame(s, &in, c);
    }
    in.ptr_moved = in.ptr_down = 0;
    studio_frame(s, &in, c);
}
