/* The stress test (every heavy scene a game lists, with the peak of each budget) and the before and after (two versions
 * side by side on the same buttons, and the same scenes run on both). See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- the runner */
void run_start(Run *r, const SxGame *g)
{
    memset(r, 0, sizeof(*r));
    r->g = g;
    r->scene = -1;
    r->done = !g;
    if (!g) return;
    snprintf(r->title, sizeof(r->title), "%.24s %.12s", g->info->name, g->info->version);
    if (g->info->scene_names && g->info->scene)
        for (; r->nscene < SCENES_MAX && g->info->scene_names[r->nscene]; r->nscene++)
            snprintf(r->name[r->nscene], sizeof(r->name[0]), "%.31s", g->info->scene_names[r->nscene]);
    r->done = !g->info->scene;
}
static int by_size(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}
static void scene_over(Run *r)
{
    int i;
    if (r->scene >= 0) {
        SceneResult *q = &r->r[r->scene];
        int n = q->frames < 2048 ? q->frames : 2048;
        qsort(r->ns, (size_t)n, sizeof(r->ns[0]), by_size);
        if (n) { q->code = r->ns[n / 2]; q->code_worst = r->ns[n * 19 / 20]; }
    }
    r->frame = r->skip = 0;
    if (++r->scene < r->nscene) return;
    r->done = 1;
    for (i = 0; i < r->nscene && !r->r[i].frames; i++) ;
    if (r->nscene && i == r->nscene) r->failed = 1;             /* it never got into the game */
}
void run_frame(Run *r)
{
    SxInput in;
    SceneResult *q;
    const SxStats *t;
    int i, k;
    if (r->done) return;
    memset(&in, 0, sizeof(in));
    t = r->g->stats;
    k = r->g->info->scene(r->scene, r->frame++, &in);
    if (!k) { scene_over(r); return; }
    r->g->step(&in);
    if (t->fatal) { r->failed = r->done = 1; return; }
    if (r->scene < 0) { if (r->frame > 30000) r->failed = r->done = 1; return; }
    if (k < 2 || r->skip++ < 4) return;
    q = &r->r[r->scene];
    r->nbar = st_measure(r->g, r->bar);
    for (i = 0; i < r->nbar; i++) if (r->bar[i].used > q->peak[i]) q->peak[i] = r->bar[i].used;
    if (t->lost > q->lost) q->lost = t->lost;
    if (t->gx_cycles > q->cycles) q->cycles = t->gx_cycles;
    if (t->drawn > q->drawn) q->drawn = t->drawn;
    if (q->frames < 2048) r->ns[q->frames] = t->code_ns;
    q->frames++;
}
uint32_t run_peak(const Run *r, int bar, int *scene)
{
    uint32_t most = 0;
    int i;
    if (scene) *scene = 0;
    for (i = 0; i < r->nscene; i++) if (r->r[i].peak[bar] > most) { most = r->r[i].peak[bar]; if (scene) *scene = i; }
    return most;
}
static int run_bar(const Run *r, const char *name)
{
    int i;
    for (i = 0; i < r->nbar; i++) if (!strcmp(r->bar[i].name, name)) return i;
    return -1;
}
/* the game code of the calmest scene, which the others are given as so many times of */
static uint32_t calmest(const Run *r)
{
    uint32_t least = 0;
    int i;
    for (i = 0; i < r->nscene; i++) if (r->r[i].frames && r->r[i].code && (!least || r->r[i].code < least)) least = r->r[i].code;
    return least;
}

/* frames for about 12 ms, so the window stays alive. 1 = all over */
static int work(Studio *s)
{
    uint32_t t = s->host->us();
    int both = s->testing > 1;
    do {
        run_frame(&s->run[0]);
        if (both) run_frame(&s->run[1]);
        if (s->run[0].done && (!both || s->run[1].done)) return 1;
    } while (s->host->us() - t < 12000);
    return 0;
}
static void progress(const Studio *s, char *b, size_t n)
{
    const Run *r = &s->run[s->testing > 1 && s->run[0].done];
    if (r->scene < 0) snprintf(b, n, "Getting into the game...");
    else if (r->scene >= r->nscene) snprintf(b, n, "Finishing...");
    else snprintf(b, n, "Scene %d of %d: %s", r->scene + 1, r->nscene, r->name[r->scene]);
}

