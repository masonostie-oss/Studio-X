/* Studio-X.exe: the window, the keyboard and mouse, sound out, and opening the games in the "games" folder. The screens
 * are in the other files here. SPDX-License-Identifier: MIT */
#include "plat/ow_win.h"
#include "plat/ow_win_audio.h"
#include "studio.h"
#include <GL/gl.h>
#include <direct.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Game code writes to the DSi's registers at their real address, 0x04000000. The exe is linked to sit at 0x03C00000 and
 * never anywhere else (see the Makefile), so this block, over 5 MB of its own memory, always covers that address */
static uint8_t around_registers[6 * 1024 * 1024];
#define REGISTERS ((uint8_t *)0x04000000)

static StudioHost host;
static OwWin win;
static Studio st;
static uint16_t px[STUDIO_W * STUDIO_H];
static uint8_t rgba[512 * 1024 * 4];
static OwCanvas cv = { px, STUDIO_W, STUDIO_H };
static LARGE_INTEGER freq;

/* ---------------------------------------------------------------- opening games
 * Slot 0 is the preview, on the sd folder. 1 and 2 are copies with their own empty cards, for the tests, and 3 is the
 * practice world a scene opens in: a library file can only be loaded once, so they load a copy of it, from their own folder */
static const char *const CARD[SLOTS] = { "sd/", "sxtmp1/", "sxtmp2/", "sxtmp3/", "sxtmp4/" };        /* at most 7 letters */
static const char *const TMP[SLOTS] = { "", "sxtmp1", "sxtmp2", "sxtmp3", "sxtmp4" };
static HMODULE lib[SLOTS];
static const SxGame *run[SLOTS];

static void close_slot(int slot)
{
    if (run[slot]) {
        if (!slot) {                              /* shuts the lid for a moment, which is when a game saves */
            SxInput in = { SX_LID, 0, 0 };
            int i;
            for (i = 0; i < 3 && !run[0]->stats->fatal; i++) run[0]->step(&in);
        }
        run[slot]->stop();
    }
    run[slot] = NULL;
    if (lib[slot]) FreeLibrary(lib[slot]);
    lib[slot] = NULL;
}

static void drop_cards(void)
{
    int i;
    for (i = 1; i < SLOTS; i++) fs_drop_scratch(TMP[i]);
}

/* loading the library again is a clean start: nothing is left of the last run */
static const SxGame *open_slot(int i, int slot, const char **why)
{
    static char text[96], copy[32];
    const char *file = studio_file(&host, i);
    SxGameFn fn = NULL;
    const SxGame *g = NULL;
    close_slot(slot);
    *why = text;
    i %= PC_SIDE;
    if (!file) { snprintf(text, sizeof(text), "The PC version of %.24s %.12s isn't here.", host.g[i].name, host.g[i].version); return NULL; }
    if (slot) {
        snprintf(copy, sizeof(copy), "%s\\game.dll", TMP[slot]);
        if (!fs_scratch(TMP[slot]) || !CopyFileA(file, copy, FALSE)) { snprintf(text, sizeof(text), "Could not write to the folder Studio-X is in."); return NULL; }
        file = copy;
    }
    lib[slot] = LoadLibraryA(file);
    if (lib[slot]) *(FARPROC *)&fn = GetProcAddress(lib[slot], "sx_game");
    if (fn) g = fn();
    if (!g || g->abi != SX_ABI || !g->start(CARD[slot], slot ? 1 : 0, REGISTERS)) {
        snprintf(text, sizeof(text), "%.24s %.12s could not be started.", host.g[i].name, host.g[i].version);
        close_slot(slot);
        return NULL;
    }
    return run[slot] = g;
}

