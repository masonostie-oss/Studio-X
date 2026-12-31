/* Scenes, replays and the bug button, with real game libraries and no window.
 *   test_play host-folder [pictures]          checks, with every .so in the folder; leaves pictures of the screens there
 *   test_play host-folder replay R [version [changes.txt]]
 *                                             plays R again (a replay's folder or a bug's .zip) on that version, else on every
 *                                             one here, and says what comes out another way, with those numbers changed
 *                                             if there is a file of them ("-" for every version). Ends 0 if all the same
 *   test_play host-folder scenes [version]    opens every ready-made scene and says how it came out. Ends 0 if all are fine
 * SPDX-License-Identifier: MIT */
#include "host.h"

/* ---------------------------------------------------------------- as text, for a game's own thread */
static int play_replay(const char *from, const char *version, const char *changes)
{
    static Numbers mine;
    char which[32];
    int missing;
    static Replay r;
    static Check k;
    char dir[96] = REPLAY_DIR "/given", b[128];
    const char *why = "";
    int i, j, l, bad = 0, played = 0;
    fs_make(REPLAY_DIR);
    if (fs_is_dir(from)) { if (!fs_copy_tree(from, dir, 0xFFFFFFFFu)) dir[0] = 0; }
    else if (!bug_unpack(from, dir, sizeof(dir))) dir[0] = 0;
    if (!dir[0] || !replay_read(&r, dir)) { printf("there is no replay in %s\n", from); return 2; }
    printf("%s\n%s %s, %s, %d:%02d in %d part(s), compared with %s\n", r.name, r.game, r.version, r.date, r.seconds / 60, r.seconds % 60, r.pieces, r.base);
    if (r.note[0]) printf("note: %s\n", r.note);
    for (l = 0; l < host.n * 2; l++) {                    /* the DSi version, then the PC's */
        const char *pc = l & 1 ? " on PC" : "";
        i = l / 2;
        if (strcmp(host.g[i].name, r.game) || (version && strcmp(host.g[i].version, version))) continue;
        if ((l & 1) && !studio_file(&host, i + PC_SIDE)) continue;
        if (!open_slot(l & 1 ? i + PC_SIDE : i, 1, &why)) { printf("%s%s would not open: %s\n", host.g[i].version, pc, why); return 2; }
        if (changes) {                                    /* what a saved list of numbers does to it */
            const SxGame *g = open_slot(l & 1 ? i + PC_SIDE : i, 2, &why);
            if (!g || !numbers_open(&mine, g) || numbers_read(&mine, changes, &missing, which) < 0) { printf("%s can't take those numbers\n", host.g[i].version); return 2; }
            printf("\nwith %d changed numbers, %d not in this version", mine.changed, missing);
        }
        check_start(&k, run[1], SD[1], &r, changes ? &mine : NULL);
        while (!k.state) check_work(&k, micro, 1000000);
        check_line(&k, b, sizeof(b));
        printf("\n%s%s: %s\n", host.g[i].version, pc, b);
        if (k.state == CHECK_BROKE || k.state == CHECK_CANT) printf("  %s\n", k.q.why);
        for (j = 0; j < k.nd; j++) { differ_line(&k, j, b, sizeof(b)); printf("  %s\n", b); }
        bad |= k.state != CHECK_SAME;
        played++;
        check_free(&k);
        close_slot(1);
        numbers_close(&mine);
        close_slot(2);
    }
    if (!played) printf("no %s %s here\n", r.game, version ? version : "");
    return played ? bad : 2;
}
static int all_scenes(const char *version)
{
    int i, k, bad = 0;
    for (i = 0; i < host.n; i++) {
        if (version && strcmp(host.g[i].version, version)) continue;
        studio_init(&st, &host);
        if (!studio_open(&st, i)) return 2;
        if (!st.game->info->place) { studio_quit(&st); continue; }
        st.tab = TAB_SCENES;
        frames(1);
        tap(8 + 292 - 60, 36);
        while (st.placing) frames(1);
        for (k = 0; k < st.nsaved; k++) {
            printf("%s %s: %-28s %s\n", host.g[i].name, host.g[i].version, st.saved_scene[k].name, st.saved_scene[k].state == 1 ? "fine" : st.saved_scene[k].why);
            bad |= st.saved_scene[k].state != 1;
        }
        studio_quit(&st);
    }
    return bad;
}