/* ---------------------------------------------------------------- the stress test */
#define COLS 6
static const char *const COL_BAR[4] = { "Vertices", "Polygons", "Textures", "Memory" };
static const char *const COL_NAME[COLS] = { "Vertices", "Polygons", "Textures", "Memory", "3D engine", "Game code" };
static const int COL_END[COLS] = { 290, 392, 494, 610, 700, 788 };

static void table(OwCanvas *c, const Run *r, int y)
{
    uint32_t least = calmest(r);
    char b[48], v[16];
    int i, k;
    ow_fill(c, 8, y, STUDIO_W - 16, 16, PANEL);
    st_text(c, 14, y + 4, "Most in any frame", DIM);
    for (k = 0; k < COLS; k++) st_right(c, COL_END[k], y + 4, COL_NAME[k], DIM);
    for (i = 0; i < r->nscene; i++) {
        const SceneResult *q = &r->r[i];
        int now = !r->done && i == r->scene, over = r->done || i < r->scene;
        y += 15;
        if (now) ow_fill(c, 8, y, STUDIO_W - 16, 15, LINE);
        st_text(c, 14, y + 5, r->name[i], over || now ? INK : DIM);
        if (!q->frames) { if (over) st_right(c, COL_END[0], y + 5, "did not run", AMBER); continue; }
        for (k = 0; k < 4; k++) {
            int n = run_bar(r, COL_BAR[k]), pc;
            if (n < 0) continue;
            pc = st_percent(q->peak[n], r->bar[n].max);
            st_value(v, sizeof(v), &r->bar[n], q->peak[n]);
            snprintf(b, sizeof(b), "%s%s  %3d%%", v, r->bar[n].kb ? " KB" : "", pc);
            st_right(c, COL_END[k], y + 5, b, pc >= STUDIO_WARN ? st_colour(pc) : INK);
        }
        k = st_percent(q->cycles, SX_FRAME_CYCLES);
        snprintf(b, sizeof(b), "%d%%", k);
        st_right(c, COL_END[4], y + 5, b, k >= STUDIO_WARN ? st_colour(k) : INK);
        if (over && least) {
            uint32_t x = (uint32_t)(((uint64_t)q->code * 10 + least / 2) / least);
            snprintf(b, sizeof(b), "%u.%ux", (unsigned)(x / 10), (unsigned)(x % 10));
            st_right(c, COL_END[5], y + 5, b, INK);
        }
    }
}

/* everything near or past its limit, worst first */
static void verdicts(OwCanvas *c, const Run *r, int x, int y, int bottom)
{
    struct { int pc, bar, scene; uint32_t v; } e[STUDIO_BARS + 2], t;
    char b[120], v[16], m[16];
    int i, j, n = 0, k;
    for (i = 0; i < r->nbar; i++) {
        e[n].v = run_peak(r, i, &e[n].scene);
        e[n].bar = i;
        e[n].pc = st_percent(e[n].v, r->bar[i].max);
        if (e[n].pc >= STUDIO_WARN) n++;
    }
    for (e[n].v = 0, e[n].bar = -1, i = 0; i < r->nscene; i++) if (r->r[i].cycles > e[n].v) { e[n].v = r->r[i].cycles; e[n].scene = i; }
    e[n].pc = st_percent(e[n].v, SX_FRAME_CYCLES);
    if (e[n].pc >= STUDIO_WARN) n++;
    for (i = 1; i < n; i++) for (j = i; j > 0 && e[j].pc > e[j - 1].pc; j--) { t = e[j]; e[j] = e[j - 1]; e[j - 1] = t; }
    for (k = i = 0; i < n; i++) k += e[i].pc > 100;
    for (j = i = 0; i < r->nscene; i++) if (r->r[i].lost > r->r[j].lost) j = i;
    if (k) snprintf(b, sizeof(b), "%d over budget%s", k, n > k ? ", and more that's close" : "");
    else snprintf(b, sizeof(b), n ? "Nothing over budget. Close to the limit:" : "Everything fits, with room to spare.");
    st_text(c, x, y, b, k ? RED : n ? AMBER : GOOD);
    y += 18;
    for (i = 0; i < n && y < bottom - 24; i++, y += 26) {
        const StudioBar *q = e[i].bar < 0 ? NULL : &r->bar[e[i].bar];
        uint16_t col = st_colour(e[i].pc);
        ow_fill(c, x, y - 1, 3, 20, col);
        if (q) {
            st_value(v, sizeof(v), q, e[i].v);
            st_value(m, sizeof(m), q, q->max);
            snprintf(b, sizeof(b), "%s: %d%% (%s of %s%s%s)", q->name, e[i].pc, v, m, q->unit[0] ? " " : "", q->unit);
        } else snprintf(b, sizeof(b), "3D engine: %d%% of a frame, just taking it all in (estimate)", e[i].pc);
        st_text(c, x + 9, y, b, col);
        if (q && !strcmp(q->name, "Program")) snprintf(b, sizeof(b), "The same in every scene");
        else snprintf(b, sizeof(b), "Most in: %s", r->name[e[i].scene]);
        st_text(c, x + 9, y + 11, b, DIM);
    }
    if (r->nscene && r->r[j].lost && y < bottom - 24) {
        ow_fill(c, x, y - 1, 3, 20, RED);
        snprintf(b, sizeof(b), "Up to %d polygons left out of a frame", r->r[j].lost);
        st_text(c, x + 9, y, b, RED);
        snprintf(b, sizeof(b), "Most in: %s", r->name[j]);
        st_text(c, x + 9, y + 11, b, DIM);
    }
}

