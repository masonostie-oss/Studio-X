/* What Studio-X's window does, without one: opens game libraries, feeds the screens, saves pictures of them. Shared by
 * test_studio.c and test_play.c. SPDX-License-Identifier: MIT */
#ifndef SX_TEST_HOST_H
#define SX_TEST_HOST_H
#include "../app/studio.h"
#include <dirent.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static Studio st;
static StudioHost host;
static uint16_t px[STUDIO_W * STUDIO_H];
static OwCanvas cv = { px, STUDIO_W, STUDIO_H };
static StudioInput in;
static const char *shots;
static int fails;
static void *io, *lib[SLOTS];
static const SxGame *run[SLOTS];
static const char *const SD[SLOTS] = { "sd/", "tmp1/", "tmp2/", "tmp3/", "tmp4/" };
#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); fails++; } } while (0)

/* ---------------------------------------------------------------- what the window does, without one */
static void close_slot(int slot)
{
    if (!run[slot]) return;
    if (!slot) { SxInput l = { SX_LID, 0, 0 }; int i; for (i = 0; i < 3; i++) run[0]->step(&l); }
    run[slot]->stop();
    dlclose(lib[slot]);
    run[slot] = NULL;
}
/* a copy of the library, so one file can run in two slots */
static const SxGame *open_slot(int i, int slot, const char **why)
{
    char cmd[700], file[32], card[16];
    const char *from = studio_file(&host, i);
    SxGameFn fn;
    close_slot(slot);
    *why = "no PC version";
    if (!from) return NULL;
    snprintf(file, sizeof(file), "./slot%d.so", slot);
    snprintf(cmd, sizeof(cmd), "cp '%s' %s", from, file);
    snprintf(card, sizeof(card), "tmp%d", slot);
    if (slot && !fs_scratch(card)) return NULL;
    remove(file);
    *why = "copy";
    if (system(cmd)) return NULL;
    lib[slot] = dlopen(file, RTLD_NOW | RTLD_LOCAL);
    *why = "open";
    if (!lib[slot]) { printf("%s\n", dlerror()); return NULL; }
    *(void **)&fn = dlsym(lib[slot], "sx_game");
    run[slot] = fn();
    *why = "start";
    if (!run[slot]->start(SD[slot], slot ? 1 : 1234, io)) { dlclose(lib[slot]); run[slot] = NULL; return NULL; }
    return run[slot];
}
static uint32_t micro(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000000u + t.tv_nsec / 1000); }
static void stamp(char *out, int n) { static int k; snprintf(out, (size_t)n, "test %d", ++k); }

static void find(const char *dir)
{
    char path[700];
    struct dirent *e;
    DIR *d = opendir(dir);
    SxGameFn fn;
    void *l;
    while (d && (e = readdir(d)) != NULL) if (strstr(e->d_name, ".so") && !studio_is_pc(e->d_name)) {
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        l = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        if (!l) { printf("%s\n", dlerror()); fails++; continue; }
        *(void **)&fn = dlsym(l, "sx_game");
        CHECK(fn && fn()->abi == SX_ABI);
        if (fn) studio_add(&host, path, fn()->info);
        dlclose(l);
    }
    if (d) closedir(d);
    host.open = open_slot; host.close = close_slot; host.us = micro; host.stamp = stamp;
    memcpy(host.card, SD, sizeof(SD));
}

static void frames(int n) { while (n-- > 0) studio_frame(&st, &in, &cv); }
static void tap(int x, int y)
{
    in.ptr_down = in.ptr_moved = 1; in.ptr_x = x; in.ptr_y = y;
    frames(3);
    in.ptr_down = 0;
    frames(3);
    in.ptr_moved = 0;
}
/* Voxel X 2.0 stops on a screen of its own when the player dies: once the day has stood still for a second, press Respawn */
static void __attribute__((unused)) wake(void)
{
    static int32_t last;
    static int still_for;
    int32_t v[SX_FACTS];
    StudioInput was = in;
    int i;
    if (!st.game || !st.game->info->look || !st.game->info->facts) return;
    memset(v, 0, sizeof(v));
    st.game->info->look(v);
    for (i = 0; st.game->info->facts[i].name && strcmp(st.game->info->facts[i].name, "Time of day"); i++) ;
    if (!st.game->info->facts[i].name || v[i] != last) { last = v[i]; still_for = 0; return; }
    if (++still_for < 60) return;
    still_for = 0;
    memset(&in, 0, sizeof(in));
    frames(2);
    tap(SCREEN_X + 128, BOTTOM_Y + 109);
    in = was;
}
static void shot(const char *name)
{
    char path[512];
    FILE *f;
    int i;
    if (!shots) return;
    snprintf(path, sizeof(path), "%s/%s.ppm", shots, name);
    if (!(f = fopen(path, "wb"))) return;
    fprintf(f, "P6 %d %d 255\n", STUDIO_W, STUDIO_H);
    for (i = 0; i < STUDIO_W * STUDIO_H; i++) {
        fputc((px[i] & 31) * 255 / 31, f); fputc((px[i] >> 5 & 31) * 255 / 31, f); fputc((px[i] >> 10 & 31) * 255 / 31, f);
    }
    fclose(f);
}

/* a number for everything in a folder: names, sizes, contents */
static uint32_t __attribute__((unused)) folder_sum(const char *dir)
{
    char cmd[600], b[64] = "";
    FILE *p;
    snprintf(cmd, sizeof(cmd), "cd '%s' && find . -type f | sort | xargs -d '\\n' cksum | cksum", dir);
    if (!(p = popen(cmd, "r"))) return 0;
    if (!fgets(b, sizeof(b), p)) b[0] = 0;
    pclose(p);
    return (uint32_t)strtoul(b, NULL, 10);
}

/* to a tab, by pressing on it as a player would */
static void go(int tab)
{
    static const int X[TAB_COUNT] = { 32, 78, 130, 192, 258, 320, 376, 448, 529, 599, 656 };
    if (st.tab != tab) tap(X[tab], 8);
    CHECK(st.tab == tab);
}
static int __attribute__((unused)) find_game(const char *name, int nth)
{
    int i;
    for (i = 0; i < host.n; i++) if (!strcmp(host.g[i].name, name) && !nth--) return i;
    return -1;
}


/* the DSi's registers, a fresh folder to work in, and every game library in host_dir. argv paths must be made whole first */
static int setup(const char *host_dir)
{
    static char dir[] = "/tmp/studio-test-XXXXXX";
    char *from = realpath(host_dir, NULL);
    io = mmap((void *)0x04000000, SX_IO_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    CHECK(io == (void *)0x04000000);
    if (!from) return 0;
    CHECK(mkdtemp(dir) && !chdir(dir) && !mkdir("sd", 0777) && !mkdir("captures", 0777));
    find(from);
    CHECK(host.n > 0);
    return !fails;
}
#endif
