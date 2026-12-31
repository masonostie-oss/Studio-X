/* The Numbers tab, with real game libraries and no window: every number can go to both its ends while the game runs, what is
 * changed is felt, comes along, saves, loads, records and plays back; and nothing is different until something is changed.
 *   test_numbers host-folder [pictures]
 *   test_numbers host-folder list            every number there is, as text
 * SPDX-License-Identifier: MIT */
#include "host.h"

#define LIST_AT (TOP_Y + 66)                  /* as in app/tune.c */
#define FOOT_AT (TOP_Y + BODY_H - 40)
static void type(const char *t) { for (; *t; t++) { in.typed = *t; frames(1); } in.typed = 0; }
static void key(int *k) { *k = 1; frames(1); *k = 0; frames(1); }
static void hold(uint32_t keys, int n) { in.keys = keys; frames(n); in.keys = 0; }
static void all_normal(void) { numbers_reset(&st.nums); }
static int fact(const char *name)
{
    int32_t v[SX_FACTS];
    int i;
    memset(v, 0, sizeof(v));
    st.game->info->look(v);
    for (i = 0; st.game->info->facts[i].name; i++) if (!strcmp(st.game->info->facts[i].name, name)) return v[i];
    CHECK(!"no such fact");
    return 0;
}
static void at(const char *k, int *t, int *r, int *c) { int ok = numbers_find(&st.nums, k, t, r, c); if (!ok) printf("no %s\n", k); CHECK(ok); }
static int32_t now(const char *k) { int t, r, c; int32_t v = -1; at(k, &t, &r, &c); if (st.game->info->tables[t].get(r, c, &v)) CHECK(v == numbers_get(&st.nums, t, r, c)); return v; }
static void put(const char *k, int32_t v) { CHECK(numbers_set_key(&st.nums, k, v)); tape_number(&st.tape, k, v); st.nums_kept = 0; }

/* into a ready scene, in the practice world */
static void scene(int i)
{
    int k;
    go(TAB_SCENES);
    frames(1);
    tap(100, 26 + 26 + i * 20 + 8);
    CHECK(scene_go(&st, st.pick));
    for (k = 0; k < 6000 && st.placing; k++) frames(1);
    CHECK(st.home && st.tab == TAB_PLAY);
}
/* how high a jump goes, in 4096ths */
static int jump(void)
{
    int y, top = 0, i;
    frames(60);
    y = fact("Height");
    for (i = 0; i < 40; i++) { hold(i < 4 ? SX_A : 0, 1); if (fact("Height") - y > top) top = fact("Height") - y; }
    frames(60);
    return top;
}
static int check_with(const Replay *r, int v, const Numbers *mine)
{
    static Check k;
    const char *why;
    char b[128];
    int state, i;
    if (!open_slot(v, 1, &why)) return -1;
    check_start(&k, run[1], SD[1], r, mine);
    while (!k.state) check_work(&k, micro, 1000000);
    state = k.state;
    if (state != CHECK_SAME && !mine) for (i = 0; i < k.nd; i++) { differ_line(&k, i, b, sizeof(b)); printf("  %s\n", b); }
    check_free(&k);
    close_slot(1);
    return state;
}

static void list_all(void)
{
    int i, t, r, c;
    char b[200], k[KEY_LEN];
    for (i = 0; i < host.n; i++) {
        studio_init(&st, &host);
        if (!studio_open(&st, i)) continue;
        printf("%s %s: %d tables\n", host.g[i].name, host.g[i].version, st.nums.tables);
        for (t = 0; t < st.nums.tables; t++) for (r = 0; r < st.nums.t[t].rows; r++) for (c = 0; c < st.nums.cols[t]; c++) if (numbers_has(&st.nums, t, r, c)) {
            const SxColumn *q = numbers_cell(&st.nums, t, r, c);
            numbers_key(&st.nums, t, r, c, k);
            numbers_line(&st.nums, t, r, c, b, sizeof(b));
            printf("%-56s %6d  %d..%d  %s\n", k, (int)numbers_normal(&st.nums, t, r, c), (int)q->lowest, (int)q->highest, b);
        }
        studio_quit(&st);
    }
}