void stress_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const Run *r = &s->run[0];
    const char *why = "";
    char b[96];
    int y = 48;
    (void)in;
    snprintf(b, sizeof(b), "Stress test: %.24s %.12s", s->game->info->name, s->game->info->version);
    st_text(c, 14, 31, b, INK);
    if (!s->game->info->scene_names) { st_text(c, 14, 60, "This game has no heavy scenes listed yet.", DIM); return; }
    if (ow_ui_button_lit(&s->ui, c, STUDIO_W - 118, 24, 110, 20, s->testing ? "Stop" : "Run the test", !s->testing)) {
        int was = s->testing;
        compare_leave(s);
        if (!was) {
            s->pair[0] = s->host->open(s->which, 1, &why);
            if (!s->pair[0]) studio_say(s, why);
            else { run_start(&s->run[0], s->pair[0]); s->testing = 1; s->had_test = s->had_both = 0; s->stress_i = s->which; }
        }
    }
    if (s->testing && work(s)) {
        s->had_test = !s->run[0].failed;
        if (s->run[0].failed) studio_say(s, "The test could not get into the game, or it stopped.");
        compare_leave(s);
    }
    if (!s->testing && !(s->had_test && s->stress_i == s->which)) {
        st_text(c, 14, 60, "Plays the game's heaviest scenes by itself, and lists what's near or past a DSi limit.", INK);
        st_text(c, 14, 76, "It runs on a copy with an empty SD card, so your worlds and the game you have open stay as they are.", DIM);
        return;
    }
    table(c, r, y);
    y = 48 + 16 + r->nscene * 15 + 12;
    if (s->testing) {
        progress(s, b, sizeof(b));
        if (y > c->h - SX_H - 4) y = c->h - SX_H - 4;
        st_blit(c, 8, y, s->pair[0]->top, SX_W, SX_H);
        st_text(c, 280, y + 4, b, INK);
        st_text(c, 280, y + 20, "You can leave it running. Another tab stops it.", DIM);
    } else {
        verdicts(c, r, 14, y, c->h - 44);
        st_text(c, 14, c->h - 38, "3D engine: how much of a frame the DSi's 3D chip needs just to take in the scene, by the published timings.", DIM);
        st_text(c, 14, c->h - 26, "Game code: this PC's time in the game's own code, next to the calmest scene. A rough guide to what's heavy.", DIM);
        st_text(c, 14, c->h - 14, "Neither is a DSi's speed. Only your DSi can tell you that.", DIM);
    }
}

