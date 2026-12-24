/* Studio-X's screens: the game preview with its DSi budget bars, and the texture viewer. Everything is drawn into one
 * 15-bit canvas with ow-core's canvas and menu kit, so the checks can draw the same screens without a window.
 * SPDX-License-Identifier: MIT */
#ifndef SX_STUDIO_H
#define SX_STUDIO_H
#include "ow_canvas.h"
#include "ow_ui.h"
#include "../sx_api.h"

#define STUDIO_W 640
#define STUDIO_H 432
#define STUDIO_BARS 8
#define STUDIO_WARN 85                /* percent of a limit where a bar turns amber, */
#define STUDIO_HOT  97                /* and red */

/* where the two DSi screens sit on the canvas */
#define SCREEN_X 8
#define TOP_Y 26
#define BOTTOM_Y (TOP_Y + SX_H + 6)

typedef struct {
    int ptr_down, ptr_x, ptr_y, ptr_moved;    /* the mouse, in canvas pixels */
    int wheel;
    uint32_t keys;                            /* SX_ buttons held */
    int dx, dy;                               /* arrow keys pressed this frame, for the texture viewer */
    int restart, pause, tab;                  /* shortcut keys pressed this frame */
} StudioInput;

typedef struct {
    char name[20], unit[8];
    uint32_t used, max, peak;
    int kb;                                   /* show it in KB */
    int estimated;
} StudioBar;

typedef struct {
    SxTex t;
    uint16_t c16[SX_TEX_SIDE * SX_TEX_SIDE];  /* the PC picture cut to 16 colours */
    int colours, changed;                     /* colours it uses, and pixels that 16 colours would change */
} StudioTex;

typedef struct {
    const SxGame *game;                       /* NULL: nothing to open */
    const char *problem;                      /* shown when there is no game */
    int ngames, which;                        /* games found, and the open one */
    int want_restart, want_game;              /* asks for win_main.c: open the game again, or game want_game - 1 */
    int tab, paused, sound;
    OwUi ui;
    int touching;                             /* the press began on the bottom screen */
    StudioBar bar[STUDIO_BARS];
    int nbar;
    uint32_t peak[STUDIO_BARS];
    int lost_peak;                            /* most polygons left out of one frame */
    /* the texture viewer */
    StudioTex *tex;
    int ntex, sel, show16, scroll;
    uint32_t dsi_total, dsi16_total;          /* bytes: as they are now, and with 16 colours each */
} Studio;

void studio_init(Studio *s);
void studio_open(Studio *s, const SxGame *g); /* a game that has just started, or NULL */
void studio_frame(Studio *s, const StudioInput *in, OwCanvas *c);   /* runs the game one frame and draws */
void studio_load_textures(Studio *s);
void studio_peaks_clear(Studio *s);
int  studio_percent(const StudioBar *b);      /* 0..999 */
/* px (bit 15 = drawn) cut to at most 16 colours, see-through counted as one of them: the nearest pair of colours is
 * joined until few enough are left. Gives how many colours there were (see-through too); *changed the pixels moved */
int  studio_to16(const uint16_t *px, int n, uint16_t *out, int *changed);
int  studio_ran_off(void);            /* for the checks: texts drawn past their edge so far */
#endif