static void find_games(void)
{
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA("games\\*.dll", &f);
    char path[260];
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        HMODULE l;
        SxGameFn fn = NULL;
        snprintf(path, sizeof(path), "games\\%.200s", f.cFileName);
        if (studio_is_pc(path) || !(l = LoadLibraryA(path))) continue;
        *(FARPROC *)&fn = GetProcAddress(l, "sx_game");
        if (fn && fn()->abi == SX_ABI) studio_add(&host, path, fn()->info);
        FreeLibrary(l);
    } while (FindNextFileA(h, &f));
    FindClose(h);
}
static uint32_t micro(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return (uint32_t)((uint64_t)t.QuadPart * 1000000u / (uint64_t)freq.QuadPart);
}
static void stamp(char *out, int n)
{
    SYSTEMTIME t;
    GetLocalTime(&t);
    snprintf(out, (size_t)n, "%04d-%02d-%02d %02d.%02d.%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
}

/* the folder it is in, with it picked */
static void show_file(const char *path)
{
    char full[MAX_PATH], cmd[MAX_PATH + 16];
    if (!GetFullPathNameA(path, sizeof(full), full, NULL) || strchr(full, '"')) return;
    snprintf(cmd, sizeof(cmd), "/select,\"%s\"", full);
    ShellExecuteA(NULL, "open", "explorer.exe", cmd, NULL, SW_SHOWNORMAL);
}

static void sound(void *user, int16_t *out, int n) { (void)user; studio_sound(&st, out, n); }

static void read_input(StudioInput *in, int scale_ok, float scale, int left, int topy)
{
    static const struct { int vk; uint32_t k; } MAP[] = {
        { VK_UP, SX_UP }, { VK_DOWN, SX_DOWN }, { VK_LEFT, SX_LEFT }, { VK_RIGHT, SX_RIGHT },
        { 'W', SX_UP }, { 'S', SX_DOWN }, { 'A', SX_LEFT }, { 'D', SX_RIGHT },
        { VK_SPACE, SX_A }, { VK_SHIFT, SX_B }, { 'R', SX_X }, { 'F', SX_Y }, { 'Q', SX_L }, { 'E', SX_R },
        { VK_RETURN, SX_START }, { VK_TAB, SX_SELECT } };
    static int back;
    unsigned i;
    memset(in, 0, sizeof(*in));
    for (i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) if (win.held[MAP[i].vk]) in->keys |= MAP[i].k;
    in->dx = win.pressed[VK_RIGHT] - win.pressed[VK_LEFT];
    in->dy = win.pressed[VK_DOWN] - win.pressed[VK_UP];
    in->restart = win.pressed[VK_F5];
    in->pause = win.pressed[VK_F6];
    in->replay = win.pressed[VK_F7];
    in->bug = win.pressed[VK_F8];
    in->clip = win.pressed[VK_F9];
    in->picture = win.pressed[VK_F12];
    in->typed = win.typed;
    in->enter = win.pressed[VK_RETURN];
    back = win.held[VK_BACK] ? back + 1 : 0;      /* held down, it goes on */
    in->back = back == 1 || (back > 25 && back % 3 == 0);
    in->esc = win.pressed[VK_ESCAPE];
    in->dropped = win.dropped;
    in->wheel = win.wheel;
    in->ptr_down = win.mouse_down || win.mouse_click;
    in->ptr_moved = win.mouse_moved;
    in->ptr_x = scale_ok ? (int)((win.mouse_x - left) / scale) : -1;
    in->ptr_y = scale_ok ? (int)((win.mouse_y - topy) / scale) : -1;
}

/* the canvas at a whole number of screen pixels each, so every pixel looks the same; smaller only if it must be */
static void place(float *scale, int *left, int *topy)
{
    float s = (float)win.w / STUDIO_W, t = (float)win.h / STUDIO_H;
    if (t < s) s = t;
    if (s >= 1) s = (float)(int)s;
    *scale = s;
    *left = (int)((win.w - STUDIO_W * s) / 2);
    *topy = (int)((win.h - STUDIO_H * s) / 2);
}

static void show(float scale, int left, int topy)
{
    int x, y, f = scale >= 1 ? GL_NEAREST : GL_LINEAR;
    float x0 = (float)left, y0 = (float)topy, x1 = x0 + STUDIO_W * scale, y1 = y0 + STUDIO_H * scale;
    for (y = 0; y < STUDIO_H; y++) {
        uint8_t *q = rgba + y * 1024 * 4;
        const uint16_t *p = px + y * STUDIO_W;
        for (x = 0; x < STUDIO_W; x++, q += 4) {
            q[0] = (uint8_t)((p[x] & 31) * 255 / 31);
            q[1] = (uint8_t)((p[x] >> 5 & 31) * 255 / 31);
            q[2] = (uint8_t)((p[x] >> 10 & 31) * 255 / 31);
            q[3] = 255;
        }
    }
    glViewport(0, 0, win.w, win.h);
    glClearColor(0.05f, 0.08f, 0.11f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, win.w, win.h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glEnable(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1024, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(x0, y0);
    glTexCoord2f(STUDIO_W / 1024.0f, 0); glVertex2f(x1, y0);
    glTexCoord2f(STUDIO_W / 1024.0f, STUDIO_H / 512.0f); glVertex2f(x1, y1);
    glTexCoord2f(0, STUDIO_H / 512.0f); glVertex2f(x0, y1);
    glEnd();
    ow_win_swap(&win);
}

/* what the window really shows, as a .bmp */
static int save_window(const char *path)
{
    static uint8_t row[4096 * 3 + 4];
    uint8_t h[54] = { 'B', 'M' };
    int y, line = (win.w * 3 + 3) & ~3, size = line * win.h;
    FILE *f = win.w <= 4096 ? fopen(path, "wb") : NULL;
    if (!f) return 0;
    *(int32_t *)(void *)(h + 10) = 54; h[14] = 40; h[26] = 1; h[28] = 24;
    memcpy(h + 18, &win.w, 4); memcpy(h + 22, &win.h, 4); memcpy(h + 34, &size, 4);
    fwrite(h, 1, 54, f);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_FRONT);
    for (y = 0; y < win.h; y++) {
        int x;
        glReadPixels(0, y, win.w, 1, GL_RGB, GL_UNSIGNED_BYTE, row);
        for (x = 0; x < win.w; x++) { uint8_t t = row[x * 3]; row[x * 3] = row[x * 3 + 2]; row[x * 3 + 2] = t; }
        fwrite(row, 1, (size_t)line, f);
    }
    return fclose(f) == 0;
}

/* the window shows the canvas, pixel for pixel */
static int window_right(float scale, int left, int topy)
{
    int x, y, bad = 0;
    for (y = 4; y < STUDIO_H; y += 9) for (x = 4; x < STUDIO_W; x += 9) {
        uint8_t p[4];
        uint16_t v = px[y * STUDIO_W + x];
        glReadPixels(left + (int)(x * scale), win.h - 1 - topy - (int)(y * scale), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, p);
        bad += abs(p[0] - (v & 31) * 255 / 31) > 8 || abs(p[1] - (v >> 5 & 31) * 255 / 31) > 8 || abs(p[2] - (v >> 10 & 31) * 255 / 31) > 8;
    }
    return !bad;
}

/* Studio-X.exe --check: opens every game twice, tries each tab with it, runs a stress test and makes a picture and a
 * clip, saves check.bmp and ends; 0 = all well. GitHub runs this on a real Windows after every build */
static int self_check(void)
{
    StudioInput in;
    float scale;
    int i, k, left, topy, round;
    memset(&in, 0, sizeof(in));
    in.ptr_x = in.ptr_y = -1;
#define RUN(n) for (i = 0; i < (n); i++) { ow_win_pump(&win); studio_frame(&st, &in, &cv); ow_win_audio_pump(); }
    if (!host.n) return 2;
    RUN(host.n + 2)                               /* the picker's pictures */
    for (k = 0; k < host.n; k++) {
        for (round = 0; round < 2; round++) {
            if (!studio_open(&st, k)) return 2;
            st.tab = TAB_PLAY;
            RUN(60)
        }
        if (st.game->stats->fatal || st.game->stats->frames != 61) return 3;
        in.picture = in.clip = 1; RUN(1) in.picture = in.clip = 0;
        if (!st.clip) return 6;
        RUN(30)
        in.clip = 1; RUN(1) in.clip = 0;
        if (GetFileAttributesA(st.saved) == INVALID_FILE_ATTRIBUTES) return 6;
        for (round = TAB_PLAY + 1; round < TAB_COUNT; round++) { st.tab = round; RUN(3) }
        compare_leave(&st);
    }
    {                                             /* one whole stress test, on a copy, with a game open beside it */
        const char *why;
        const SxGame *g = open_slot(0, 1, &why);
        if (!g) return 7;
        run_start(&st.run[0], g);
        while (!st.run[0].done) run_frame(&st.run[0]);
        if (st.run[0].failed || !st.run[0].r[0].frames) return 8;
        close_slot(1);
    }
    for (k = 0; k < host.n; k++) {                /* a scene, half a minute recorded in it, a bug from it, and both played again */
        static Check c;
        static Replay r;
        char dir[96];
        if (k && !strcmp(host.g[k].name, host.g[k - 1].name)) continue;
        if (!studio_open(&st, k)) return 10;
        st.tab = TAB_SCENES;
        RUN(2)
        if (st.game->info->place) {
            if (!scene_go(&st, st.pick)) return 10;
            for (i = 0; i < 6000 && st.placing; i++) studio_frame(&st, &in, &cv);
            if (!st.home || st.tab != TAB_PLAY) return 11;
        }
        st.tab = TAB_PLAY;
        if (st.nums.tables) {                     /* every number once to its most and back, some kept, saved, and brought back */
            int t, r, q, n, missing;
            char file[128], path[160], which[32];
            st.tab = TAB_NUMBERS;
            for (t = 0; t < st.nums.tables; t++) for (r = 0; r < st.nums.t[t].rows; r++) for (q = 0; q < st.nums.cols[t]; q++)
                if (numbers_has(&st.nums, t, r, q)) numbers_set(&st.nums, t, r, q, numbers_cell(&st.nums, t, r, q)->highest);
            RUN(30)
            if (st.nums.changed < 100 || st.game->stats->fatal) return 16;
            numbers_reset(&st.nums);
            for (n = 0; n < 5; n++) numbers_set(&st.nums, 0, n, 0, numbers_cell(&st.nums, 0, n, 0)->lowest);
            RUN(30)
            if (st.nums.changed != 5 || !tune_save(&st, " check") || !fs_list("numbers", 0, 0, file, sizeof(file))) return 17;
            numbers_reset(&st.nums);
            snprintf(path, sizeof(path), "numbers/%s", file);
            if (numbers_read(&st.nums, path, &missing, which) != 5 || missing || st.nums.changed != 5) return 18;
        }
        st.tab = TAB_PLAY;
        if (!tape_can(st.game)) continue;
        if (studio_file(&host, k + PC_SIDE)) {    /* its PC version beside it, walking about, in the same world all along */
            st.tab = TAB_PAIR;
            for (i = 0; i < 6000 && st.twin.row < 6 && !st.twin.why[0]; i++) {
                in.keys = i % 200 < 150 ? SX_UP : SX_R;
                ow_win_pump(&win);
                studio_frame(&st, &in, &cv);
                studio_wake(&st, &cv);
            }
            in.keys = 0;
            if (st.twin.row < 6 || st.twin.differs || st.twin.why[0]) {
                FILE *f = fopen("check.txt", "w");
                if (f) { fprintf(f, "%s %s: %d s beside its PC version, differs %d, %s\n", host.g[k].name, host.g[k].version, st.twin.row, st.twin.differs, st.twin.why); fclose(f); }
                return 19;
            }
        }
        if (st.game->info->creature) {            /* every creature opened, and what it costs */
            st.tab = TAB_CREATURES;
            for (i = 0; i < 9000 && st.zoo.measured < (st.zoo.n ? st.zoo.n : 1) && !st.zoo.why[0]; i++) studio_frame(&st, &in, &cv);
            if (!st.zoo.n || st.zoo.measured < st.zoo.n || st.zoo.why[0]) return 20;
            for (i = 0; i < st.zoo.n; i++) if (st.zoo.cost[i].polys < 1) return 20;
        }
        if (st.home) {                            /* the scene afresh: its monsters have had time enough by now */
            if (!scene_go(&st, st.pick)) return 10;
            for (i = 0; i < 6000 && st.placing; i++) studio_frame(&st, &in, &cv);
            if (!st.home) return 11;
        }
        st.tab = TAB_PLAY;
        RUN(60)
        in.replay = 1; RUN(1) in.replay = 0;
        for (i = 0; i < 2400; i++) { in.keys = i % 500 < 400 ? SX_UP : SX_R; studio_frame(&st, &in, &cv); studio_wake(&st, &cv); }
        in.keys = 0;
        in.replay = 1; RUN(1) in.replay = 0;
        if (st.tape.r.seconds < 30 || st.tape.r.pieces < (st.tape.gap > 30 ? 1 : 2)) {     /* a slow disk: longer pieces */
            FILE *f = fopen("check.txt", "w");
            if (f) { fprintf(f, "%s %s: a replay of %d s in %d pieces, %d s each\n", host.g[k].name, host.g[k].version, st.tape.r.seconds, st.tape.r.pieces, st.tape.gap); fclose(f); }
            return 12;
        }
        if (!bug_save(&st, "Studio-X's own check") || !bug_unpack(st.last_bug, dir, sizeof(dir))) return 13;
        for (round = 0; round < 2; round++) {
            const char *why;
            const SxGame *g = open_slot(k, 1, &why);
            if (!g || !replay_read(&r, round ? dir : st.tape.r.dir)) return 14;
            check_start(&c, g, CARD[1], &r, NULL);
            while (!c.state) check_work(&c, micro, 1000000);
            i = c.state;
            check_free(&c);
            close_slot(1);
            if (i != CHECK_SAME) return 15;
        }
    }
    if (!studio_open(&st, host.n - 1)) return 2;
    numbers_reset(&st.nums);
    st.tab = TAB_COMPARE;
    RUN(90)
    place(&scale, &left, &topy);
    show(scale, left, topy);
    if (!save_window("check.bmp")) return 4;
    if (scale >= 1 && !window_right(scale, left, topy)) return 5;
    studio_quit(&st);
    drop_cards();
    for (i = 1; i < SLOTS; i++) if (fs_is_dir(TMP[i])) return 9;
    if (fs_is_dir(TAPE_DIR)) return 9;
    return 0;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int how)
{
    char dir[520];
    RECT work = { 0, 0, 1280, 720 };
    LARGE_INTEGER now, was;
    int z = 1;
    double due = 0;
    (void)prev;

    ow_win_exe_dir(dir, sizeof(dir));             /* and work from there */
    _mkdir("sd");
    _mkdir("captures");
    QueryPerformanceFrequency(&freq);
    if (around_registers > REGISTERS || around_registers + sizeof(around_registers) < REGISTERS + SX_IO_BYTES) {
        MessageBoxA(NULL, "Studio-X was not loaded where it was built to be, so it can't run games.", "Studio-X", MB_ICONERROR);
        return 1;
    }
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    while (z < 4 && STUDIO_W * (z + 1) <= work.right - work.left && STUDIO_H * (z + 1) + 48 <= work.bottom - work.top) z++;
    if (!ow_win_open(&win, inst, "Studio-X", STUDIO_W * z, STUDIO_H * z, 1)) {
        MessageBoxA(NULL, "Could not open a window with OpenGL.", "Studio-X", MB_ICONERROR);
        return 1;
    }
    ow_win_show(&win, how);
    host.open = open_slot; host.close = close_slot; host.us = micro; host.stamp = stamp; host.show = show_file;
    memcpy(host.card, CARD, sizeof(CARD));
    find_games();
    studio_init(&st, &host);
    ow_win_audio_open(SX_AUDIO_RATE, sound, NULL);
    if (strstr(cmd, "--check")) return self_check();

    QueryPerformanceCounter(&was);
    while (ow_win_pump(&win)) {
        StudioInput in;
        float scale;
        int left, topy, n = 0;
        QueryPerformanceCounter(&now);
        due += (double)(now.QuadPart - was.QuadPart) / (double)freq.QuadPart * 59.8261;
        was = now;
        if (due < 1) { Sleep(1); continue; }
        if (due > 3) due = 3;                     /* after a stall, don't race to catch up */
        place(&scale, &left, &topy);
        read_input(&in, scale > 0, scale, left, topy);
        for (; due >= 1; due -= 1, n++) {
            if (n) {
                in.restart = in.pause = in.picture = in.clip = in.replay = in.bug = in.dx = in.dy = in.wheel = 0;
                in.typed = 0;
                in.enter = in.back = in.esc = 0;
                in.dropped = NULL;
            }
            studio_frame(&st, &in, &cv);
        }
        ow_win_end_frame(&win);
        ow_win_audio_pump();
        show(scale, left, topy);
    }
    studio_quit(&st);
    drop_cards();
    ow_win_audio_close();
    return 0;
}