/* ---------------------------------------------------------------- the checks */
static void type(const char *t) { for (; *t; t++) { in.typed = *t; frames(1); } in.typed = 0; }
static void key(int *k) { *k = 1; frames(1); *k = 0; frames(1); }
/* someone playing: walking, turning, jumping, digging, placing. No menus */
static uint32_t shuffle = 5;
static void play(int n)
{
    uint32_t r = shuffle;
    int i, hold = 0, k = 0;
    for (i = 0; i < n; i++) {
        if (hold-- <= 0) { r = r * 1103515245u + 12345u; hold = 20 + (int)(r >> 16) % 60; k = (int)(r >> 20) % 9; }
        in.keys = (k < 6 ? SX_UP : 0) | (k == 1 || k == 6 ? SX_L : 0) | ((k == 2 || k == 7) && i % 30 < 2 ? SX_R : 0) | (k == 3 && i % 20 < 3 ? SX_A : 0);
        in.ptr_down = in.ptr_moved = k > 4;
        in.ptr_x = SCREEN_X + 40 + (hold * 3) % 180;
        in.ptr_y = BOTTOM_Y + 100 + (int)(r >> 25 & 31) % 29;   /* never on Save and Quit, just below (2.0) */
        frames(1);
        wake();
    }
    shuffle = r;
    in.keys = 0;
    in.ptr_down = in.ptr_moved = 0;
    frames(2);
}
static uint32_t still(void) { return 0; }
/* the tape saves the game and goes on from the save every half minute: the player must never notice. The same play with it on
 * and off ends the same */
static void test_unnoticed(int v, int scene)
{
    static FactRow end[2];
    int i, k;
    for (k = 0; k < 2; k++) {
        CHECK(studio_open(&st, v));
        go(TAB_SCENES);
        frames(1);
        tap(100, 26 + 26 + scene * 20 + 8);
        CHECK(scene_go(&st, st.pick));
        for (i = 0; i < 3000 && st.placing; i++) frames(1);
        CHECK(st.home != NULL);
        st.tape.us = still;                               /* a slow machine's saves would stretch the half minute */
        st.tape.gap = 30;                                 /* PIECE_GAP */
        if (k) st.tape.wait = 1 << 30;
        shuffle = 77;
        play(2400);
        CHECK(st.tape.on == !k && (k || st.tape.kept == 1));
        memset(end[k], 0, sizeof(end[k]));
        st.game->info->look(end[k]);
    }
    /* creatures may move in another order after a save, as in any game reopened */
    for (i = 0; i < SX_FACTS && st.game->info->facts[i].name; i++) if (st.game->info->facts[i].kind == SX_SAME) end[0][i] = end[1][i];
    for (i = 0; i < SX_FACTS; i++) if (end[0][i] != end[1][i]) printf("  scene %d, %s: %d with the tape, %d without\n", scene, st.game->info->facts[i].name, end[0][i], end[1][i]);
    CHECK(!memcmp(end[0], end[1], sizeof(end[0])));
}
/* until the check is over */
static int check_row(void)
{
    int i;
    for (i = 0; i < 6000 && st.checking == 1; i++) frames(1);
    return st.nreplay ? st.replay[st.replay_sel].state : -1;
}
#define RX (8 + 292 + 8 + 10)                 /* the right side of the Scenes and Replays tabs */
#define RW (STUDIO_W - (8 + 292 + 8) - 8 - 20)
static void press_check(void) { tap(RX + 228 + 40, st.replay[st.replay_sel].r.note[0] ? 26 + 8 + 28 + 16 + 12 : 26 + 8 + 28 + 12); CHECK(st.checking); }

