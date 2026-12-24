/* Studio-X.exe: the window, the keyboard and mouse, sound out, and opening the games in the "games" folder. The screens
 * are in studio.c. SPDX-License-Identifier: MIT */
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

#define GAMES_MAX 16
static char game_file[GAMES_MAX][MAX_PATH];
static HMODULE lib;
static OwWin win;
static Studio st;
static uint16_t px[STUDIO_W * STUDIO_H];
static uint8_t rgba[512 * 1024 * 4];
static OwCanvas cv = { px, STUDIO_W, STUDIO_H };

static int find_games(void)
{
    WIN32_FIND_DATAA f;
    HANDLE h = FindFirstFileA("games\\*.dll", &f);
    int n = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do { if (n < GAMES_MAX) snprintf(game_file[n++], MAX_PATH, "games\\%.200s", f.cFileName); } while (FindNextFileA(h, &f));
    FindClose(h);
    return n;
}

/* shuts the lid for a moment, which is when a game saves, then lets it go */
static void close_game(void)
{
    if (st.game) {
        SxInput in = { SX_LID, 0, 0 };
        int i;
        for (i = 0; i < 3 && !st.game->stats->fatal; i++) st.game->step(&in);
        st.game->stop();
    }
    studio_open(&st, NULL);
    if (lib) FreeLibrary(lib);
    lib = NULL;
}

/* loading the library again is a clean start: nothing is left of the last run */
static void open_game(int i)
{
    static char why[MAX_PATH + 64];
    SxGameFn fn = NULL;
    const SxGame *g = NULL;
    close_game();
    st.which = i;
    if (i >= st.ngames) { st.problem = "No games found."; return; }
    lib = LoadLibraryA(game_file[i]);
    if (lib) *(FARPROC *)&fn = GetProcAddress(lib, "sx_game");
    if (fn) g = fn();
    if (!g) snprintf(why, sizeof(why), "%.200s could not be opened.", game_file[i]);
    else if (g->abi != SX_ABI) snprintf(why, sizeof(why), "%.200s was made for another version of Studio-X.", game_file[i]);
    else if (!g->start("sd/", 0, REGISTERS)) snprintf(why, sizeof(why), "%.200s could not start.", game_file[i]);
    else { studio_open(&st, g); return; }
    st.problem = why;
}

static void sound(void *user, int16_t *out, int n)
{
    (void)user;
    if (st.game && !st.paused && !st.tab) st.game->audio(out, n);
    else memset(out, 0, (size_t)n * 2);
    if (!st.sound) memset(out, 0, (size_t)n * 2);
}

static void read_input(StudioInput *in, int scale_ok, float scale, int left, int topy)
{
    static const struct { int vk; uint32_t k; } MAP[] = {
        { VK_UP, SX_UP }, { VK_DOWN, SX_DOWN }, { VK_LEFT, SX_LEFT }, { VK_RIGHT, SX_RIGHT },
        { 'W', SX_UP }, { 'S', SX_DOWN }, { 'A', SX_LEFT }, { 'D', SX_RIGHT },
        { VK_SPACE, SX_A }, { VK_SHIFT, SX_B }, { 'R', SX_X }, { 'F', SX_Y }, { 'Q', SX_L }, { 'E', SX_R },
        { VK_RETURN, SX_START }, { VK_TAB, SX_SELECT } };
    unsigned i;
    memset(in, 0, sizeof(*in));
    for (i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) if (win.held[MAP[i].vk]) in->keys |= MAP[i].k;
    in->dx = win.pressed[VK_RIGHT] - win.pressed[VK_LEFT];
    in->dy = win.pressed[VK_DOWN] - win.pressed[VK_UP];
    in->tab = win.pressed[VK_F1];
    in->restart = win.pressed[VK_F5];
    in->pause = win.pressed[VK_F6];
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

/* Studio-X.exe --check: opens the first game, runs it, opens it again, saves check.bmp and ends; 0 = all well. GitHub
 * runs this on a real Windows after every build */
static int self_check(void)
{
    StudioInput in;
    float scale;
    int i, left, topy, round;
    memset(&in, 0, sizeof(in));
    in.ptr_x = in.ptr_y = -1;
    for (round = 0; round < 2; round++) {
        open_game(0);
        if (!st.game) return 2;
        for (i = 0; i < 300; i++) {
            ow_win_pump(&win);
            in.keys = i % 30 < 3 ? SX_A : 0;
            studio_frame(&st, &in, &cv);
            ow_win_audio_pump();
        }
        if (st.game->stats->fatal || st.game->stats->frames != 300 || !st.game->stats->tex_used) return 3;
    }
    place(&scale, &left, &topy);
    show(scale, left, topy);
    if (!save_window("check.bmp")) return 4;
    if (scale >= 1) {                             /* and the window shows the canvas, pixel for pixel */
        int x, y, bad = 0;
        for (y = 4; y < STUDIO_H; y += 9) for (x = 4; x < STUDIO_W; x += 9) {
            uint8_t p[4];
            uint16_t v = px[y * STUDIO_W + x];
            glReadPixels(left + (int)(x * scale), win.h - 1 - topy - (int)(y * scale), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, p);
            bad += abs(p[0] - (v & 31) * 255 / 31) > 8 || abs(p[1] - (v >> 5 & 31) * 255 / 31) > 8 || abs(p[2] - (v >> 10 & 31) * 255 / 31) > 8;
        }
        if (bad) return 5;
    }
    close_game();
    return 0;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int how)
{
    char dir[520];
    RECT work = { 0, 0, 1280, 720 };
    LARGE_INTEGER freq, now, was;
    int z = 1;
    double due = 0;
    (void)prev;

    ow_win_exe_dir(dir, sizeof(dir));             /* and work from there */
    _mkdir("sd");
    if (around_registers > REGISTERS || around_registers + sizeof(around_registers) < REGISTERS + 4096) {
        MessageBoxA(NULL, "Studio-X was not loaded where it was built to be, so it can't run games.", "Studio-X", MB_ICONERROR);
        return 1;
    }
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    while (z < 4 && STUDIO_W * (z + 1) <= work.right - work.left && STUDIO_H * (z + 1) + 48 <= work.bottom - work.top) z++;
    if (!ow_win_open(&win, inst, "Studio-X", STUDIO_W * z, STUDIO_H * z, 0)) {
        MessageBoxA(NULL, "Could not open a window with OpenGL.", "Studio-X", MB_ICONERROR);
        return 1;
    }
    ow_win_show(&win, how);
    studio_init(&st);
    st.ngames = find_games();
    ow_win_audio_open(SX_AUDIO_RATE, sound, NULL);
    if (strstr(cmd, "--check")) return self_check();
    open_game(0);

    QueryPerformanceFrequency(&freq);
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
            if (n) in.restart = in.pause = in.tab = in.dx = in.dy = in.wheel = 0;
            studio_frame(&st, &in, &cv);
        }
        ow_win_end_frame(&win);
        ow_win_audio_pump();
        show(scale, left, topy);
        if (st.want_restart) { st.want_restart = 0; open_game(st.which); }
        if (st.want_game) { n = st.want_game - 1; st.want_game = 0; open_game(n); }
    }
    close_game();
    ow_win_audio_close();
    return 0;
}
