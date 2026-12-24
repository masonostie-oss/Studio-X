/* The bug button: what you saw, what you say about it, the world as it is and the last minute's moves, in one .zip that plays
 * again in Studio-X. And the box that asks for a line of text. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUG_DIR "bugs"
#define WORK TAPE_DIR "/bug"

void ask(Studio *s, int what, const char *text)
{
    s->ask = what;
    snprintf(s->ask_text, sizeof(s->ask_text), "%.*s", ASK_LEN, text);
    ow_ui_init(&s->ask_ui);
    s->ask_ui.swallow = 1;                                /* the press that opened it is not one of its own */
}

void bug_press(Studio *s)
{
    size_t n = SX_W * SX_H * 2;
    if (!s->game || s->ask) return;
    if (!s->bug_top) s->bug_top = (uint16_t *)malloc(n);
    if (!s->bug_bottom) s->bug_bottom = (uint16_t *)malloc(n);
    if (!s->bug_top || !s->bug_bottom) return;
    memcpy(s->bug_top, s->game->top, n);
    memcpy(s->bug_bottom, s->game->bottom, n);
    ask(s, ASK_BUG, "");
}

static void add(char *b, size_t n, const char *t) { strncat(b, t, n - strlen(b) - 1); }
static void what(Studio *s, const char *note, const char *date, int secs, int world, char *b, size_t n)
{
    const SxGameInfo *info = s->game->info;
    const SxStats *t = s->game->stats;
    StudioBar bar[STUDIO_BARS];
    FactRow v;
    char l[200], m2[160], u[16], m[16];
    int i, k;
    snprintf(b, n, "%s\r\n\r\nGame: %s %s\r\nDate: %s\r\nReported from: %s\r\n", note[0] ? note : "(nothing written)", info->name, info->version, date,
             s->home ? "a scene's practice world" : "the player's own world");
    if (t->fatal) { snprintf(l, sizeof(l), "The game had stopped: %.120s\r\n", t->fatal); add(b, n, l); }
    if (secs) snprintf(l, sizeof(l), "Replay: the last %d:%02d before the button, in replay/\r\n", secs / 60, secs % 60);
    else snprintf(l, sizeof(l), "Replay: none (not in a world, or only just)\r\n");
    add(b, n, l);
    add(b, n, world ? "World: as it was then, in world/\r\n" : "World: none\r\n");
    if (secs && info->look) {
        add(b, n, "\r\nThen:\r\n");
        memset(v, 0, sizeof(v));
        info->look(v);
        for (i = 0; i < SX_FACTS && info->facts[i].name; i++) {
            if (info->facts[i].kind == SX_SAME) continue;
            if (info->facts[i].kind == SX_FINE) snprintf(l, sizeof(l), "  %s: %.2f\r\n", info->facts[i].name, v[i] / 4096.0);
            else snprintf(l, sizeof(l), "  %s: %d\r\n", info->facts[i].name, (int)v[i]);
            add(b, n, l);
        }
    }
    if (s->nums.changed) {
        int t, r, c;
        i = 0;
        snprintf(l, sizeof(l), "\r\nNumbers you had changed (all %d are in numbers.txt):\r\n", s->nums.changed);
        add(b, n, l);
        for (k = 0; k < 12 && numbers_next(&s->nums, &i, &t, &r, &c); k++) { numbers_line(&s->nums, t, r, c, m2, sizeof(m2)); snprintf(l, sizeof(l), "  %.150s\r\n", m2); add(b, n, l); }
    }
    add(b, n, "\r\nDSi budget then:\r\n");
    k = st_measure(s->game, bar);
    for (i = 0; i < k; i++) {
        st_value(u, sizeof(u), &bar[i], bar[i].used); st_value(m, sizeof(m), &bar[i], bar[i].max);
        snprintf(l, sizeof(l), "  %.19s: %s of %s %.7s (%d%%)\r\n", bar[i].name, u, m, bar[i].unit, st_percent(bar[i].used, bar[i].max));
        add(b, n, l);
    }
    if (t->lost) { snprintf(l, sizeof(l), "  %d polygons left out of the picture\r\n", t->lost); add(b, n, l); }
    add(b, n, "\r\nTo see it again: drop this .zip on Studio-X's window, then Watch it. Without a window:\r\n"
              "  test_play <folder of game libraries> replay <this .zip> [version]\r\n");
}

