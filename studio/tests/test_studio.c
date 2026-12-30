/* Runs the app's screens with real game libraries and no window.
 *   test_studio host-folder            checks, with every .so in the folder
 *   test_studio host-folder pictures   the same, and leaves pictures of the screens there
 *   test_studio host-folder - name     only the stress test, of the games whose name or version has that in it
 *   test_studio host-folder - A B      the stress test on versions A and B turn about, and how their game code compares
 * Replays, bugs and scenes are checked by test_play.c. SPDX-License-Identifier: MIT */
#include "host.h"

static void press(uint32_t k, int n) { in.keys = k; frames(n); in.keys = 0; frames(3); }
static const StudioBar *bar(const char *name)
{
    int i;
    for (i = 0; i < st.nbar; i++) if (!strcmp(st.bar[i].name, name)) return &st.bar[i];
    return NULL;
}

static void colours16(void)
{
    uint16_t a[256], b[256];
    int i, ch, n;
    for (i = 0; i < 256; i++) a[i] = OW_RGB(i % 16, 5, 9);
    n = studio_to16(a, 256, b, &ch);
    CHECK(n == 16 && ch == 0 && !memcmp(a, b, sizeof(a)));       /* 16 fit as they are */
    a[7] = 0;
    n = studio_to16(a, 256, b, &ch);
    CHECK(n == 17 && ch > 0 && b[7] == 0);                       /* see-through takes one, so two must join */
    for (i = 0; i < 256; i++) a[i] = OW_RGB(i % 32, i / 8, 31 - i % 32);
    studio_to16(a, 256, b, &ch);
    CHECK(studio_to16(b, 256, a, &ch) <= 16);
}

static int wait_test(int most)
{
    while (st.testing && most-- > 0) frames(1);
    return !st.testing;
}

/* the stress test's numbers as text, for a game's own thread to read */
static void print_run(const Run *r)
{
    int i, k;
    printf("\n%s: peak of each scene\n%-26s", r->title, "");
    for (k = 0; k < r->nbar; k++) printf(" %9.9s", r->bar[k].name);
    printf("  3D-engine  drawn code-us(1in4,1in20) frames\n");
    for (i = 0; i < r->nscene; i++) {
        const SceneResult *q = &r->r[i];
        printf("%-26s", r->name[i]);
        for (k = 0; k < r->nbar; k++) printf(" %9u", (unsigned)(r->bar[k].kb ? (q->peak[k] + 1023) / 1024 : q->peak[k]));
        printf("  %8d%% %5u%% %6u %6u %5d%s\n", st_percent(q->cycles, SX_FRAME_CYCLES), (unsigned)(q->drawn * 100ull / 49152),
               (unsigned)(q->code / 1000), (unsigned)(q->code_worst / 1000), q->frames, q->lost ? "  POLYGONS LEFT OUT" : "");
    }
    printf("%-26s", "limit");
    for (k = 0; k < r->nbar; k++) printf(" %9u", (unsigned)(r->bar[k].kb ? r->bar[k].max / 1024 : r->bar[k].max));
    printf("\n\n");
}

