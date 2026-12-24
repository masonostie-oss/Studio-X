/* The replays: the list, checking them on a version, and watching where it went another way. The work is in replay.c.
 * See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIST_W 292
#define ROWS 17
#define RIGHT_X (8 + LIST_W + 8)
#define RIGHT_W (STUDIO_W - RIGHT_X - 8)

/* ---------------------------------------------------------------- the list */
static int later(const void *a, const void *b)
{
    const ReplayRow *p = (const ReplayRow *)a, *q = (const ReplayRow *)b;
    int d = strcmp(q->r.date, p->r.date);
    return d ? d : strcmp(q->r.dir, p->r.dir);
}
static void read_list(Studio *s)
{
    char name[64], dir[96], keep[96] = "";
    int i;
    if (s->nreplay && s->replay_sel < s->nreplay) strcpy(keep, s->replay[s->replay_sel].r.dir);
    s->replay_listed = 1;
    s->nreplay = s->replay_sel = 0;
    if (!s->replay && !(s->replay = (ReplayRow *)malloc(REPLAYS_MAX * sizeof(ReplayRow)))) return;
    for (i = 0; s->nreplay < REPLAYS_MAX && fs_list(REPLAY_DIR, 1, i, name, sizeof(name)); i++) {
        ReplayRow *q = &s->replay[s->nreplay];
        memset(q, 0, sizeof(*q));
        snprintf(dir, sizeof(dir), REPLAY_DIR "/%s", name);
        if (replay_read(&q->r, dir) && !strcmp(q->r.game, s->game->info->name)) s->nreplay++;
    }
    qsort(s->replay, (size_t)s->nreplay, sizeof(ReplayRow), later);
    for (i = 0; i < s->nreplay; i++) if (!strcmp(s->replay[i].r.dir, keep)) s->replay_sel = i;
}
void replays_forget(Studio *s) { s->with_mine = s->check_pc = 0; s->replay_listed = s->nreplay = s->replay_sel = 0; s->check_on = -1; }
static void select_dir(Studio *s, const char *dir)
{
    int i;
    read_list(s);
    for (i = 0; i < s->nreplay; i++) if (!strcmp(s->replay[i].r.dir, dir)) {
        s->replay_sel = i;
        if (i < s->replay_scroll || i >= s->replay_scroll + ROWS) s->replay_scroll = i;
    }
}
static int find_version(const Studio *s, const char *version)
{
    const StudioHost *h = s->host;
    int i;
    for (i = 0; i < h->n; i++) if (!strcmp(h->g[i].name, s->game->info->name) && !strcmp(h->g[i].version, version)) return i;
    return -1;
}

/* ---------------------------------------------------------------- checking */
static void stop_check(Studio *s)
{
    if (s->checking) s->host->close(1);
    s->checking = s->check_all = 0;
}
static int start_check(Studio *s, int row)
{
    const char *why = "";
    const SxGame *g;
    ReplayRow *q = &s->replay[row];
    if (s->checking) s->host->close(1);
    s->checking = 0;
    check_free(&s->check);
    if (!(g = s->host->open(s->check_on + (s->check_pc ? PC_SIDE : 0), 1, &why))) { studio_say(s, why); s->check_all = 0; return 0; }
    s->check_row = row;
    s->checking = 1;
    q->state = 0;
    q->line[0] = 0;
    check_start(&s->check, g, s->host->card[1], &q->r, s->with_mine ? &s->nums : NULL);
    return 1;
}
/* what the check found, kept with the row; its library stays open until another is needed */
static void work_check(Studio *s)
{
    ReplayRow *q = &s->replay[s->check_row];
    char b[80];
    check_work(&s->check, s->host->us, 12000);
    if (!s->check.state) return;
    q->state = s->check.state;
    snprintf(q->on, sizeof(q->on), "%.16s%s", s->host->g[s->check_on].version, s->check_pc ? " PC" : "");
    check_line(&s->check, q->line, sizeof(q->line));
    if (s->check_all && s->check_row + 1 < s->nreplay) { s->replay_sel = s->check_row + 1; start_check(s, s->check_row + 1); return; }
    if (s->check_all) {
        int i, bad = 0;
        for (i = 0; i < s->nreplay; i++) bad += s->replay[i].state != CHECK_SAME;
        if (bad) snprintf(b, sizeof(b), "%d of %d replays need a look.", bad, s->nreplay);
        else snprintf(b, sizeof(b), "All %d replays play the same.", s->nreplay);
        studio_say(s, b);
    }
    s->check_all = 0;
    s->checking = 2;                                      /* over; still open, for its results */
}

