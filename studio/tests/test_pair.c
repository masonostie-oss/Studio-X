/* The PC version beside the DSi's, and the creatures, without a window:
 *   test_pair <folder of game libraries> [folder for pictures] [seconds of play a scene]
 * In every ready scene the DSi version is played by its buttons with the PC version following, and both must stay the same world.
 * SPDX-License-Identifier: MIT */
#include "host.h"
#define RX (8 + 292 + 8)                                 /* the Replays tab's right half */

/* walking, turning, jumping, digging, placing, changing hands: the same every time */
static void play(int n)
{
    static uint32_t r = 5;
    int i;
    for (i = 0; i < n; i++) {
        if (i % 40 == 0) r = r * 1103515245u + 12345u;
        in.keys = (r >> 16 & 3 ? SX_UP : SX_DOWN) | (r >> 18 & 3 ? 0 : SX_LEFT) | (r >> 20 & 3 ? 0 : SX_RIGHT) | (r >> 22 & 1 && i % 40 < 6 ? SX_A : 0)
                  | (r >> 23 & 1 ? SX_R : r >> 24 & 1 && i % 40 < 3 ? SX_L : 0);
        in.ptr_down = r >> 26 & 1; in.ptr_moved = 1;       /* the stylus turns the view */
        in.ptr_x = SCREEN_X + 100 + (i % 40) * 2; in.ptr_y = BOTTOM_Y + 60 + (int)(r >> 28);
        frames(1);
        wake();
    }
    memset(&in, 0, sizeof(in));
    frames(2);
}
static const char *trouble(void)
{
    static char b[96];
    const Pair *p = &st.twin;
    if (p->why[0]) return p->why;
    if (!p->differs) return "";
    snprintf(b, sizeof(b), "%s at %d", p->q.g->info->facts[p->what].name, p->since);
    return b;
}

/* every creature opens on both versions, in every pose, and gets a cost */
static void creatures(int print)
{
    static uint16_t was[SX_W * SX_H];
    const Zoo *z = &st.zoo;
    char name[40];
    int i, k;
    go(TAB_CREATURES);
    for (i = 0; i < 4000 && z->measured < (z->n ? z->n : 1) && !z->why[0]; i++) frames(1);
    CHECK(z->n > 5 && z->measured == z->n && !z->why[0]);
    if (print) for (i = 0; i < z->n; i++) printf("%-12s %d.%d tall  %3d polygons %3d corners, on an empty stage of %d\n", z->c[i].name, z->c[i].tall / 4096, z->c[i].tall % 4096 * 10 / 4096,
                                                 z->cost[i].polys, z->cost[i].verts, z->cost[i].empty);
    for (i = 0; i < z->n; i++) {
        CHECK(z->sel == i && z->cost[i].polys >= 3 && z->cost[i].verts >= z->cost[i].polys);   /* 3: a painted slime is one box */
        for (k = 0; z->c[i].pose[k]; k++) {
            st.zoo.pose = k;
            frames(12);
            CHECK(!z->why[0] && memcmp(was, z->g[0]->top, sizeof(was)));       /* a picture of its own */
            memcpy(was, z->g[0]->top, sizeof(was));
        }
        st.zoo.pose = 0;
        frames(12);
        snprintf(name, sizeof(name), "c-%02d", i);
        shot(name);
        in.dy = 1; frames(1); in.dy = 0;
    }
    if (studio_file(&host, st.which + PC_SIDE)) {
        st.zoo.pc = 1;
        for (i = 0; i < 4000 && !z->ready[1] && !z->why[0]; i++) frames(1);
        CHECK(z->ready[1]);
        for (st.zoo.sel = 0; st.zoo.sel < z->n; st.zoo.sel++) { st.zoo.pose = 0; frames(12); CHECK(!z->why[0]); if (st.zoo.sel == 1 || st.zoo.sel == 9) { snprintf(name, sizeof(name), "c-pc-%d", st.zoo.sel); shot(name); } }
        st.zoo.sel = 0;
    }
    go(TAB_PLAY);
    CHECK(!run[1] && !run[2]);
}