/* a recorded fact changed by hand: the check must name it, to the second */
static void spoil(const char *dir, int row)
{
    char path[200], line[300], all[40000] = "";
    FILE *f;
    int i;
    snprintf(path, sizeof(path), "%.150s/00/facts.txt", dir);
    CHECK((f = fopen(path, "rb")) != NULL);
    for (i = -1; f && fgets(line, sizeof(line), f); i++) {
        if (i >= row) { char *c = strchr(strchr(strchr(line, ' ') + 1, ' ') + 1, ' '); c[1] = c[1] == '9' ? '8' : '9'; }     /* the fourth: health in Voxel X */
        strcat(all, line);
    }
    if (f) fclose(f);
    CHECK((f = fopen(path, "wb")) != NULL);
    if (f) { fputs(all, f); fclose(f); }
}

static void test_files(void)
{
    static uint8_t big[100000];
    char name[64];
    Zip z;
    FILE *f;
    int i;
    for (i = 0; i < 100000; i++) big[i] = (uint8_t)(i * 7);
    CHECK(fs_scratch("fa") && fs_make("fa/in") && fs_scratch("fa") && !fs_is_dir("fa/in"));      /* made, then emptied */
    CHECK(fs_make("other") && !fs_scratch("other"));      /* somebody's folder is left alone */
    CHECK(!symlink("../other", "fa/link"));
    CHECK((f = fopen("other/keep", "wb")) != NULL); if (f) { fputs("x", f); fclose(f); }
    fs_make("fa/a"); fs_make("fa/a/b");
    CHECK((f = fopen("fa/a/b/big", "wb")) != NULL); if (f) { fwrite(big, 1, sizeof(big), f); fclose(f); }
    CHECK(zip_start(&z, "t.zip"));
    zip_file(&z, "hello.txt", "hi", 2);
    zip_file(&z, "empty", "", 0);
    zip_tree(&z, "tree", "fa/a");
    zip_file(&z, "tree/../../out", "no", 2);
    CHECK(zip_end(&z));
    CHECK(fs_make("got") && zip_take("t.zip", "tree/", "got") == -1);            /* never out of its folder */
    CHECK(zip_start(&z, "t.zip")); zip_tree(&z, "tree", "fa/a"); zip_file(&z, "x", "1", 1); CHECK(zip_end(&z));
    CHECK(!system("unzip -tq t.zip > /dev/null"));
    fs_empty("got");
    CHECK(zip_take("t.zip", "tree/", "got") == 1 && !system("cmp got/b/big fa/a/b/big"));
    CHECK(!system("printf X | dd of=t.zip bs=1 seek=5000 conv=notrunc 2> /dev/null") && zip_take("t.zip", "tree/", "got") == -1);
    CHECK(zip_take("other/keep", "tree/", "got") == -1);
    CHECK(fs_copy_tree("fa/a", "copy", 100000) && !fs_copy_tree("fa/a", "copy2", 99999));
    fs_drop_scratch("other");
    CHECK(fs_is_file("other/keep"));
    fs_drop_scratch("fa");
    CHECK(!fs_is_dir("fa/a") && fs_is_file("other/keep"));         /* and nothing is deleted through a link */
    CHECK(fs_list("copy", 1, 0, name, sizeof(name)) && !strcmp(name, "b") && !fs_list("copy", 1, 1, name, sizeof(name)));
}