/* ---------------------------------------------------------------- the before and after */
void compare_leave(Studio *s)
{
    if (s->pair[0]) s->host->close(1);
    if (s->pair[1]) s->host->close(2);
    s->pair[0] = s->pair[1] = NULL;
    s->testing = 0;
}
static int open_pair(Studio *s)
{
    const char *why = "";
    int i;
    compare_leave(s);
    for (i = 0; i < 2; i++) if (!(s->pair[i] = s->host->open(s->pair_i[i], i + 1, &why))) { studio_say(s, why); compare_leave(s); return 0; }
    return 1;
}
/* the next library of the same game, up or down */
static int next_version(const StudioHost *h, int i, const char *name)
{
    int k;
    for (k = 1; k <= h->n; k++) if (!strcmp(h->g[(i + k) % h->n].name, name)) return (i + k) % h->n;
    return i;
}
static void delta(char *b, size_t n, int32_t d)
{
    char v[16];
    st_number(v, sizeof(v), (uint32_t)(d < 0 ? -d : d));
    snprintf(b, n, "%s%s", d > 0 ? "+" : d < 0 ? "-" : "", d ? v : "same");
}
/* a line of both, at three column ends: before, after, and the difference; more is amber, less green */
static void pair_row(OwCanvas *c, int x, int y, const int end[3], const StudioBar *q, uint32_t a, uint32_t b)
{
    char t[32];
    int32_t d;
    snprintf(t, sizeof(t), "%s%s", q->name, q->kb ? ", KB" : "");
    st_text(c, x, y, t, DIM);
    st_value(t, sizeof(t), q, a); st_right(c, end[0], y, t, INK);
    st_value(t, sizeof(t), q, b); st_right(c, end[1], y, t, st_percent(b, q->max) >= STUDIO_WARN ? st_colour(st_percent(b, q->max)) : INK);
    d = q->kb ? (int32_t)((b + 1023) / 1024) - (int32_t)((a + 1023) / 1024) : (int32_t)(b - a);
    delta(t, sizeof(t), d);
    st_right(c, end[2], y, t, d > 0 ? AMBER : d < 0 ? GOOD : DIM);
}

static void both_table(OwCanvas *c, const Run *a, const Run *b)
{
    static const int E[4][3] = { { 226, 268, 320 }, { 366, 408, 460 }, { 506, 542, 584 }, { 0, 0, 720 } };
    static const char *const HEAD[4] = { "Vertices", "Polygons", "3D engine", "Game code" };
    static const char *const BAR[2] = { "Vertices", "Polygons" };
    const int BE[3] = { 226, 298, 370 };
    char t[64];
    int i, k, y = 52;
    double all = 0;
    int counted = 0;
    ow_fill(c, 8, y, STUDIO_W - 16, 28, PANEL);
    st_text(c, 14, y + 4, "Most in any frame", DIM);
    for (k = 0; k < 4; k++) st_right(c, E[k][2], y + 4, HEAD[k], INK);
    for (k = 0; k < 3; k++) { st_right(c, E[k][0], y + 16, "Before", DIM); st_right(c, E[k][1], y + 16, "After", DIM); }
    y += 30;
    for (i = 0; i < a->nscene && i < b->nscene; i++, y += 15) {
        const SceneResult *p = &a->r[i], *q = &b->r[i];
        int32_t d;
        st_text(c, 14, y + 3, b->name[i], INK);
        if (!p->frames || !q->frames) { st_right(c, E[0][2], y + 3, "did not run in both", AMBER); continue; }
        for (k = 0; k < 3; k++) {
            int n = k < 2 ? run_bar(a, BAR[k]) : 0, m = k < 2 ? run_bar(b, BAR[k]) : 0;
            uint32_t u, v;
            if (n < 0 || m < 0) continue;
            u = k < 2 ? p->peak[n] : (uint32_t)st_percent(p->cycles, SX_FRAME_CYCLES);
            v = k < 2 ? q->peak[m] : (uint32_t)st_percent(q->cycles, SX_FRAME_CYCLES);
            st_number(t, 16, u); if (k == 2) strcat(t, "%"); st_right(c, E[k][0], y + 3, t, INK);
            st_number(t, 16, v); if (k == 2) strcat(t, "%"); st_right(c, E[k][1], y + 3, t, INK);
            d = (int32_t)(v - u);
            delta(t, sizeof(t), d);
            st_right(c, E[k][2], y + 3, t, d > 0 ? AMBER : d < 0 ? GOOD : DIM);
        }
        if (p->code && q->code) {
            double x = (double)q->code / p->code;
            all += x; counted++;
            d = (int32_t)(x * 100 + 0.5) - 100;
            if (d > -12 && d < 12) snprintf(t, sizeof(t), "about same"); else snprintf(t, sizeof(t), "%+d%%", (int)d);
            st_right(c, E[3][2], y + 3, t, d >= 12 ? AMBER : d <= -12 ? GOOD : DIM);
        }
    }
    y += 10;
    ow_fill(c, 8, y, 370, 16, PANEL);
    st_text(c, 14, y + 4, "Most in the whole test", DIM);
    st_right(c, BE[0], y + 4, "Before", DIM); st_right(c, BE[1], y + 4, "After", DIM); st_right(c, BE[2], y + 4, "Change", DIM);
    for (i = 0, k = y + 20; i < b->nbar; i++) {
        int n = run_bar(a, b->bar[i].name);
        if (n < 0) continue;
        pair_row(c, 14, k, BE, &b->bar[i], run_peak(a, n, NULL), run_peak(b, i, NULL));
        k += 14;
    }
    y += 4;
    st_text(c, 400, y, "What the newer one costs", INK);
    i = run_bar(b, "Program");
    if (i >= 0 && b->bar[i].max > run_peak(b, i, NULL)) {
        snprintf(t, sizeof(t), "Room left for the program: %u KB", (unsigned)((b->bar[i].max - run_peak(b, i, NULL)) / 1024));
        st_text(c, 400, y + 16, t, INK);
    }
    if (counted) {
        k = (int)(all / counted * 100 + 0.5) - 100;
        if (k > -8 && k < 8) snprintf(t, sizeof(t), "Game code: about the same overall");
        else snprintf(t, sizeof(t), "Game code: about %d%% %s overall (guide)", k < 0 ? -k : k, k < 0 ? "less" : "more");
        st_text(c, 400, y + 30, t, k >= 8 ? AMBER : k <= -8 ? GOOD : INK);
    }
    st_text(c, 400, y + 52, "Both ran the same scenes on the same land. Game code", DIM);
    st_text(c, 400, y + 64, "is this PC's time, so take it as a rough guide, not a", DIM);
    st_text(c, 400, y + 76, "DSi's speed.", DIM);
}