/* 1 = written; s->last_bug is its path */
int bug_save(Studio *s, const char *note)
{
    static char text[4096];
    static Replay r;
    uint8_t extra[SX_EXTRA];
    char when[32], path[96], title[40], say[120];
    const char *dir;
    int secs = 0, world = 0, ok, i;
    size_t n;
    Zip z;
    s->host->stamp(when, sizeof(when));
    fs_make(BUG_DIR);
    snprintf(path, sizeof(path), BUG_DIR "/%.20s %.12s bug %.20s.zip", s->game->info->name, s->game->info->version, when);
    for (i = 2; fs_is_file(path) && i < 100; i++)
        snprintf(path, sizeof(path), BUG_DIR "/%.20s %.12s bug %.20s %d.zip", s->game->info->name, s->game->info->version, when, i);
    snprintf(title, sizeof(title), "Bug: %.33s", note[0] ? note : when);
    if (!fs_is_dir(TAPE_DIR)) fs_scratch(TAPE_DIR);
    fs_remove_tree(WORK);                                 /* the tape has it all even if the game has stopped */
    if (tape_last(&s->tape, WORK, title, when, note) && replay_read(&r, WORK)) secs = r.seconds > 0 ? r.seconds : 1;
    if (!zip_start(&z, path)) { studio_say(s, "Could not write in the bugs folder."); return 0; }
    if (s->bug_top && cap_picture(TAPE_DIR "/picture.png", s->bug_top, s->bug_bottom, CAP_STACKED)) {
        FILE *f = fopen(TAPE_DIR "/picture.png", "rb");
        static uint8_t png[1024 * 1024 * 2];
        n = f ? fread(png, 1, sizeof(png), f) : 0;
        if (f) fclose(f);
        if (n && n < sizeof(png)) zip_file(&z, "picture.png", png, n);
        remove(TAPE_DIR "/picture.png");
    }
    if (secs) zip_tree(&z, "replay", WORK);
    if (tape_can(s->game) && !s->game->stats->fatal && (dir = s->game->info->save_now(extra)) != NULL) { zip_tree(&z, "world", dir); world = 1; }
    if (s->nums.changed && numbers_write(&s->nums, TAPE_DIR "/numbers.txt", when)) {
        FILE *f = fopen(TAPE_DIR "/numbers.txt", "rb");
        static char list[256 * 1024];
        n = f ? fread(list, 1, sizeof(list), f) : 0;
        if (f) fclose(f);
        if (n) zip_file(&z, "numbers.txt", list, n);
        remove(TAPE_DIR "/numbers.txt");
    }
    what(s, note, when, secs, world, text, sizeof(text));
    zip_file(&z, "what.txt", text, strlen(text));
    ok = zip_end(&z);
    fs_remove_tree(WORK);
    if (!ok) { remove(path); studio_say(s, "The bug could not be written. Is the disk full?"); return 0; }
    snprintf(s->last_bug, sizeof(s->last_bug), "%s", path);
    if (secs) snprintf(say, sizeof(say), "Bug saved, with your last %d:%02d: %.60s", secs / 60, secs % 60, path);
    else snprintf(say, sizeof(say), "Bug saved: %.80s", path);
    studio_say(s, say);
    return 1;
}

/* ---------------------------------------------------------------- the box */
static void done(Studio *s)
{
    int was = s->ask, n = (int)strlen(s->ask_text);
    while (n && s->ask_text[n - 1] == ' ') s->ask_text[--n] = 0;
    if (!n && was != ASK_BUG) return;                     /* a name can't be empty */
    s->ask = ASK_NONE;
    if (was == ASK_BUG) bug_save(s, s->ask_text);
    else if (was == ASK_SCENE) scene_save(s, s->ask_text);
    else if (was == ASK_NUMBER) tune_typed(s, s->ask_text);
    else replay_rename(s, s->ask_text);
}
void ask_box(Studio *s, const StudioInput *in, OwCanvas *c)
{
    static const char *const HEAD[] = { "", "What looked wrong?", "Name this scene", "Name this replay", "Type the number" };
    int most = s->ask == ASK_BUG ? ASK_LEN : s->ask == ASK_SCENE ? 31 : s->ask == ASK_NUMBER ? 12 : 38, n = (int)strlen(s->ask_text), w = 520, h = 96, x = (c->w - w) / 2, y = 130, cut;
    char b[ASK_LEN + 4];
    OwUiInput u;
    memset(&u, 0, sizeof(u));
    u.ptr_down = in->ptr_down; u.ptr_x = in->ptr_x; u.ptr_y = in->ptr_y; u.ptr_moved = in->ptr_moved;
    ow_ui_begin(&s->ask_ui, &u);
    if (in->back && n) s->ask_text[--n] = 0;
    if (in->typed >= ' ' && in->typed < 127 && n < most && (in->typed != ' ' || n)) { s->ask_text[n++] = in->typed; s->ask_text[n] = 0; }
    ow_fill(c, x - 1, y - 1, w + 2, h + 2, INK);
    ow_fill(c, x, y, w, h, PANEL);
    st_text(c, x + 10, y + 8, HEAD[s->ask], INK);
    if (s->ask == ASK_BUG) st_right(c, x + w - 10, y + 8, "The picture is from when you pressed the button.", DIM);
    if (s->ask == ASK_NUMBER) {
        const SxColumn *q = numbers_cell(&s->nums, s->num_table, s->num_row, s->num_col);
        char lo[24], hi[24], r[96];
        numbers_text(q, q->lowest, lo, sizeof(lo));
        numbers_text(q, q->highest, hi, sizeof(hi));
        snprintf(r, sizeof(r), "%.24s: from %s to %s", q->name, lo, hi);
        st_right(c, x + w - 10, y + 8, r, DIM);
    }
    ow_fill(c, x + 10, y + 22, w - 20, 34, BACK);
    snprintf(b, sizeof(b), "%s_", s->ask_text);
    cut = ow_ui_wrap_at(b, w - 32);
    if (cut > 0 && b[cut]) {
        char *rest = b + cut + (b[cut] == ' ');
        st_text(c, x + 16, y + 42, rest, INK);
        b[cut] = 0;
    }
    st_text(c, x + 16, y + 29, b, INK);
    if (ow_ui_button_lit(&s->ask_ui, c, x + 10, y + 66, 110, 22, s->ask == ASK_NUMBER ? "Set it" : "Save", 1) || in->enter) { ow_ui_end(&s->ask_ui); done(s); return; }
    if (ow_ui_button(&s->ask_ui, c, x + 128, y + 66, 90, 22, "Cancel") || in->esc) s->ask = ASK_NONE;
    st_right(c, x + w - 10, y + 73, s->ask == ASK_BUG ? "Your world and last moves go with it." : s->ask == ASK_NUMBER ? "Enter sets it." : "Enter saves it.", DIM);
    ow_ui_end(&s->ask_ui);
}