/* ---------------------------------------------------------------- watching */
static void stop_watch(Studio *s)
{
    int i;
    for (i = 0; i < s->watch_n; i++) { player_free(&s->watch[i]); s->host->close(i + 1); }
    s->watching = s->watch_n = 0;
}
/* both versions from a few seconds before the first difference, or one from the start */
static void start_watch(Studio *s)
{
    const ReplayRow *q = &s->replay[s->replay_sel];
    const Check *k = &s->check;
    const char *why = "";
    int lib[2], i, n = 0, old = find_version(s, q->r.base), at = 0, piece = 0;
    int bad = q->state == CHECK_CHANGED || q->state == CHECK_BROKE;
    if (bad && s->check_row == s->replay_sel && k->state == q->state) {
        piece = q->state == CHECK_BROKE ? k->broke_piece : k->first_piece;
        at = (q->state == CHECK_BROKE ? k->broke_second : k->first_second) - 3;
        if (k->nd && (q->state != CHECK_BROKE || k->first_piece < piece)) differ_line(k, 0, s->watch_what, sizeof(s->watch_what));
        else snprintf(s->watch_what, sizeof(s->watch_what), "%.60s", q->line);
    } else snprintf(s->watch_what, sizeof(s->watch_what), "The whole replay, from its start.");
    if (s->with_mine && s->nums.changed) lib[n++] = s->check_on;
    else if (s->check_pc) lib[n++] = s->check_on;
    else if (bad && old >= 0 && old != s->check_on) lib[n++] = old;
    lib[n++] = s->check_on + (s->check_pc ? PC_SIDE : 0);
    stop_check(s);
    for (i = 0; i < n; i++) {
        const SxGame *g = s->host->open(lib[i], i + 1, &why);
        if (!g) { studio_say(s, why); s->watch_n = i; stop_watch(s); return; }
        player_start(&s->watch[i], g, s->host->card[i + 1], &q->r, s->with_mine && i == n - 1 ? &s->nums : NULL);
        snprintf(s->watch_title[i], sizeof(s->watch_title[i]), "%.12s%s", s->host->g[lib[i] % PC_SIDE].version, n < 2 ? "" : s->check_pc ? i ? ", PC" : ", DSi" : s->with_mine && s->nums.changed ? i ? ", your numbers" : ", as it is" : i ? ", new" : ", as it was");
        s->watch_n = i + 1;
    }
    s->watching = 1;                                      /* getting there */
    s->watch_from = at > 0 ? at : 0;
    s->watch_piece = piece;
    s->watch_paused = s->watch_end = 0;
    s->watch_step = -1;
}
/* the piece loaded, and run on quickly to the second asked for */
static void get_there(Studio *s)
{
    uint32_t t = s->host->us();
    int i;
    for (i = 0; i < s->watch_n; i++) {
        Player *p = &s->watch[i];
        while (!p->stage && s->host->us() - t < 12000) player_enter(p);
        if (!p->stage) return;
        if (p->stage < 0) { studio_say(s, p->why); stop_watch(s); return; }
    }
    if (s->watch_step < 0) {
        for (i = 0; i < s->watch_n; i++) if (!player_piece(&s->watch[i], s->watch_piece)) { studio_say(s, s->watch[i].why); stop_watch(s); return; }
        s->watch_step = 0;
        for (i = 0; i < s->watch_n; i++) s->watch[i].frame = 0;
    }
    while (s->watch_step < s->watch_from * s->watch[0].p.rate && s->watch_step < s->watch[0].p.steps) {
        if (s->host->us() - t > 12000) return;
        for (i = 0; i < s->watch_n; i++) player_step(&s->watch[i], s->watch_step);
        s->watch_step++;
    }
    for (i = 0; i < s->watch_n; i++) s->watch[i].frame = s->watch_step;       /* from here on: steps handed over */
    s->watching = 2;
}
static void play_on(Studio *s)
{
    static const SxInput NOTHING;
    int i, over = 1;
    for (i = 0; i < s->watch_n; i++) {
        Player *p = &s->watch[i];
        while (p->frame < p->p.steps && p->frame < (int)p->g->done() + 2) {
            if (player_waits(p, p->frame)) {              /* a number changes here: not before the steps ahead of it are done */
                if (p->frame > (int)p->g->done()) break;
                player_numbers(p, p->frame);
            }
            if (!p->g->give(p->p.step + p->frame * p->p.step_bytes, 0)) break;
            p->frame++;
        }
        if (!p->g->stats->fatal) { p->g->step(&NOTHING); over &= (int)p->g->done() >= p->p.steps; }
    }
    s->watch_step = (int)s->watch[0].g->done();
    if (s->watch_n > 1 && (int)s->watch[1].g->done() > s->watch_step) s->watch_step = (int)s->watch[1].g->done();
    if (!over) return;
    if (s->watch_piece + 1 < s->watch[0].r.pieces) { s->watch_piece++; s->watch_from = 0; s->watch_step = -1; s->watching = 1; }
    else s->watch_end = s->watch_paused = 1;
}
/* a PC version's picture at half its size, each pixel the middle of four */
static void half(OwCanvas *c, int x, int y, const uint16_t *px)
{
    int i, j;
    for (j = 0; j < SX_WIDE_H / 2; j++) for (i = 0; i < SX_WIDE_W / 2; i++) {
        const uint16_t *q = px + j * 2 * SX_WIDE_W + i * 2;
        uint32_t a = q[0], b = q[1], d = q[SX_WIDE_W], e = q[SX_WIDE_W + 1];
        uint32_t r = (a & 31) + (b & 31) + (d & 31) + (e & 31), g = (a >> 5 & 31) + (b >> 5 & 31) + (d >> 5 & 31) + (e >> 5 & 31);
        uint32_t l = (a >> 10 & 31) + (b >> 10 & 31) + (d >> 10 & 31) + (e >> 10 & 31);
        c->px[(y + j) * c->w + x + i] = (uint16_t)(0x8000 | r >> 2 | g >> 2 << 5 | l >> 2 << 10);
    }
}
static void watch_screen(Studio *s, OwCanvas *c)
{
    int i, x = SCREEN2_X + SX_W + 8, y = TOP_Y;
    char b[96], at[16];
    const Replay *r = &s->watch[0].r;
    if (s->watching == 1) get_there(s);
    else if (!s->watch_paused) play_on(s);
    if (!s->watching) return;
    for (i = 0; i < s->watch_n; i++) {
        int sx = i ? SCREEN2_X : SCREEN_X;
        if (s->watch[i].g->wide) { half(c, sx, TOP_Y, s->watch[i].g->wide); continue; }
        st_blit(c, sx, TOP_Y, s->watch[i].g->top, SX_W, SX_H);
        st_blit(c, sx, BOTTOM_Y, s->watch[i].g->bottom, SX_W, SX_H);
    }
    if (s->watch_n < 2) {
        ow_fill(c, SCREEN2_X, y, SX_W, BODY_H, PANEL);
        st_text(c, SCREEN2_X + 10, y + 8, "Only one version to watch:", DIM);
        st_text(c, SCREEN2_X + 10, y + 20, "after a check finds a change, the", DIM);
        st_text(c, SCREEN2_X + 10, y + 32, "old version plays beside the new.", DIM);
    }
    ow_fill(c, x - 2, y, STUDIO_W - x - 2, BODY_H, PANEL);
    snprintf(b, sizeof(b), "%.36s", r->name);
    st_text(c, x + 6, y + 8, b, INK);
    snprintf(b, sizeof(b), s->watch_n > 1 ? "Left: %s" : "Version %s", s->watch_title[0]);
    st_text(c, x + 6, y + 26, b, INK);
    if (s->watch_n > 1) { snprintf(b, sizeof(b), "Right: %s", s->watch_title[1]); st_text(c, x + 6, y + 40, b, INK); }
    replay_clock(at, sizeof(at), s->watch_piece, s->watch_step > 0 ? s->watch_step / (s->watch[0].p.rate ? s->watch[0].p.rate : 1) : 0, r);
    snprintf(b, sizeof(b), "%s of %d:%02d%s", at, r->seconds / 60, r->seconds % 60, s->watching == 1 ? "   getting there..." : s->watch_end ? "   the end" : "");
    st_text(c, x + 6, y + 62, b, INK);
    i = s->watch_what[0] ? ow_ui_wrap_at(s->watch_what, STUDIO_W - x - 22) : 0;
    if (i > 0 && s->watch_what[i]) {
        snprintf(b, sizeof(b), "%.*s", i, s->watch_what);
        st_text(c, x + 6, y + 80, b, AMBER);
        st_text(c, x + 6, y + 92, s->watch_what + i + (s->watch_what[i] == ' '), AMBER);
    } else st_text(c, x + 6, y + 80, s->watch_what, AMBER);
    y += 116;
    if (ow_ui_button(&s->ui, c, x + 4, y, 246, 22, s->watch_paused ? "Go on" : "Pause") && s->watching == 2 && !s->watch_end) s->watch_paused = !s->watch_paused;
    if (ow_ui_button(&s->ui, c, x + 4, y + 26, 246, 22, "Again from here") && s->watching == 2) {
        s->watching = 1;
        s->watch_step = -1;
        s->watch_paused = s->watch_end = 0;
    }
    if (ow_ui_button(&s->ui, c, x + 4, y + 52, 246, 22, "Back to the list")) stop_watch(s);
    st_text(c, x + 6, TOP_Y + BODY_H - 40, "These are copies on scratch cards,", DIM);
    st_text(c, x + 6, TOP_Y + BODY_H - 28, "so your own worlds aren't touched.", DIM);
}

