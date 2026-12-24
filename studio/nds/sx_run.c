/* What runs a game inside the app, whichever of its front ends it is: the game on a fiber of its own, started, stepped a frame at a
 * time and stopped, its files behind a gate that can be shut, and the calls the app makes. The stand-in DSi (nds/sx_ds.c) and
 * the stand-in PC (pc/sx_pc.c) are the rest. SPDX-License-Identifier: MIT */
#ifndef _WIN32
#define _GNU_SOURCE
#endif
#include "sx_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <ucontext.h>
#endif

#define STACK_BYTES (1024 * 1024)
int sx_game_main(int argc, char **argv);
char sx_card[8];
static int running, shut;                     /* shut: no file may be written */

/* ---------------------------------------------------------------- the game's fiber */
#ifdef _WIN32
static LPVOID host_fiber, game_fiber;
static VOID CALLBACK game_entry(LPVOID p)
{
    (void)p;
    sx_game_main(0, NULL);
    sx_stats.fatal = "The game ended.";
    for (;;) SwitchToFiber(host_fiber);
}
static int fiber_start(void)
{
    host_fiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber(NULL);
    game_fiber = host_fiber ? CreateFiber(STACK_BYTES, game_entry, NULL) : NULL;
    return game_fiber != NULL;
}
static void fiber_run(void) { SwitchToFiber(game_fiber); }
void sx_yield(void) { SwitchToFiber(host_fiber); }
static void fiber_stop(void) { if (game_fiber) DeleteFiber(game_fiber); game_fiber = NULL; }
#else
static ucontext_t host_ctx, game_ctx;
static void *game_stack;
static void game_entry(void)
{
    sx_game_main(0, NULL);
    sx_stats.fatal = "The game ended.";
    for (;;) swapcontext(&game_ctx, &host_ctx);
}
static int fiber_start(void)
{
    game_stack = malloc(STACK_BYTES);
    if (!game_stack || getcontext(&game_ctx)) return 0;
    game_ctx.uc_stack.ss_sp = game_stack;
    game_ctx.uc_stack.ss_size = STACK_BYTES;
    game_ctx.uc_link = NULL;
    makecontext(&game_ctx, game_entry, 0);
    return 1;
}
static void fiber_run(void) { swapcontext(&host_ctx, &game_ctx); }
void sx_yield(void) { swapcontext(&game_ctx, &host_ctx); }
static void fiber_stop(void) { free(game_stack); game_stack = NULL; }
#endif

uint64_t sx_now_ns(void)
{
#ifdef _WIN32
    static LARGE_INTEGER f;
    LARGE_INTEGER t;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (uint64_t)((double)t.QuadPart * 1e9 / (double)f.QuadPart);
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec;
#endif
}

/* ---------------------------------------------------------------- the game's files: a gate that can be shut */
FILE *sx_fopen(const char *path, const char *mode)
{
    if (shut && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'))) return NULL;
    return fopen(path, mode);
}
int sx_remove(const char *path) { return shut ? -1 : remove(path); }
int sx_rename(const char *from, const char *to) { return shut ? -1 : rename(from, to); }

/* ---------------------------------------------------------------- the app's side */
static int sx_start(const char *sd, uint32_t seed, void *io)
{
    if (running || strlen(sd) >= sizeof(sx_card)) return 0;
    strcpy(sx_card, sd);
    if (!sx_plat_start(seed, io)) return 0;
    running = fiber_start();
    sx_plat_out();
    return running;
}
static void sx_step(const SxInput *in)
{
    if (!running) return;
    sx_plat_in(in);
    fiber_run();
    sx_plat_out();
}
static void sx_stop(void)
{
    if (running) fiber_stop();
    running = 0;
    sx_plat_stop();
}

/* the game's own part, in studio/games */
extern const SxGameInfo sx_info;

static int world_list(const char *sd, int i, SxWorld *w)
{
    int r;
    memset(w, 0, sizeof(*w));
    shut++;
    r = sx_info.world_list(sd, i, w);
    shut--;
    return r;
}
static int world_open(const char *path, SxWorld *w)
{
    int r;
    shut++;
    r = sx_info.world_open(path, w);
    shut--;
    return r;
}
static int world_tile(int32_t tx, int32_t tz, uint16_t px[256])
{
    int r;
    shut++;
    r = sx_info.world_tile(tx, tz, px);
    shut--;
    return r;
}
static void world_close(void) { shut++; sx_info.world_close(); shut--; }
void sx_shut(int on) { shut += on ? 1 : -1; }
static int start_from(const char *dir, const uint8_t extra[SX_EXTRA], int how)
{
    int r;
    shut += how == SX_GO_ON;
    r = sx_info.start_from(dir, extra, how);
    shut -= how == SX_GO_ON;
    return r;
}

SX_EXPORT const SxGame *sx_game(void);
SX_EXPORT const SxGame *sx_game(void)
{
    static SxGame g;
    g.abi = SX_ABI;
    g.info = &sx_info;
    g.start = sx_start;
    g.step = sx_step;
    g.stop = sx_stop;
    g.stats = &sx_stats;
    sx_plat_game(&g);
    if (sx_info.world_list && sx_info.world_open && sx_info.world_tile && sx_info.world_close) {
        g.world_list = world_list;
        g.world_open = world_open;
        g.world_tile = world_tile;
        g.world_close = world_close;
    }
    if (sx_info.step_bytes && sx_info.start_from) { g.start_from = start_from; sx_play_setup(&g); }
    return &g;
}