int main(int argc, char **argv)
{
    static Replay plain, tuned;
    static char seen[KEY_LEN];
    const char *last = "";
    char path[200], b[400];
    int v, old, i, t, r, c, n, high, cells = 0;
    int32_t was, full;
    uint32_t sd;
    if (argc < 2) return 1;
    if (argc > 2 && strcmp(argv[2], "list")) shots = realpath(argv[2], NULL);
    if (!setup(argv[1])) return 1;
    if (argc > 2 && !shots) { list_all(); return 0; }
    studio_init(&st, &host);
    for (v = 0; v < host.n; v++) {
        CHECK(studio_open(&st, v));
        go(TAB_NUMBERS);
        frames(3);
        if (st.nums.tables) break;
        CHECK(!st.nums.changed);
    }
    if (v == host.n) { studio_quit(&st); printf("numbers: no game here has a list: %s\n", fails ? "FAILED" : "ok"); return fails != 0; }
    for (old = 0; old < host.n && (strcmp(host.g[old].name, host.g[v].name) || old == v); old++) ;
    sd = folder_sum("sd");

    /* every name finds its own number, normal is inside its range, and the game has it */
    for (t = 0; t < st.nums.tables; t++) for (r = 0; r < st.nums.t[t].rows; r++) for (c = 0; c < st.nums.cols[t]; c++) {
        int t2, r2, c2;
        const SxColumn *q;
        if (!numbers_has(&st.nums, t, r, c)) continue;
        cells++;
        q = numbers_cell(&st.nums, t, r, c);
        was = numbers_normal(&st.nums, t, r, c);
        numbers_key(&st.nums, t, r, c, seen);
        CHECK(numbers_find(&st.nums, seen, &t2, &r2, &c2) && t2 == t && r2 == r && c2 == c);
        CHECK(was >= q->lowest && was <= q->highest);
        if (was < q->lowest || was > q->highest) printf("  %s is %d\n", seen, (int)was);
        numbers_text(q, was, b, sizeof(b));
        CHECK(numbers_parse(q, b, &was));
        numbers_text(q, was, path, sizeof(path));
        CHECK(!strcmp(path, b));                          /* typed as it shows, it stays */
    }
    CHECK(cells > 500);

    /* a plain stretch of play first, to compare with */
    scene(1);
    go(TAB_NUMBERS);
    frames(20);
    shot("n1-how-it-plays");
    n = jump();
    key(&in.replay);
    for (i = 0; i < 700; i++) { in.keys = (i % 200 < 150 ? SX_UP : SX_R) | (i % 60 < 3 ? SX_A : 0); frames(1); }
    in.keys = 0;
    key(&in.replay);
    CHECK(st.tape.r.seconds >= 10);
    plain = st.tape.r;
    CHECK(check_with(&plain, v, NULL) == CHECK_SAME);

    /* a slider, dragged with the mouse: felt at once */
    at("How it plays|PL_JUMP|value", &t, &r, &c);
    scene(1);
    go(TAB_NUMBERS);
    st.num_table = t;
    frames(1);
    for (i = 0; i < st.num_listed && st.num_list[i] != r; i++) ;
    CHECK(i < 15);
    in.ptr_x = PANEL_X + 10 + 206 + 60; in.ptr_y = TOP_Y + 48 + 18 * (i + 1) + 8;     /* under one heading */
    in.ptr_down = in.ptr_moved = 1;
    frames(2);
    in.ptr_x += 40;
    frames(3);
    in.ptr_down = in.ptr_moved = 0;
    frames(2);
    CHECK(st.nums.changed == 1 && now("How it plays|PL_JUMP|value") > 2200);
    high = jump();
    printf("a jump: %.2f blocks, and %.2f with the slider moved\n", n / 4096.0, high / 4096.0);
    CHECK(n > 4096 && n < 6000 && high > n * 3 / 2);
    shot("n2-jump-changed");

    /* typed, out of range, not a number, and back to normal with x */
    tap(PANEL_X + 10 + 206 + 150 + 30, in.ptr_y);
    CHECK(st.ask == ASK_NUMBER);
    shot("n3-typing");
    for (i = 0; i < 14; i++) key(&in.back);
    type("999");
    key(&in.enter);
    CHECK(!st.ask && now("How it plays|PL_JUMP|value") == 6000);
    tap(PANEL_X + 10 + 206 + 150 + 30, in.ptr_y);
    for (i = 0; i < 14; i++) key(&in.back);
    type("abc");
    key(&in.enter);
    CHECK(now("How it plays|PL_JUMP|value") == 6000);
    tap(PANEL_X + 10 + PANEL_W - 20 - 18, in.ptr_y);
    CHECK(now("How it plays|PL_JUMP|value") == 1720 && !st.nums.changed);
    CHECK(jump() == n);

    /* searching takes the keys away from the game */
    tap(PANEL_X + 10 + 40, TOP_Y + 34);
    CHECK(st.finding);
    i = fact("Where you are, south");
    in.keys = SX_UP; type("lava"); in.keys = 0;
    CHECK(st.num_listed == 1 && fact("Where you are, south") == i);
    key(&in.enter);
    CHECK(!st.finding);
    st.find[0] = 0;

    /* the tables: a creature, sorted by a column, a cell picked and changed */
    at("Creatures|Zombie|Health", &t, &r, &c);
    full = now("Creatures|Zombie|Health");                /* 20 half hearts, or 100 points from Voxel X 1.9.8; the player has as much */
    st.num_table = t;
    st.num_row = r; st.num_col = c;
    frames(2);
    shot("n4-creatures");
    tap(PANEL_X + 10 + PANEL_W - 20 - 136 + 10, FOOT_AT - 24);
    CHECK(now("Creatures|Zombie|Health") == full + 1);
    put("Creatures|Zombie|Health", 60);
    put("Creatures|Pig|Attacks", 1);
    put("Creatures|Pig|Hits for", full / 5);
    for (i = 0; i < st.nums.tables; i++) {
        st.num_table = i;
        st.num_scroll = st.num_sort = st.num_col = 0;
        st.num_row = i == 2 ? 14 : i == 3 ? 256 + 14 : 6;
        frames(2);
        if (i && !st.nums.t[i].group) {
            tap(PANEL_X + 10 + (i == 4 ? 112 : 172) + 20, LIST_AT - 12);
            CHECK(st.num_sort == 1 && st.num_down);
            for (c = 1; c < st.num_listed; c++) if (numbers_has(&st.nums, i, st.num_list[c], 0)) CHECK(numbers_get(&st.nums, i, st.num_list[c], 0) <= numbers_get(&st.nums, i, st.num_list[c - 1], 0));
            tap(PANEL_X + 10 + (i == 4 ? 112 : 172) + 20, LIST_AT - 12);
            CHECK(st.num_sort == 1 && !st.num_down);
        }
        snprintf(b, sizeof(b), "n5-table-%d", i);
        shot(b);
    }

    /* it goes along into another scene: the pigs there bite */
    put("Creatures|Cow|Attacks", 1); put("Creatures|Cow|Hits for", full / 5);
    put("Creatures|Sheep|Attacks", 1); put("Creatures|Sheep|Hits for", full / 5);
    scene(1);
    CHECK(now("Creatures|Zombie|Health") == 60);
    for (i = 0; i < 900 && fact("Health") >= full; i++) frames(1);   /* 2.0 stops when they win, and wakes you in full health */
    CHECK(fact("Health") < full);

    /* saved, all to normal, brought back; and dropped on the window with another version open */
    go(TAB_NUMBERS);
    n = st.nums.changed;
    CHECK(n == 7);
    tap(PANEL_X + 10 + 70, FOOT_AT + 10);
    CHECK(st.nums_kept);
    frames(2);
    shot("n6-saved");
    CHECK(fs_list("numbers", 0, 0, b, sizeof(b)));
    snprintf(path, sizeof(path), "numbers/%.150s", b);
    tap(PANEL_X + 10 + PANEL_W - 20 - 50, FOOT_AT + 10);
    CHECK(!st.nums.changed && now("Creatures|Zombie|Health") == full && now("Creatures|Pig|Attacks") == 0);
    tap(PANEL_X + 10 + 230, FOOT_AT + 10);
    CHECK(st.nums.changed == n && now("Creatures|Zombie|Health") == 60);
    if (shots) { snprintf(b, sizeof(b), "cp '%.80s' '%.90s/changes.txt'", path, shots); CHECK(!system(b)); }
    if (old < host.n) {
        CHECK(studio_open(&st, old));
        CHECK(!st.nums.changed || st.nums.tables);
        i = st.nums.changed;                              /* two versions with the same numbers keep the changes between them */
        CHECK(studio_open(&st, v) && st.nums.changed == i);
    } else CHECK(studio_open(&st, v) && st.nums.changed == n);       /* the same one again keeps them */
    in.dropped = path; frames(1); in.dropped = NULL;
    CHECK(st.tab == TAB_NUMBERS && st.nums.changed == n && now("Creatures|Zombie|Health") == 60);

    /* what they do to the stretch from before; and one recorded while they change plays back the same by itself */
    put("How it plays|PL_WALK|value", 1400);
    CHECK(check_with(&plain, v, &st.nums) == CHECK_CHANGED);
    CHECK(check_with(&plain, v, NULL) == CHECK_SAME);
    scene(1);
    go(TAB_NUMBERS);
    frames(60);
    key(&in.replay);
    for (i = 0; i < 2400; i++) {
        in.keys = (i % 200 < 150 ? SX_UP : SX_R) | (i % 60 < 3 ? SX_A : 0);
        if (i % 97 == 50) put("How it plays|PL_WALK|value", 600 + i % 1000);
        if (i % 300 == 200) put("How it plays|PL_JUMP|value", 1500 + i);
        if (i == 1000) put("How it plays|GRAVITY|value", 200);
        frames(1);
    }
    in.keys = 0;
    key(&in.replay);
    tuned = st.tape.r;
    CHECK(tuned.pieces >= 2 && tuned.seconds > 30);
    CHECK(check_with(&tuned, v, NULL) == CHECK_SAME);
    go(TAB_REPLAYS);
    frames(2);
    shot("n7-with-your-numbers");
    go(TAB_NUMBERS);

    /* a bug's zip holds them */
    CHECK(bug_save(&st, "with numbers"));
    snprintf(b, sizeof(b), "mkdir -p u; unzip -q -o '%s' -d u && grep -q 'Zombie, Health: %s' u/numbers.txt && grep -q Zombie u/what.txt", st.last_bug,
             full == 20 ? "30.0 hearts, was 10.0" : "60 points, was 100");
    CHECK(!system(b));

    /* both ends of everything, while the game runs with creatures round you */
    all_normal();
    scene(0);
    go(TAB_NUMBERS);
    for (n = 0; n < 2; n++) for (t = 0; t < st.nums.tables; t++) {
        for (r = 0; r < st.nums.t[t].rows; r++) for (c = 0; c < st.nums.cols[t]; c++) if (numbers_has(&st.nums, t, r, c)) {
            const SxColumn *q = numbers_cell(&st.nums, t, r, c);
            numbers_set(&st.nums, t, r, c, n ? q->highest : q->lowest);
            if (st.nums.t[t].group) { in.keys = r & 1 ? SX_UP | SX_A : SX_R; frames(20); }
        }
        in.keys = SX_UP | SX_R; frames(120); in.keys = 0;
        CHECK(!st.game->stats->fatal);
        if (st.game->stats->fatal) printf("  %s, table %d: %s\n", n ? "highest" : "lowest", t, st.game->stats->fatal);
    }
    shot("n8-everything-at-its-highest");
    all_normal();
    CHECK(!st.nums.changed && now("How it plays|GRAVITY|value") == 328);
    scene_home(&st);
    CHECK(now("How it plays|GRAVITY|value") == 328);
    frames(60);

    /* closing with changes not saved keeps them in a file */
    put("How it plays|GRAVITY|value", 100);
    for (i = n = 0; fs_list("numbers", 0, i, b, sizeof(b)); i++) n++;
    studio_quit(&st);
    for (i = 0; fs_list("numbers", 0, i, b, sizeof(b)); i++) ;
    CHECK(i == n + 1);
    CHECK(folder_sum("sd") == sd);
    CHECK(ow_text_clipped(&last) == 0 && studio_ran_off() == 0);
    if (ow_text_clipped(NULL)) printf("clipped: %s\n", last);
    printf("numbers: %s %s, %d numbers: %s\n", host.g[v].name, host.g[v].version, cells, fails ? "FAILED" : "ok");
    return fails != 0;
}
