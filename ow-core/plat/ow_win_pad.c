/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <string.h>
#include "ow_win_pad.h"

typedef struct { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } XGamepad;   /* XInput's own layout */
typedef struct { DWORD packet; XGamepad pad; } XState;
typedef struct { WORD left, right; } XVibration;
typedef DWORD (WINAPI *xget_fn)(DWORD, XState *);
typedef DWORD (WINAPI *xset_fn)(DWORD, XVibration *);

static xget_fn xget;
static xset_fn xset;
static int pad_user = -1, pad_wait, pad_shake = -1;

int ow_win_pad_open(void)
{
    static const char *const DLL[3] = { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" };
    int i;
    for (i = 0; i < 3 && !xget; i++) {
        HMODULE m = LoadLibraryA(DLL[i]);
        if (!m) continue;
        xget = (xget_fn)(void (*)(void))GetProcAddress(m, "XInputGetState");
        xset = (xset_fn)(void (*)(void))GetProcAddress(m, "XInputSetState");
        if (!xget) { xset = NULL; FreeLibrary(m); }
    }
    return xget != NULL;
}

void ow_win_pad_read(OwPad *p, int ms)
{
    XState st;
    DWORD u;
    memset(p, 0, sizeof(*p));
    if (!xget) return;
    if (pad_user >= 0 && xget((DWORD)pad_user, &st) != ERROR_SUCCESS) { pad_user = -1; pad_wait = 0; pad_shake = -1; }
    if (pad_user < 0) {
        if ((pad_wait -= ms) > 0) return;
        pad_wait = 1000;
        for (u = 0; u < 4 && pad_user < 0; u++) if (xget(u, &st) == ERROR_SUCCESS) pad_user = (int)u;
        if (pad_user < 0) return;
    }
    p->on = 1;
    p->buttons = st.pad.buttons;
    p->lt = st.pad.lt; p->rt = st.pad.rt;
    p->lx = st.pad.lx; p->ly = st.pad.ly; p->rx = st.pad.rx; p->ry = st.pad.ry;
}

void ow_win_pad_rumble(int level)
{
    XVibration v;
    if (level < 0) level = 0;
    if (level > 100) level = 100;
    if (!xset || pad_user < 0 || level == pad_shake) return;
    v.left = (WORD)(level * 655);                   /* the big, slow motor */
    v.right = (WORD)(level * 400);                  /* the small, fast one, a little softer */
    if (xset((DWORD)pad_user, &v) == ERROR_SUCCESS) pad_shake = level;
}