#define ROW2 (TOP_Y + SX_WIDE_H + 12)
int main(int argc, char **argv)
{
    int i, j, k, seconds = argc > 3 ? atoi(argv[3]) : 12;
    uint32_t t;
    char name[40];
    shots = argc > 2 && strcmp(argv[2], "-") ? realpath(argv[2], NULL) : NULL;
    if (argc < 2 || !setup(argv[1])) return 1;
    studio_init(&st, &host);
    for (i = 0; i < host.n; i++) if (studio_file(&host, i + PC_SIDE)) break;
    if (i == host.n) { printf("pair: no PC versions here: ok\n"); return 0; }
    CHECK(studio_open(&st, i));
    creatures(1);

    /* before a world is open it waits, and says so */
    go(TAB_PAIR);
    for (k = 0; k < 400 && st.twin.stage != 2; k++) frames(1);
    CHECK(st.twin.stage == 2);
    shot("p0-waiting");
    go(TAB_SCENES);
    CHECK(!run[PAIR_SLOT] && st.nsaved);
    for (k = 0; k < st.nsaved; k++) {
        int j;
        go(TAB_SCENES);
        tap(100, 26 + 26 + k * 20 + 8);
        CHECK(scene_go(&st, st.pick));
        for (j = 0; j < 20000 && st.placing; j++) frames(1);
        CHECK(st.home);
        go(TAB_PAIR);
        for (j = 0; j < 2000 && st.twin.stage != 3; j++) frames(1);
        CHECK(st.twin.stage == 3);
        t = micro();
        play(seconds * 60);
        t = micro() - t;
        printf("%-28s %d s together, %.1f ms a frame%s%s\n", st.saved_scene[k].name, st.twin.row - 1, t / 1000.0 / (seconds * 60), trouble()[0] ? ": " : "", trouble());
        CHECK(!trouble()[0] && st.twin.row > seconds - 3);
        snprintf(name, sizeof(name), "p1-scene-%d", k);
        shot(name);
        if (k == 1) {
            const Pair *p = &st.twin;
            uint16_t was[64];
            int r;
            /* flipped: the DSi's top screen in its place */
            tap(STUDIO_W - 8 - 288 + 40, ROW2);
            frames(2);
            CHECK(p->flip && px[(TOP_Y + 101) * STUDIO_W + PANEL_X + 3 + 201] == st.game->top[50 * SX_W + 100]);
            shot("p2-flipped");
            tap(STUDIO_W - 8 - 288 + 40, ROW2);
            in.picture = 1; frames(1); in.picture = 0;
            CHECK(strstr(st.saved, "PC and DSi") && fs_is_file(st.saved));
            /* its own menu opens on a click, and closes, and the world goes on the same */
            memcpy(was, p->q.g->wide + 200 * SX_WIDE_W + 100, sizeof(was));
            tap(STUDIO_W - 8 - 134 + 30, ROW2);
            frames(30);
            CHECK(memcmp(was, p->q.g->wide + 200 * SX_WIDE_W + 100, sizeof(was)));
            shot("p3-pc-menu");
            play(120);
            tap(STUDIO_W - 8 - 134 + 30, ROW2);
            frames(240);
            if (trouble()[0] || p->q.p.steps - p->given >= 8) {
                printf("after its menu: %s, given %d, done %d, steps %d\n", trouble(), p->given, (int)p->q.g->done(), p->q.p.steps);
                shot("p4-after");
            }
            CHECK(!trouble()[0] && p->given - (int)p->q.g->done() < 8 && p->q.p.steps - p->given < 8);
            /* a changed number goes across at the same step */
            if (st.nums.tables) {
                char key[KEY_LEN];
                for (r = 0; r < 2; r++) {              /* changed, then back again */
                    numbers_set(&st.nums, 0, 0, 0, r ? numbers_normal(&st.nums, 0, 0, 0) : numbers_get(&st.nums, 0, 0, 0) * 5 / 4);
                    numbers_key(&st.nums, 0, 0, 0, key);
                    tape_number(&st.tape, key, numbers_get(&st.nums, 0, 0, 0));
                    play(120);
                    frames(90);
                    if (trouble()[0]) printf("after a number: %s\n", trouble());
                    CHECK(!trouble()[0]);
                }
            }
        }
    }
    /* a replay recorded with both side by side; checked and watched on the DSi and the PC version */
    CHECK(st.tab == TAB_PAIR);
    in.replay = 1; frames(1); in.replay = 0;
    play(35 * 60);
    in.replay = 1; frames(1); in.replay = 0;
    CHECK(!trouble()[0]);
    go(TAB_REPLAYS);
    CHECK(st.nreplay == 1 && st.replay[0].r.seconds >= 34 && !st.check_pc);
    for (k = 0; k < 2; k++) {
        if (k) tap(RX + 110 + 50, 26 + 8 + 28 + 12);       /* the same version's PC side */
        CHECK(st.check_pc == k);
        tap(RX + 228 + 40, 26 + 8 + 28 + 12);
        for (j = 0; j < 20000 && st.checking == 1; j++) frames(1);
        printf("a replay of %d s, %s: %s\n", st.replay[0].r.seconds, st.replay[0].on, st.replay[0].line);
        CHECK(st.replay[0].state == CHECK_SAME);
    }
    shot("p5-replay-on-pc");
    tap(RX + 60, 26 + BODY_H - 34 + 12);
    for (j = 0; j < 4000 && !(st.watching == 2 && st.watch_step > 300); j++) frames(1);
    frames(200);
    CHECK(st.watching && st.watch[1].g && st.watch[1].g->wide);
    shot("p6-watch-both");
    go(TAB_PLAY);

    CHECK(!studio_ran_off());
    studio_quit(&st);
    if (fails) printf("%d FAILED\n", fails); else printf("pair: %s %s: ok\n", host.g[i].name, host.g[i].version);
    return !!fails;
}