void replays_leave(Studio *s)
{
    stop_watch(s);
    stop_check(s);
}

/* ---------------------------------------------------------------- naming, dropping, deleting */
void replay_rename(Studio *s, const char *name)
{
    Replay *r;
    if (s->replay_sel >= s->nreplay || !name[0]) return;
    r = &s->replay[s->replay_sel].r;
    snprintf(r->name, sizeof(r->name), "%.39s", name);
    if (s->check_row == s->replay_sel) strcpy(s->check.q.r.name, r->name);
    if (!replay_write(r)) studio_say(s, "Could not write its name. Is the folder writable?");
}
static void free_dir(char *dir, size_t n, const char *want)              /* a folder in replays not there yet */
{
    int i;
    snprintf(dir, n, REPLAY_DIR "/%.60s", want);
    for (i = 2; fs_is_dir(dir) && i < 1000; i++) snprintf(dir, n, REPLAY_DIR "/%.60s %d", want, i);
}
int bug_unpack(const char *zip, char *dir, size_t n)
{
    static Replay r;
    const char *b = strrchr(zip, '/'), *e;
    char want[64];
    b = b ? b + 1 : zip;
    e = strrchr(b, '.');
    snprintf(want, sizeof(want), "%.*s", e && e - b < 60 ? (int)(e - b) : 60, b);
    fs_make(REPLAY_DIR);
    free_dir(dir, n, want);
    if (!fs_make(dir)) return 0;
    if (zip_take(zip, "replay/", dir) > 0 && replay_read(&r, dir)) return 1;
    fs_remove_tree(dir);
    return 0;
}
int replay_drop(Studio *s, const char *path)
{
    static Replay r;
    char dir[96], b[120], info[FS_PATH];
    const char *base = strrchr(path, '/');
    size_t n = strlen(path);
    int got = 0, i;
    if (n > 4 && (!strcmp(path + n - 4, ".zip") || !strcmp(path + n - 4, ".ZIP"))) {
        got = bug_unpack(path, dir, sizeof(dir)) ? 1 : -1;
    } else {
        snprintf(info, sizeof(info), "%.400s/info.txt", path);
        if (!fs_is_file(info)) return 0;
        fs_make(REPLAY_DIR);
        free_dir(dir, sizeof(dir), base ? base + 1 : path);
        got = fs_copy_tree(path, dir, 0xFFFFFFFFu) && replay_read(&r, dir) ? 1 : -1;
        if (got < 0) fs_remove_tree(dir);                 /* only just made here */
    }
    if (got < 0) { studio_say(s, "There is no replay in that that Studio-X can read."); return 1; }
    replay_read(&r, dir);
    if (strcmp(r.game, s->game->info->name)) {
        for (i = 0; i < s->host->n && strcmp(s->host->g[i].name, r.game); i++) ;
        if (i == s->host->n || !studio_open(s, i)) { snprintf(b, sizeof(b), "It is for %.31s, which isn't here.", r.game); studio_say(s, b); return 1; }
    }
    replays_leave(s);
    select_dir(s, dir);
    s->tab = TAB_REPLAYS;
    snprintf(b, sizeof(b), "Added: %.60s", r.name);
    studio_say(s, b);
    return 1;
}
/* only a folder the list read from replays/, with its info.txt */
static void drop_replay(Studio *s)
{
    replays_leave(s);
    check_free(&s->check);
    if (!fs_remove_tree(s->replay[s->replay_sel].r.dir)) studio_say(s, "Part of it could not be deleted.");
    if (s->replay_sel) s->replay_sel--;
    read_list(s);
}

