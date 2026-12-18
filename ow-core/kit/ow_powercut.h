/* ow-core power-cut test kit, for a game's host tests (Linux or macOS; not part of libow.a).
 * A save is crash-safe when cutting the power after ANY number of bytes leaves on disk either the state from
 * before the save or the state after it, never a mix. This kit proves it the way Voxel-X does: snapshot the
 * save folder, then for cut = 0, 1, 2 ... (every byte up to 200, then every 61st) put the snapshot back, run the
 * save with ow_fail_after = cut, and read back what is on disk.
 *
 *   static uint32_t my_write(void *u)  { ... make the change in memory, save it; return 1 if the save completed }
 *   static uint32_t my_state(void *u)  { ... open the folder fresh and return a number for what it holds }
 *   int old_n, new_n;
 *   ok = ow_power_cuts("build/t_save", my_write, my_state, user, before, after, &old_n, &new_n);
 *   printf("power cuts: %d old, %d new\n", old_n, new_n);
 *
 * before and after are the numbers my_state gives for the two whole states. my_write must start from the same
 * in-memory state each time (redo the change inside it). Include once, in one test file. SPDX-License-Identifier: MIT */
#ifndef OW_POWERCUT_H
#define OW_POWERCUT_H
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ow_log.h"

#define OW_SNAP_FILES 64
typedef struct { char name[256]; long n; uint8_t *data; } OwSnapFile;
typedef struct { int n; OwSnapFile f[OW_SNAP_FILES]; } OwSnap;

static inline void ow_snap_free(OwSnap *sn)
{
    int i;
    for (i = 0; i < sn->n; i++) free(sn->f[i].data);
    sn->n = 0;
}

/* every file of the folder (not sub-folders), byte for byte */
static inline void ow_snap_take(OwSnap *sn, const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    ow_snap_free(sn);
    while (d && (e = readdir(d)) != NULL) {
        char path[600];
        struct stat st;
        FILE *f;
        OwSnapFile *s;
        if (e->d_name[0] == '.' || sn->n >= OW_SNAP_FILES) continue;
        s = &sn->f[sn->n];
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        if (stat(path, &st) || !S_ISREG(st.st_mode)) continue;
        snprintf(s->name, sizeof(s->name), "%s", e->d_name);
        f = fopen(path, "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        s->n = ftell(f);
        fseek(f, 0, SEEK_SET);
        s->data = (uint8_t *)malloc((size_t)s->n + 1);
        if (fread(s->data, 1, (size_t)s->n, f) != (size_t)s->n) s->n = 0;
        fclose(f);
        sn->n++;
    }
    if (d) closedir(d);
}

/* makes the folder hold exactly the snapshot's files again */
static inline void ow_snap_put(const OwSnap *sn, const char *dir)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    int i;
    while (d && (e = readdir(d)) != NULL) {
        char path[600];
        if (e->d_name[0] == '.') continue;
        snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
        remove(path);
    }
    if (d) closedir(d);
    for (i = 0; i < sn->n; i++) {
        char path[600];
        FILE *f;
        snprintf(path, sizeof(path), "%s/%s", dir, sn->f[i].name);
        f = fopen(path, "wb");
        if (!f) continue;
        fwrite(sn->f[i].data, 1, (size_t)sn->f[i].n, f);
        fclose(f);
    }
}

static inline int ow_snap_same(const OwSnap *x, const OwSnap *y)
{
    int i, j;
    if (x->n != y->n) return 0;
    for (i = 0; i < x->n; i++) {
        for (j = 0; j < y->n && strcmp(x->f[i].name, y->f[j].name); j++) { }
        if (j == y->n || x->f[i].n != y->f[j].n || memcmp(x->f[i].data, y->f[j].data, (size_t)x->f[i].n)) return 0;
    }
    return 1;
}

/* 1 = every cut left the old or the new state, and the save finally completed and showed the new one */
static inline int ow_power_cuts(const char *dir, uint32_t (*write)(void *), uint32_t (*state)(void *), void *user,
                                uint32_t before, uint32_t after, int *old_n, int *new_n)
{
    static OwSnap keep;
    long cut;
    int good = 0;
    *old_n = *new_n = 0;
    ow_snap_take(&keep, dir);
    for (cut = 0; cut < 100000000L; cut += (cut < 200 ? 1 : 61)) {
        uint32_t ok, got;
        ow_snap_put(&keep, dir);
        ow_fail_after = cut;
        ok = write(user);
        ow_fail_after = -1;
        got = state(user);
        if (got == before) (*old_n)++;
        else if (got == after) (*new_n)++;
        else { fprintf(stderr, "power cut after %ld bytes left a mixed state\n", cut); break; }
        if (ok) { good = got == after; if (!good) fprintf(stderr, "a completed save is not on disk\n"); break; }
    }
    ow_snap_put(&keep, dir);
    ow_snap_free(&keep);
    return good;
}
#endif
