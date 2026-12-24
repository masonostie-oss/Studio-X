/* PC next to DSi: the game's PC version beside the one being played, in the same world. It starts from the save the tape
 * (replay.c) has just made of it and is handed every step the player makes, as a replay is, only live. Once a second what a
 * player would notice is compared on both sides, and a light says if it is the same. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <string.h>

#define WIDE_X (PANEL_X + 3)
#define ROW_Y (TOP_Y + SX_WIDE_H + 3)
enum { NOT_YET, OPENING, WAITING, TOGETHER, CANT };

static void say_why(Pair *p, const char *why) { snprintf(p->why, sizeof(p->why), "%s", why); p->stage = CANT; }
void pair_leave(Studio *s)
{
    Pair *p = &s->twin;
    s->tape.hold = 0;
    if (!p->stage) return;
    memset(&p->q.p, 0, sizeof(p->q.p));                   /* the tape's, not ours to free */
    player_free(&p->q);
    if (p->open) s->host->close(PAIR_SLOT);
    memset(p, 0, sizeof(*p));
}
static void begin(Studio *s)
{
    static Replay none;
    Pair *p = &s->twin;
    const char *why = "";
    const SxGame *g;
    memset(p, 0, sizeof(*p));
    if (!studio_file(s->host, s->which + PC_SIDE)) { say_why(p, "The PC version of this one isn't in the games folder."); return; }
    if (!tape_can(s->game)) { say_why(p, "This game can't run both side by side yet."); return; }
    if (!(g = s->host->open(s->which + PC_SIDE, PAIR_SLOT, &why)) || !g->wide) { say_why(p, g ? "That is not a PC version." : why); p->open = g != NULL; return; }
    p->open = 1;
    p->stage = OPENING;
    player_start(&p->q, g, s->host->card[PAIR_SLOT], &none, NULL);
    s->tape.hold = 1;
}
/* the PC side in the world as it was where the piece being recorded began */
static int join(Studio *s)
{
    Pair *p = &s->twin;
    Tape *t = &s->tape;
    char from[FS_PATH], to[FS_PATH];
    snprintf(from, sizeof(from), TAPE_DIR "/%d", t->at);
    snprintf(to, sizeof(to), "%splay%d", p->q.card, p->q.loads++ & 1);
    fs_remove_tree(to);
    if (!fs_copy_tree(from, to, 0xFFFFFFFFu)) { say_why(p, "The world could not be copied. Is the disk full?"); return 0; }
    p->q.p = t->p[t->at];
    p->cut = t->cuts;
    p->given = p->row = p->differs = 0;
    if (!player_world(&p->q, to)) { say_why(p, p->q.why); return 0; }
    p->stage = TOGETHER;
    return 1;
}
static void compare(Studio *s)
{
    Pair *p = &s->twin;
    const Piece *a = &p->q.p;
    FactRow v;
    int i;
    while (p->row < a->facts && p->q.g->take_facts(v, 1)) {
        for (i = 0; i < a->names && !p->differs; i++) if (v[i] != a->fact[p->row][i]) {
            p->differs = 1;
            p->what = i;
            p->since = p->row;
        }
        p->row++;
    }
}
/* one frame of the PC side, after the DSi's. see: its picture is looked at */
void pair_frame(Studio *s, const StudioInput *in, int see)
{
    Pair *p = &s->twin;
    Tape *t = &s->tape;
    SxInput press;
    int32_t eye[2];
    uint32_t us = s->host->us();
    int done;
    if (!p->stage) begin(s);
    if (p->stage == CANT || !p->open) return;
    if (p->stage == OPENING) {
        while (!p->q.stage && s->host->us() - us < 12000) player_enter(&p->q);
        if (p->q.stage < 0) { say_why(p, p->q.why); return; }
        if (!p->q.stage) return;
        p->stage = WAITING;
    }
    if (t->too_big) { say_why(p, "This world is too big to copy across (over 64 MB)."); return; }
    if (!t->on) { p->stage = WAITING; return; }
    if ((p->stage == WAITING || p->cut != t->cuts) && !join(s)) return;
    p->q.p = t->p[t->at];                                 /* it grows, and may have moved */
    done = (int)p->q.g->done();
    if (p->given == done) {                               /* behind: the steps are run right away, as many as there is time for */
        while (p->given < p->q.p.steps - 2 && s->host->us() - us < 8000) {
            if (!player_step(&p->q, p->given)) { say_why(p, p->q.why); return; }
            p->given++;
        }
        done = p->given;
    }
    /* up to date: handed over, for its own next tick. Far behind (its menu was open): none, so that the lot above can run */
    while (p->given < p->q.p.steps && p->given < done + 3 && p->q.p.steps - p->given < 9) {
        if (player_waits(&p->q, p->given)) {
            if (p->given > done) break;
            player_numbers(&p->q, p->given);
        }
        if (!p->q.g->give(p->q.p.step + p->given * p->q.p.step_bytes, 0)) break;
        p->given++;
    }
    memset(&press, 0, sizeof(press));
    press.touch_x = in->ptr_x - WIDE_X;
    press.touch_y = in->ptr_y - TOP_Y;
    if (s->touching == 3) press.keys |= SX_TOUCH;
    if (p->press > 0) { p->press--; press.keys |= p->key; }
    if (s->game->info->eye && p->q.p.steps - done < 4) { s->game->info->eye(eye, 0); p->q.g->info->eye(eye, 1); }
    if (!see || p->slow > 1) press.keys |= SX_UNSEEN;     /* on a slow PC, every other picture */
    us = s->host->us();
    p->q.g->step(&press);
    us = s->host->us() - us;
    if (p->slow > 1) p->slow = 1;
    else if (see && us > 11000) { if (++p->heavy > 30) { p->slow = 2; p->heavy = 30; } }
    else if (p->heavy > 0) { if (!--p->heavy) p->slow = 0; }
    if (p->q.g->stats->fatal) { say_why(p, p->q.g->stats->fatal); return; }
    compare(s);
}

