/* SPDX-License-Identifier: MIT */
#include <nds.h>
#include <fat.h>
#include <dirent.h>
#include <stdio.h>
#include <time.h>
#include "ow_nds.h"

static volatile uint32_t vblanks;
static void on_vblank(void) { vblanks++; }

void ow_nds_boot(void)
{
    defaultExceptionHandler();
    if (isDSiMode()) setCpuClock(true);
    cpuStartTiming(0);
    irqSet(IRQ_VBLANK, on_vblank);
}

uint32_t ow_nds_vblanks(void) { return vblanks; }
uint32_t ow_nds_ms(void) { return vblanks * 1000u / 60u; }

unsigned ow_nds_entropy(void)
{
    return cpuGetTiming() * 2654435761u ^ (unsigned)time(NULL) ^ vblanks;
}

int ow_nds_storage(char *root, int n)
{
    DIR *d;
    if (!fatInitDefault()) return 0;
    snprintf(root, (size_t)n, "fat:/");
    if (isDSiMode() && (d = opendir("sd:/")) != NULL) {
        closedir(d);
        snprintf(root, (size_t)n, "sd:/");
    }
    return 1;
}

void ow_nds_fatal(const char *title, const char *msg)
{
    consoleDemoInit();
    printf("\n %s\n\n %s\n", title, msg);
    for (;;) swiWaitForVBlank();
}

int ow_nds_lid_shut(uint32_t held)
{
    static int was;
    int shut = (held & KEY_LID) && !was;
    was = !!(held & KEY_LID);
    return shut;
}

uint32_t ow_nds_usec(void) { return (uint32_t)((uint64_t)cpuGetTiming() * 1000u / 33514u); }

int ow_nds_fog_depth(int32_t near_fx, int32_t far_fx, int32_t d_fx)
{
    int64_t num = (int64_t)(far_fx + near_fx) * d_fx - 2 * (int64_t)far_fx * near_fx;
    int64_t den = (int64_t)(far_fx - near_fx) * d_fx;
    if (den <= 0) return 0x7FFF;
    return (int)(0x3FFF + num * 0x4000 / den);
}

void ow_nds_fog(int32_t near_fx, int32_t far_fx, int32_t from_fx, int32_t to_fx)
{
    int z0 = ow_nds_fog_depth(near_fx, far_fx, from_fx), z1 = ow_nds_fog_depth(near_fx, far_fx, to_fx);
    int span = z1 - z0, shift = 10, i;
    while (shift > 0 && 32 * (0x400 >> shift) < span) shift--;      /* each table entry covers 0x400 >> shift */
    glFogShift(shift);
    *(vu16 *)0x0400035C = (uint16)z0;                            /* GFX_FOG_OFFSET: where the fog starts */
    for (i = 0; i < 32; i++) {
        int d = i * (0x400 >> shift) * 127 / (span > 0 ? span : 1);
        glFogDensity(i, d > 127 ? 127 : d);
    }
    glEnable(GL_FOG);
}