void compare_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const int END[3] = { 146, 200, 254 };
    const StudioHost *h = s->host;
    const char *name = s->game->info->name;
    StudioBar bar[2][STUDIO_BARS];
    char b[96];
    int i, k, x = SCREEN2_X + SX_W + 8, y, versions = 0, view;
    for (i = 0; i < h->n; i++) versions += !strcmp(h->g[i].name, name);
    if (versions < 2) {
        snprintf(b, sizeof(b), "Only one version of %.24s is here.", name);
        st_text(c, 14, 32, b, INK);
        st_text(c, 14, 48, "Put another one's file in the \"games\" folder to see them side by side.", DIM);
        return;
    }
    if (s->pair_i[0] < 0 || strcmp(h->g[s->pair_i[0]].name, name) || strcmp(h->g[s->pair_i[1]].name, name)) {   /* the newest two */
        for (i = 0; strcmp(h->g[i].name, name); i++) ;
        s->pair_i[1] = i;
        s->pair_i[0] = next_version(h, i, name);
        s->had_both = s->results = 0;
    }
    if (!s->pair[0] && !(s->had_both && s->results) && !open_pair(s)) { st_text(c, 14, 60, "They could not be opened together.", INK); return; }

    if (s->testing) {
        if (work(s)) {
            int was = s->testing;
            s->testing = 0;
            if (s->run[0].failed || s->run[1].failed) studio_say(s, "One of them stopped.");
            else if (was == 2) { s->had_both = s->results = 1; s->had_test = 0; compare_leave(s); }
        }
    } else if (s->pair[0]) {
        SxInput g;
        memset(&g, 0, sizeof(g));
        g.keys = in->keys & ~(uint32_t)SX_TOUCH;
        if (s->touching) g.keys |= SX_TOUCH;
        g.touch_x = in->ptr_x - (s->touching == 2 ? SCREEN2_X : SCREEN_X);
        g.touch_y = in->ptr_y - BOTTOM_Y;
        for (i = 0; i < 2; i++) s->pair[i]->step(&g);
    }

    view = s->had_both && s->results && !s->testing;
    if (view) {
        snprintf(b, sizeof(b), "Before: %.36s   After: %.36s", s->run[0].title, s->run[1].title);
        st_text(c, 14, 31, b, INK);
        both_table(c, &s->run[0], &s->run[1]);
        if (ow_ui_button(&s->ui, c, STUDIO_W - 138, 24, 130, 20, "Play side by side")) s->results = 0;
        return;
    }
    if (!s->pair[0]) return;
    for (i = 0; i < 2; i++) {
        k = i ? SCREEN2_X : SCREEN_X;
        st_blit(c, k, TOP_Y, s->pair[i]->top, SX_W, SX_H);
        st_blit(c, k, BOTTOM_Y, s->pair[i]->bottom, SX_W, SX_H);
    }
    y = TOP_Y;
    ow_fill(c, x - 2, y, STUDIO_W - x - 2, BODY_H, PANEL);
    for (i = 0; i < 2; i++) {
        st_text(c, x + 4, y + 8 + i * 22, i ? "After, right" : "Before, left", INK);
        if (ow_ui_button(&s->ui, c, x + 96, y + 3 + i * 22, 154, 19, h->g[s->pair_i[i]].version) && !s->testing) {
            s->pair_i[i] = next_version(h, s->pair_i[i], name);
            if (s->pair_i[0] == s->pair_i[1] && versions > 2) s->pair_i[i] = next_version(h, s->pair_i[i], name);
            else if (s->pair_i[0] == s->pair_i[1]) s->pair_i[!i] = next_version(h, s->pair_i[!i], name);     /* two of them: swap */
            s->had_both = 0;
            open_pair(s);
            return;
        }
    }
    y += 54;
    st_right(c, x + END[0], y, "Before", DIM); st_right(c, x + END[1], y, "After", DIM); st_right(c, x + END[2] - 2, y, "Change", DIM);
    y += 14;
    for (i = 0; i < 2; i++) { k = st_measure(s->pair[i], bar[i]); while (k < STUDIO_BARS) bar[i][k++].name[0] = 0; }
    for (i = 0; i < STUDIO_BARS; i++) if (bar[1][i].name[0] && !strcmp(bar[0][i].name, bar[1][i].name)) {
        int e[3];
        for (k = 0; k < 3; k++) e[k] = x + END[k] - (k == 2) * 2;
        pair_row(c, x + 2, y, e, &bar[1][i], bar[0][i].used, bar[1][i].used);
        y += 15;
    }
    y = TOP_Y + 54 + 14 + STUDIO_BARS * 15 + 6;             /* the buttons stay put when a game's own meters come and go */
    if (s->testing) {
        progress(s, b, sizeof(b));
        st_text(c, x + 4, y, b, INK);
        if (ow_ui_button(&s->ui, c, x + 4, y + 16, 246, 22, "Stop")) { s->testing = 0; open_pair(s); }
    } else {
        if (s->game->info->scene_names && ow_ui_button_lit(&s->ui, c, x + 4, y, 246, 22, "Stress test both", 1)) {
            if (open_pair(s)) {
                for (i = 0; i < 2; i++) run_start(&s->run[i], s->pair[i]);
                s->testing = 2;
                s->had_both = s->had_test = 0;
            }
        }
        if (s->game->info->scene && ow_ui_button(&s->ui, c, x + 4, y + 26, 246, 22, "Take both to the same place")) {
            if (open_pair(s)) {
                for (i = 0; i < 2; i++) { run_start(&s->run[i], s->pair[i]); s->run[i].nscene = 0; }
                s->testing = 3;
                s->had_both = s->had_test = 0;
            }
        }
        if (ow_ui_button(&s->ui, c, x + 4, y + 52, 246, 22, "Start both again")) open_pair(s);
        if (s->had_both && ow_ui_button(&s->ui, c, x + 4, y + 78, 246, 22, "Show the test's results")) { s->results = 1; compare_leave(s); }
    }
    y = TOP_Y + BODY_H - 64;
    st_text(c, x + 4, y, "Your buttons and stylus go to both.", INK);
    st_text(c, x + 4, y + 16, "They are copies with empty SD cards,", DIM);
    st_text(c, x + 4, y + 28, "so your own worlds aren't touched.", DIM);
}