void pair_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    static const char *const LINE1[] = { "Getting the PC version ready...", "Getting the PC version ready...",
                                         "Open a world on the left, and the PC version joins you there." };
    Pair *p = &s->twin;
    StudioInput keys = *in;
    char b[96];
    const char *line = NULL;
    int x = WIDE_X, right = STUDIO_W - 8, good = p->stage == TOGETHER && !p->differs;
    keys.picture = 0;                                     /* it takes both, below */
    studio_keys(s, &keys, c);
    ow_fill(c, PANEL_X, TOP_Y, PANEL_W, SX_WIDE_H, PANEL);
    if (p->flip) st_twice(c, x, TOP_Y, s->game->top);       /* to flip between the two */
    else if (p->stage == TOGETHER) st_blit(c, x, TOP_Y, p->q.g->wide, SX_WIDE_W, SX_WIDE_H);
    else line = p->stage == CANT ? p->why : LINE1[p->stage];
    if (line) st_text(c, x + 14, TOP_Y + 14, line, p->stage == CANT ? AMBER : INK);
    if (p->stage == WAITING) st_text(c, x + 14, TOP_Y + 28, "It follows every move you make there.", DIM);
    if (in->picture) studio_tab_picture(s, c, "PC and DSi");

    if (ow_ui_button(&s->ui, c, right - 70, ROW_Y, 70, 18, "Start over")) { pair_leave(s); return; }
    if (ow_ui_button(&s->ui, c, right - 134, ROW_Y, 60, 18, "PC menu")) { p->press = 3; p->key = SX_START; }
    if (ow_ui_button(&s->ui, c, right - 198, ROW_Y, 60, 18, "PC bag")) { p->press = 3; p->key = SX_SELECT; }
    if (ow_ui_button_lit(&s->ui, c, right - 288, ROW_Y, 86, 18, p->flip ? "Show the PC" : "DSi up here", p->flip)) p->flip = !p->flip;
    if (p->stage != TOGETHER) return;
    ow_fill(c, x, ROW_Y + 4, 10, 10, good ? GOOD : RED);
    if (good) snprintf(b, sizeof(b), p->row < 2 ? "Same world" : "Same world, for %d:%02d", (p->row - 1) / 60, (p->row - 1) % 60);
    else snprintf(b, sizeof(b), "%d:%02d %.24s", p->since / 60, p->since % 60, p->q.g->info->facts[p->what].name);
    st_text(c, x + 16, ROW_Y + 5, b, good ? INK : AMBER);
}