int main(int argc, char **argv)
{
    const char *last = "";
    char given[1024], b[128], dir[96];
    int v, i, k, n;
    uint32_t was;
    if (argc < 2) return 1;
    if (argc > 3 && !strcmp(argv[2], "replay")) {
        char *whole = realpath(argv[3], NULL);
        if (!whole) { printf("no %s\n", argv[3]); return 2; }
        last = argc > 5 ? realpath(argv[5], NULL) : NULL;
        if (argc > 5 && !last) { printf("no %s\n", argv[5]); return 2; }
        return setup(argv[1]) ? play_replay(whole, argc > 4 && strcmp(argv[4], "-") ? argv[4] : NULL, last) : 2;
    }
    if (argc > 2 && !strcmp(argv[2], "scenes")) return setup(argv[1]) ? all_scenes(argc > 3 ? argv[3] : NULL) : 2;
    shots = argc > 2 ? realpath(argv[2], NULL) : NULL;
    if (!setup(argv[1])) return 1;
    test_files();
    studio_init(&st, &host);

    /* every game: the tabs hold up, and what can be replayed comes out the same again */
    for (i = 0; i < host.n; i++) {
        if (i && !strcmp(host.g[i].name, host.g[i - 1].name)) continue;
        CHECK(studio_open(&st, i));
        go(TAB_SCENES); go(TAB_REPLAYS); go(TAB_PLAY);
        if (!tape_can(st.game) || st.game->info->choices) continue;
        frames(60);
        key(&in.replay);
        play(900);
        key(&in.replay);
        CHECK(st.tape.r.seconds >= 14);
        go(TAB_REPLAYS);
        CHECK(st.nreplay == 1);
        press_check();
        CHECK(check_row() == CHECK_SAME);
        frames(1);
        if (check_row() != CHECK_SAME) for (k = 0; k < st.check.nd; k++) { differ_line(&st.check, k, b, sizeof(b)); printf("  %s\n", b); }
        go(TAB_PLAY);
    }
    v = find_game("Voxel X", 0);
    if (v < 0) { studio_quit(&st); printf("play: no Voxel X here: %s\n", fails ? "FAILED" : "ok"); return fails != 0; }
    for (i = 0; i < 6; i += 5) test_unnoticed(v, i);
    CHECK(studio_open(&st, v));
    was = folder_sum("sd");

    /* scenes: all of them right, the picks change, one is saved, found again and deleted */
    go(TAB_SCENES);
    frames(1);
    shot("s1-scenes");
    CHECK(st.nsaved >= 5);
    tap(8 + 292 - 60, 36);
    CHECK(st.placing == 2);
    for (i = 0; i < 6000 && st.placing; i++) { frames(1); if (st.place_i == 3) shot("s2-scenes-checking"); }
    for (i = 0; i < st.nsaved; i++) { CHECK(st.saved_scene[i].state == 1); if (st.saved_scene[i].state != 1) printf("  %s: %s\n", st.saved_scene[i].name, st.saved_scene[i].why); }
    tap(RX + 330 + 10, 26 + 28 + 10);
    CHECK(st.pick[0] == 1);
    tap(RX + 158 + 40, 26 + 28 + 24 * 7 + 8 + 10);
    CHECK(st.ask == ASK_SCENE);
    n = st.nsaved;
    type("My wood");
    shot("s3-scene-name");
    key(&in.enter);
    CHECK(!st.ask && st.nsaved == n + 1 && !strcmp(st.saved_scene[n].name, "My wood"));
    scenes_forget(&st);
    frames(1);
    CHECK(st.nsaved == n + 1 && !strcmp(st.saved_scene[n].pick[0], st.game->info->choices()[0].option[1]));
    tap(100, 26 + 26 + n * 20 + 8);
    CHECK(st.scene_sel == n);
    tap(RX + 286 + 30, 26 + 28 + 24 * 7 + 8 + 10);
    CHECK(st.nsaved == n);

    /* go there, and play with a replay running, over a cut */
    tap(100, 26 + 26 + 8);
    tap(RX + 60, 26 + 28 + 24 * 7 + 8 + 10);
    CHECK(st.placing == 1);
    for (i = 0; i < 3000 && st.placing; i++) frames(1);
    CHECK(st.tab == TAB_PLAY && st.home && st.game == run[3] && st.game != st.home);
    frames(40);
    shot("s4-scene");
    CHECK(st.tape.on);
    n = shots ? 2400 : 2100;
    key(&in.replay);
    play(n / 2);
    CHECK(st.tape.recording);
    shot("r1-recording");
    play(n / 2);
    key(&in.replay);
    CHECK(!st.tape.recording && st.tape.r.pieces >= 2 && st.tape.r.seconds >= n / 60 - 4);
    go(TAB_REPLAYS);
    frames(1);
    CHECK(st.nreplay == 1);
    press_check();
    CHECK(check_row() == CHECK_SAME);
    frames(1);
    if (st.replay[0].state != CHECK_SAME) for (k = 0; k < st.check.nd; k++) { differ_line(&st.check, k, b, sizeof(b)); printf("  %s\n", b); }
    shot("r2-same");
    tap(RX + RW - 35, 26 + 8 + 4);
    CHECK(st.ask == ASK_RENAME);
    for (i = 0; i < 40; i++) key(&in.back);
    type("Storm walk");
    key(&in.enter);
    CHECK(!strcmp(st.replay[0].r.name, "Storm walk"));

    /* a difference is found, to the second, watched, and taken over as the new right answer */
    strcpy(dir, st.replay[0].r.dir);
    spoil(dir, 7);
    press_check();
    CHECK(check_row() == CHECK_CHANGED && st.check.nd == 1 && st.check.first_piece == 0 && st.check.first_second == 7);
    frames(1);
    shot("r3-changed");
    tap(RX + 158 + 60, 26 + BODY_H - 34 + 12);
    CHECK(st.replay[0].state == CHECK_SAME);
    press_check();
    CHECK(check_row() == CHECK_SAME);

    /* the other versions here */
    for (i = 0; i < host.n; i++) if (i != v && !strcmp(host.g[i].name, "Voxel X")) {
        go(TAB_REPLAYS);
        st.check_on = i;
        press_check();
        CHECK(check_row() > CHECK_GOING);
        printf("recorded in %s, on %s: %s\n", host.g[v].version, host.g[i].version, st.replay[st.replay_sel].line);
        frames(1);
        snprintf(b, sizeof(b), "r4-on-%s", host.g[i].version);
        shot(b);
        if (check_row() == CHECK_CANT) { CHECK(i > v && st.check.q.why[0]); continue; }       /* an older version that can't open the newer world, and says so */
        tap(RX + 70, 26 + BODY_H - 34 + 12);
        CHECK(st.watching);
        for (k = 0; k < 3000 && st.watching == 1; k++) frames(1);
        frames(200);
        CHECK(st.watching == 2 && st.watch_step > 40);
        snprintf(b, sizeof(b), "r5-watch-%s", host.g[i].version);
        shot(b);
        go(TAB_PLAY);
        CHECK(!st.watching && !run[1] && !run[2]);
    }
    st.check_on = v;

    /* another world while one is being recorded: the replay ends with what it has, and is a good one */
    go(TAB_PLAY);
    frames(60);
    key(&in.replay);
    play(500);                                           /* a death in it takes a second and a half off the replay (2.0) */
    CHECK(st.tape.recording);
    for (i = 0; ; i++) { SxInput q; memset(&q, 0, sizeof(q)); if (st.game->info->place(st.place_pick, i, &q) <= 0) break; st.game->step(&q); }
    frames(60);
    CHECK(!st.tape.recording && !st.tape.want && st.tape.r.pieces == 1 && st.tape.r.seconds >= 5);
    go(TAB_REPLAYS);
    CHECK(st.nreplay == 2);
    for (i = 0; i < st.nreplay && strcmp(st.replay[i].r.dir, st.tape.r.dir); i++) ;
    CHECK(i < st.nreplay);
    st.replay_sel = i;
    press_check();
    CHECK(check_row() == CHECK_SAME);
    fs_remove_tree(st.tape.r.dir);
    st.replay_listed = 0;
    go(TAB_PLAY);

    /* the bug button: the game holds still while you type, and the zip has it all and plays again */
    go(TAB_PLAY);
    play(4600);
    n = (int)st.game->stats->frames;
    key(&in.bug);
    CHECK(st.ask == ASK_BUG);
    type("The sheep went through the fence when I hit it, and it does it every time");
    shot("b1-asking");
    CHECK((int)st.game->stats->frames <= n + 1);
    in.enter = 1; in.keys = SX_START; frames(1); in.enter = 0;
    CHECK(!st.ask && st.last_bug[0] && fs_is_file(st.last_bug));
    CHECK(st.keys_off); frames(3); CHECK(st.keys_off); in.keys = 0; frames(1); CHECK(!st.keys_off);
    shot("b2-saved");
    snprintf(b, sizeof(b), "unzip -tq '%s' > /dev/null", st.last_bug);
    CHECK(!system(b));
    snprintf(given, sizeof(given), "mkdir -p u; unzip -q -o '%s' -d u", st.last_bug);
    CHECK(!system(given) && fs_is_file("u/picture.png") && fs_is_file("u/what.txt") && fs_is_dir("u/world") && fs_is_file("u/replay/00/moves.orp"));
    if (shots) { CHECK(!system("cat u/what.txt")); snprintf(given, sizeof(given), "cp '%s' '%s/bug.zip'", st.last_bug, shots); CHECK(!system(given)); }
    play(120);
    CHECK(st.tape.on && !st.game->stats->fatal);          /* and the game plays on */
    in.dropped = st.last_bug; frames(1); in.dropped = NULL;
    CHECK(st.tab == TAB_REPLAYS && st.nreplay == 2 && strstr(st.replay[st.replay_sel].r.note, "the fence"));
    CHECK(st.replay[st.replay_sel].r.seconds >= 60);
    press_check();
    CHECK(check_row() == CHECK_SAME);
    frames(1);
    if (st.replay[st.replay_sel].state != CHECK_SAME) for (k = 0; k < st.check.nd; k++) { differ_line(&st.check, k, b, sizeof(b)); printf("  %s\n", b); }
    shot("b3-again");
    in.dropped = "u/what.txt"; frames(1); in.dropped = NULL;
    CHECK(st.tab == TAB_WORLDS);                          /* not a replay: as before */
    go(TAB_REPLAYS);

    /* deleting asks twice; a damaged one says so */
    i = st.replay_sel;
    strcpy(dir, st.replay[i].r.dir);
    snprintf(given, sizeof(given), "printf X | dd of='%s/00/moves.orp' bs=1 seek=100 conv=notrunc 2> /dev/null", dir);
    CHECK(!system(given));
    press_check();
    k = check_row();
    CHECK(k == CHECK_CANT);
    if (k != CHECK_CANT) printf("state %d %s dir %s\n", k, st.check.q.why, dir);
    tap(RX + RW - 40, 26 + BODY_H - 34 + 12);
    CHECK(st.nreplay == 2 && fs_is_dir(dir));
    tap(RX + RW - 40, 26 + BODY_H - 34 + 12);
    CHECK(st.nreplay == 1 && !fs_is_dir(dir));

    /* back to the player's own game, which none of this touched */
    go(TAB_PLAY);
    frames(3);
    tap(PANEL_X + 10 + 301 + 40, TOP_Y + BODY_H - 148 + 24 + 10);
    CHECK(!st.home && st.game == run[0] && !run[3]);
    CHECK(folder_sum("sd") == was);
    frames(10);
    CHECK(!st.game->stats->fatal);
    studio_quit(&st);
    CHECK(!fs_is_dir(TAPE_DIR));
    CHECK(ow_text_clipped(&last) == 0 && studio_ran_off() == 0);
    if (ow_text_clipped(NULL)) printf("clipped: %s\n", last);
    printf("play: Voxel X %s: %s\n", host.g[v].version, fails ? "FAILED" : "ok");
    return fails != 0;
}