/* ---------------------------------------------------------------- the screen */
static uint16_t colour_of(int state) { return state == CHECK_SAME ? GOOD : state == CHECK_CHANGED ? AMBER : state == CHECK_BROKE ? RED : DIM; }
void replays_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    static const char *const SAID[] = { "", "same", "changed", "broke", "can't" };
    const StudioHost *h = s->host;
    int i, y = TOP_Y, x = RIGHT_X + 10, w = RIGHT_W - 20, sure = s->drop_sure;
    char b[128], line[96];
    ReplayRow *q;
    if (!tape_can(s->game)) { st_text(c, 14, 34, "This game can't record replays yet.", INK); return; }
    if (s->watching) { watch_screen(s, c); if (s->watching) return; }
    if (!s->replay_listed) read_list(s);
    if (s->check_on < 0 || s->check_on >= h->n || strcmp(h->g[s->check_on].name, s->game->info->name)) s->check_on = s->which;
    if (s->checking == 1) work_check(s);

    ow_fill(c, 8, y, LIST_W, BODY_H, PANEL);
    ow_fill(c, RIGHT_X, y, RIGHT_W, BODY_H, PANEL);
    st_text(c, 16, y + 8, "Replays", INK);
    if (s->nreplay && ow_ui_button(&s->ui, c, 8 + LIST_W - 114, y + 3, 110, 18, s->checking == 1 ? "Stop" : "Check them all")) {
        if (s->checking == 1) stop_check(s);
        else if (start_check(s, 0)) { for (i = 0; i < s->nreplay; i++) s->replay[i].state = 0; s->check_all = 1; s->replay_sel = 0; }
    }
    y += 26;
    if (in->ptr_x < RIGHT_X) s->replay_scroll -= in->wheel;
    if (s->check_all && s->check_row >= s->replay_scroll + ROWS) s->replay_scroll = s->check_row - ROWS + 1;
    if (s->replay_scroll > s->nreplay - ROWS) s->replay_scroll = s->nreplay - ROWS;
    if (s->replay_scroll < 0) s->replay_scroll = 0;
    for (i = s->replay_scroll; i < s->nreplay && i < s->replay_scroll + ROWS; i++, y += 20) {
        q = &s->replay[i];
        if (s->checking == 1 && i == s->check_row) snprintf(b, sizeof(b), "...");
        else if (q->state) snprintf(b, sizeof(b), "%s", SAID[q->state]);
        else snprintf(b, sizeof(b), "%d:%02d", q->r.seconds / 60, q->r.seconds % 60);
        if (st_row(s, c, 14, y, LIST_W - 12, q->r.name, b, colour_of(q->state), i == s->replay_sel)) { s->replay_sel = i; s->drop_sure = 0; }
    }
    y = TOP_Y + 8;
    if (!s->nreplay) {
        st_text(c, 16, TOP_Y + 30, "None yet.", DIM);
        st_text(c, x, y, "Record one in the Play tab: \"Record replay\", play a bit, stop.", INK);
        st_text(c, x, y + 20, "It keeps the world and your moves. Then any version can play it again by", DIM);
        st_text(c, x, y + 32, "itself, and anything that comes out another way is listed, to the second.", DIM);
        st_text(c, x, y + 52, "You can also drop a bug's .zip on this window.", DIM);
        return;
    }
    q = &s->replay[s->replay_sel];

    st_text(c, x, y, q->r.name, INK);
    if (ow_ui_button(&s->ui, c, x + w - 70, y - 4, 70, 18, "Rename")) ask(s, ASK_RENAME, q->r.name);
    snprintf(b, sizeof(b), "%d:%02d long, recorded in %s, %s", q->r.seconds / 60, q->r.seconds % 60, q->r.version, q->r.date);
    st_text(c, x, y + 14, b, DIM);
    y += 28;
    if (q->r.note[0]) {
        int cut = ow_ui_wrap_at(q->r.note, w);
        snprintf(b, sizeof(b), "%.*s", cut > 0 && cut < 120 ? cut : 119, q->r.note);
        st_text(c, x, y, b, INK);
        if (cut > 0 && q->r.note[cut]) {
            snprintf(b, sizeof(b), "%.70s", q->r.note + cut + (q->r.note[cut] == ' '));
            st_text(c, x, y + 12, b, INK);
            y += 12;
        }
        y += 16;
    }
    st_text(c, x, y + 8, "Check on version", DIM);
    snprintf(b, sizeof(b), "%.16s%s", h->g[s->check_on].version, s->check_pc ? " PC" : "");
    if (ow_ui_button(&s->ui, c, x + 110, y + 2, 110, 20, b)) {       /* each version's DSi side, then its PC side */
        stop_check(s);
        s->check_pc = !s->check_pc && studio_file(h, s->check_on + PC_SIDE);
        if (!s->check_pc) {
            for (i = 1; i <= h->n; i++) if (!strcmp(h->g[(s->check_on + i) % h->n].name, s->game->info->name)) break;
            s->check_on = (s->check_on + i) % h->n;
        }
        for (i = 0; i < s->nreplay; i++) s->replay[i].state = 0;
        return;
    }
    if (ow_ui_button_lit(&s->ui, c, x + 228, y + 2, 90, 20, "Check", 1) && s->checking != 1) start_check(s, s->replay_sel);
    if (s->nums.changed && ow_ui_button_lit(&s->ui, c, x + 324, y + 2, 140, 20, s->with_mine ? "Your numbers" : "The game's numbers", s->with_mine)) {
        stop_check(s);
        s->with_mine = !s->with_mine;
        for (i = 0; i < s->nreplay; i++) s->replay[i].state = 0;
        return;
    }
    y += 32;
    ow_fill(c, x, y - 4, w, 1, LINE);
    if (s->checking == 1 && s->check_row == s->replay_sel) {
        check_line(&s->check, line, sizeof(line));
        st_text(c, x, y + 4, line, INK);
        if (s->check.q.g->top) for (i = 0; i < SX_H; i++) memcpy(c->px + (y + 20 + i) * c->w + x, s->check.q.g->top + i * SX_W, SX_W * 2);
        return;
    }
    if (q->state) {
        const Check *k = &s->check;
        int mine = s->checking && s->check_row == s->replay_sel;
        ow_fill(c, x, y + 2, 3, 12, colour_of(q->state));
        snprintf(b, sizeof(b), "%s: %s", q->on, q->line);
        st_text(c, x + 9, y + 4, b, q->state == CHECK_SAME ? GOOD : colour_of(q->state));
        y += 20;
        if (mine && (q->state == CHECK_BROKE || q->state == CHECK_CANT)) { st_text(c, x + 9, y, k->q.why, INK); y += 14; }
        if (mine) for (i = 0; i < k->nd && i < 12; i++, y += 12) { differ_line(k, i, b, sizeof(b)); st_text(c, x + 9, y, b, INK); }
        else if (q->state != CHECK_SAME) { st_text(c, x + 9, y, "Press Check to see what.", DIM); y += 12; }
        if (mine && k->q.lacks) { st_text(c, x + 9, y, "It was played with changed numbers that this version doesn't have.", AMBER); y += 14; }
        if (q->state == CHECK_CHANGED && mine && s->with_mine && s->nums.changed) {
            st_text(c, x, y + 6, "That is what your changed numbers do to it.", DIM);
        } else if (q->state == CHECK_CHANGED && mine) {
            y += 6;
            if (s->check_pc) st_text(c, x, y, "The PC version plays it another way than the DSi's did.", DIM);
            else if (!strcmp(q->on, q->r.base)) st_text(c, x, y, "It plays back a little differently from how it was recorded.", DIM);
            else st_text(c, x, y, "Meant to change? Then press \"This is right now\".", DIM);
        }
    } else st_text(c, x, y + 4, "Not checked yet. It plays by itself, much faster than you did.", DIM);

    y = TOP_Y + BODY_H - 34;
    if (ow_ui_button_lit(&s->ui, c, x, y, 150, 24, q->state == CHECK_CHANGED || q->state == CHECK_BROKE ? "Watch where it changed" : "Watch it", q->state > CHECK_SAME)
        && q->state != CHECK_CANT) { start_watch(s); return; }
    if (q->state == CHECK_CHANGED && !s->check_pc && !(s->with_mine && s->nums.changed) && s->checking && s->check_row == s->replay_sel && ow_ui_button(&s->ui, c, x + 158, y, 130, 24, "This is right now")) {
        if (check_accept(&s->check)) {
            q->r = s->check.q.r;
            q->state = CHECK_SAME;
            stop_check(s);
            snprintf(q->line, sizeof(q->line), "Same as %s", q->r.base);
            studio_say(s, "From now on it is compared with this version.");
        } else studio_say(s, "Could not write it. Is the folder writable?");
    }
    if (ow_ui_button(&s->ui, c, x + w - 90, y, 90, 24, sure ? "Really?" : "Delete")) {
        if (!sure) { s->drop_sure = 1; return; }
        s->drop_sure = 0;
        drop_replay(s);
        return;
    }
    if (sure && s->ui.released) s->drop_sure = 0;
}