int main(int argc, char **argv)
{
    const SxGame *g;
    const StudioBar *b;
    const char *last = "";
    struct stat fs;
    int i, n, v, iron;

    colours16();
    if (argc < 2) return 1;
    shots = argc > 2 && strcmp(argv[2], "-") ? realpath(argv[2], NULL) : NULL;
    if (!setup(argv[1])) return 1;
    if (argc > 4) {
        static Run r[2];
        const char *why;
        for (n = 0; n < 2; n++) {
            for (i = 0; i < host.n && strcmp(host.g[i].version, argv[3 + n]); i++) ;
            if (i == host.n) { printf("no version %s here\n", argv[3 + n]); return 1; }
            run_start(&r[n], open_slot(i, n + 1, &why));
        }
        while (!r[0].done || !r[1].done) { run_frame(&r[0]); run_frame(&r[1]); }
        print_run(&r[0]);
        print_run(&r[1]);
        for (i = 0; i < r[0].nscene; i++) if (r[0].r[i].code)
            printf("%-26s game code %+d%%\n", r[0].name[i], (int)(r[1].r[i].code * 100.0 / r[0].r[i].code + 0.5) - 100);
        close_slot(1); close_slot(2);
        return 0;
    }
    if (argc > 3) {
        for (i = 0; i < host.n; i++) if (strstr(host.g[i].name, argv[3]) || strstr(host.g[i].version, argv[3])) {
            static Run r;
            const char *why;
            run_start(&r, open_slot(i, 1, &why));
            while (!r.done) run_frame(&r);
            print_run(&r);
            close_slot(1);
        }
        return 0;
    }

    /* the picker */
    studio_init(&st, &host);
    for (i = 0; i < 3000 && st.covers < host.n; i++) frames(1);
    frames(2);
    shot("1-games");
    CHECK(st.tab == TAB_GAMES && !st.game && st.covers == host.n);
    v = find_game("Voxel X", 0);
    iron = find_game("Ironfall", 0);
    for (i = 1; i < host.n; i++) CHECK(strcmp(host.g[i - 1].name, host.g[i].name) <= 0);

    /* a game with nothing but a name, meters and scenes works in every tab */
    if (iron >= 0) {
        CHECK(studio_open(&st, iron));
        st.tab = TAB_PLAY;
        frames(30);
        shot("2-ironfall-start");
        press(SX_UP, 30);
        in.ptr_down = in.ptr_moved = 1;
        for (i = 0; i < 60; i++) { in.ptr_x = SCREEN_X + 60 + i * 2; in.ptr_y = BOTTOM_Y + 100; frames(1); }
        in.ptr_down = 0;
        frames(5);
        shot("2-ironfall");
        CHECK(!st.game->stats->fatal && st.game->stats->polys > 5);
        go(TAB_TEXTURES); go(TAB_WORLDS); frames(2);
        go(TAB_COMPARE); frames(2);
        go(TAB_STRESS); frames(2);
        tap(740, 34);
        CHECK(st.testing == 1 && wait_test(20000) && st.had_test);
        frames(1);
        shot("3-ironfall-stress");
        for (i = 0; i < st.run[0].nscene; i++) CHECK(st.run[0].r[i].frames > 100);
        print_run(&st.run[0]);
    }
    if (v < 0) { studio_quit(&st); printf("studio: no Voxel X here: %s\n", fails ? "FAILED" : "ok"); return fails != 0; }

    /* Voxel X, from its card */
    go(TAB_GAMES);
    for (n = i = 0; i < v; i++) n += i == 0 || strcmp(host.g[i].name, host.g[i - 1].name) != 0;
    tap(10 + n % 3 * 263 + 100, 44 + n / 3 * 194 + 60);
    CHECK(st.tab == TAB_PLAY && st.which == v && st.game);
    if (!st.game) return 1;
    g = st.game;
    frames(20);
    CHECK(!g->stats->fatal && !g->stats->unsupported);
    CHECK(g->stats->tex_used > 0 && g->stats->tex_used <= g->stats->tex_max);
    CHECK(g->stats->heap > 1024 * 1024 && g->stats->prog > 1024 * 1024);
    for (n = i = 0; i < SX_W * SX_H; i++) n += g->bottom[i] != 0x8000;
    CHECK(n > 1000);

    /* into a new world with the d-pad and A alone, trying buttons in a fixed shuffle (B and START leave a dead end),
     * so a new menu layout doesn't matter */
    for (i = 0; i < 300 && !(g->stats->polys > 100); i++) {
        static uint32_t r = 7;
        r = r * 1103515245u + 12345u;
        for (n = (int)(r >> 16 & 7); n > 0; n--) press(SX_DOWN, 2);
        press((r >> 20 & 7) > 1 ? SX_A : r >> 20 & 1 ? SX_START : SX_B, 3);
        frames(12);
    }
    frames(300);
    CHECK(g->stats->polys > 100 && g->stats->verts >= g->stats->polys * 3 && g->stats->sent >= g->stats->polys);
    CHECK(g->stats->polys <= SX_POLY_MAX && g->stats->verts <= SX_VERT_MAX && !g->stats->lost);
    CHECK(g->stats->gx_cycles > 1000 && g->stats->gx_cycles < 2 * SX_FRAME_CYCLES && g->stats->drawn > 10000);
    CHECK((b = bar("Vertices")) && b->used == (uint32_t)g->stats->verts && b->peak >= b->used);
    CHECK(bar("Memory") && bar("Textures") && bar("Polygons") && bar("Ground shapes"));
    for (n = 0, i = 1; i < SX_W * SX_H; i++) n += g->top[i] != g->top[i - 1];
    CHECK(n > 2000);                                             /* a picture, not a flat colour */

    /* look around with the stylus, then walk, with a clip running */
    in.ptr_down = in.ptr_moved = 1;
    for (i = 0; i < 30; i++) { in.ptr_x = SCREEN_X + 60 + i * 3; in.ptr_y = BOTTOM_Y + 100; frames(1); }
    in.ptr_down = 0;
    frames(2);
    in.clip = 1; frames(1); in.clip = 0;
    CHECK(st.clip != NULL);
    press(SX_UP, 150);
    shot("4-voxel");
    in.clip = 1; frames(1); in.clip = 0;
    CHECK(st.clip == NULL && !stat(st.saved, &fs) && fs.st_size > 500000);
    in.picture = 1; frames(1); in.picture = 0;
    CHECK(!stat(st.saved, &fs) && fs.st_size > 5000);
    CHECK(!g->stats->fatal);

    /* pausing holds the game still */
    in.pause = 1; frames(1); in.pause = 0;
    n = (int)g->stats->frames;
    frames(5);
    CHECK((int)g->stats->frames == n);
    in.pause = 1; frames(1); in.pause = 0;
    CHECK((int)g->stats->frames == n + 1);

    /* the texture viewer: what sits in the DSi's memory today is the same picture as the PC's */
    go(TAB_TEXTURES);
    frames(2);
    CHECK(st.ntex == g->info->tex_count() && st.ntex > 100);
    for (n = i = 0; i < st.ntex; i++) n += st.tex[i].t.has_dsi;
    CHECK(n == st.ntex);
    shot("5-textures");
    in.dx = 1; frames(1); in.dx = 0;
    CHECK(st.sel == 1);
    for (n = i = 0; i < st.ntex; i++) n += st.tex[i].changed > 0;
    printf("16 colours would change %d of %d pictures; %u KB now, %u KB then\n", n, st.ntex, (unsigned)(st.dsi_total / 1024), (unsigned)(st.dsi16_total / 1024));
    CHECK(st.dsi16_total < st.dsi_total);

    /* the world viewer, on the world just made, which it must leave alone */
    go(TAB_PLAY);
    press(SX_B, 3); frames(20);                                  /* out of any screen the walk opened (B jumps in the world) */
    in.ptr_down = in.ptr_moved = 1;                              /* look down and dig, so there is something to save */
    for (i = 0; i < 60; i++) { in.ptr_x = SCREEN_X + 100; in.ptr_y = BOTTOM_Y + 50 + i * 2; frames(1); }
    in.ptr_down = 0;
    frames(2);
    press(SX_L, 200);
    press(SX_R, 200);
    press(SX_LID, 2);                                            /* saves */
    {
        uint32_t was = folder_sum("sd");
        go(TAB_WORLDS);
        frames(1);
        CHECK(st.nworlds >= 1);
        tap(100, 60);
        CHECK(st.world_open);
        for (i = 0; i < 400 && (st.loading || i < 2); i++) frames(1);
        CHECK(!st.loading);
        shot("6-world");
        for (n = i = 0; i < TILE_CACHE; i++) n |= 1 << st.tiles[i].state;
        CHECK(n >> 2 & 1 && n >> 3 & 1);                         /* some land saved, some as made */
        st.zoom = -1; frames(3);
        in.ptr_x = 500; in.ptr_y = 200; in.wheel = 1; frames(1); in.wheel = 0;
        CHECK(st.zoom == 0);
        n = st.mx;
        in.ptr_down = in.ptr_moved = 1; frames(1); in.ptr_x -= 64; frames(1); in.ptr_down = 0; frames(1);
        CHECK(st.mx == n + 64 * 16);
        CHECK(folder_sum("sd") == was);
    }
    go(TAB_PLAY);
    n = (int)g->stats->frames;
    frames(5);
    CHECK((int)g->stats->frames == n + 5 && !g->stats->fatal);   /* and the game plays on */

    /* the stress test leaves the open game where it was */
    n = (int)g->stats->frames;
    go(TAB_STRESS);
    tap(740, 34);
    CHECK(st.testing == 1);
    for (i = 0; i < 20000 && st.testing && st.run[0].scene < 3; i++) frames(1);
    shot("7-stress-running");
    CHECK(wait_test(20000) && st.had_test);
    frames(1);
    shot("8-stress");
    for (i = 0; i < st.run[0].nscene; i++) CHECK(st.run[0].r[i].frames > 100);
    print_run(&st.run[0]);
    CHECK(st.game == g && (int)g->stats->frames <= n + 8);

    /* the before and after */
    if (find_game("Voxel X", 1) >= 0) {
        go(TAB_COMPARE);
        frames(30);
        CHECK(st.pair[0] && st.pair[1]);
        tap(660, 26 + 54 + 14 + STUDIO_BARS * 15 + 6 + 36);                                           /* both to the same place */
        CHECK(st.testing == 3 && wait_test(20000));
        press(SX_DOWN | SX_R, 60);
        frames(30);
        shot("9-both");
        CHECK(st.pair[0]->stats->polys > 50 && st.pair[1]->stats->polys > 50);
        tap(660, 26 + 54 + 14 + STUDIO_BARS * 15 + 6 + 10);
        CHECK(st.testing == 2);
        CHECK(wait_test(40000) && st.had_both);
        frames(1);
        shot("10-both-results");
        print_run(&st.run[0]);
        go(TAB_PLAY);
        CHECK(!st.pair[0] && !st.pair[1]);
    }
    frames(5);
    CHECK(!g->stats->fatal);
    n = (int)g->stats->frames;
    studio_quit(&st);
    CHECK(ow_text_clipped(&last) == 0 && studio_ran_off() == 0);
    if (ow_text_clipped(NULL)) printf("clipped: %s\n", last);
    printf("studio: %d games, Voxel X %s ran %d frames: %s\n", host.n, host.g[v].version, n, fails ? "FAILED" : "ok");
    return fails != 0;
}
