/* Studio-X's screens: the game picker, the preview with its DSi budget bars, the texture viewer, the stress test, the
 * before and after, and the world viewer. Everything is drawn into one 15-bit canvas with ow-core's canvas and menu kit,
 * so the checks can draw the same screens without a window. Nothing here knows any one game: a game says what it has in
 * its SxGameInfo. SPDX-License-Identifier: MIT */
#ifndef SX_STUDIO_H
#define SX_STUDIO_H
#include <stddef.h>
#include "ow_canvas.h"
#include "ow_ui.h"
#include "../sx_api.h"
#include "capture.h"

#define STUDIO_W 800
#define STUDIO_H 432
#define STUDIO_BARS 9
#define STUDIO_WARN 85                /* percent of a limit where a bar turns amber, */
#define STUDIO_HOT  97                /* and red */
#define GAMES_MAX 24
#define SCENES_MAX 12

/* where the two DSi screens sit on the canvas */
#define SCREEN_X 8
#define TOP_Y 26
#define BOTTOM_Y (TOP_Y + SX_H + 6)
#define BODY_H (SX_H * 2 + 6)
#define PANEL_X (SCREEN_X + SX_W + 10)
#define PANEL_W (STUDIO_W - PANEL_X - 8)
#define SCREEN2_X (SCREEN_X + SX_W + 8)       /* the second game, in the before and after */

#define INK   OW_RGB(29, 30, 31)
#define DIM   OW_RGB(17, 19, 22)
#define PANEL OW_RGB(4, 5, 7)
#define BACK  OW_RGB(2, 3, 4)
#define LINE  OW_RGB(8, 10, 13)
#define GOOD  OW_RGB(9, 23, 12)
#define AMBER OW_RGB(30, 21, 5)
#define RED   OW_RGB(30, 8, 7)

/* what the window (win_main.c) or a check does for the screens */
typedef struct {
    int n;                                    /* game libraries found */
    struct { char file[260]; char name[32], version[20], about[64]; } g[GAMES_MAX];
    /* starts a fresh copy of library i in a slot: 0 the preview, on the player's own sd folder; 1 and 2 scratch copies
     * with scratch SD cards and no randomness. NULL, with *why set, if it won't */
    const SxGame *(*open)(int i, int slot, const char **why);
    void (*close)(int slot);                  /* the preview's is asked to save first */
    uint32_t (*us)(void);                     /* a microsecond clock */
    void (*stamp)(char *out, int n);          /* the date and time, to name a file with */
} StudioHost;

typedef struct {
    int ptr_down, ptr_x, ptr_y, ptr_moved;    /* the mouse, in canvas pixels */
    int wheel;
    uint32_t keys;                            /* SX_ buttons held */
    int dx, dy;                               /* arrow keys pressed this frame, for the texture viewer and the map */
    int restart, pause, picture, clip;        /* shortcut keys pressed this frame */
    const char *dropped;                      /* a folder dropped on the window, or NULL */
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

/* the stress test on one game */
typedef struct {
    uint32_t peak[STUDIO_BARS];
    int lost;                                 /* most polygons left out of a frame */
    uint32_t cycles, drawn;                   /* the 3D engine's busiest frame; the most drawing */
    uint32_t code, code_worst;                /* the game's own code on this PC, ns: a frame at the calm end (1 in 4 is quicker,
                                               * which other programs disturb least), and the slow 1 in 20 */
    int frames;
} SceneResult;
typedef struct {
    const SxGame *g;
    char title[40], name[SCENES_MAX][32];     /* kept here: they outlive the game's library */
    int scene, nscene, frame, done, failed;   /* scene -1: getting into the game */
    StudioBar bar[STUDIO_BARS];               /* names and limits, from the last frame */
    int nbar;
    SceneResult r[SCENES_MAX];
    int skip;                                 /* first frames of a scene, still showing the last one */
    uint32_t ns[2048];
} Run;

enum { TAB_GAMES, TAB_PLAY, TAB_TEXTURES, TAB_STRESS, TAB_COMPARE, TAB_WORLDS, TAB_COUNT };
#define TILE_CACHE 8192
typedef struct { int32_t x, z; uint8_t state; uint16_t px[256]; } MapTile;   /* state: 0 empty, else 1 + what world_tile gave */

typedef struct {
    StudioHost *host;
    const SxGame *game;                       /* the preview's; NULL: none open */
    const char *problem;
    int which;                                /* its number in host->g */
    int tab, paused, sound;
    OwUi ui;
    int touching;                             /* the press began on a bottom screen: 1 the first, 2 the second */
    StudioBar bar[STUDIO_BARS];
    int nbar;
    uint32_t peak[STUDIO_BARS];
    int lost_peak;                            /* most polygons left out of one frame */
    char toast[96];
    int toast_ms;
    /* sound waiting for the window to play it */
    int16_t snd[8192];
    uint32_t snd_w, snd_r;
    /* the picker */
    uint16_t *cover[GAMES_MAX];               /* a top screen each */
    int covers, picker_scroll;                /* how many are made; the one being made: */
    const SxGame *cover_g;
    int cover_scene, cover_frame, cover_ready;
    /* the texture viewer */
    StudioTex *tex;
    int ntex, sel, show16, scroll;
    uint32_t dsi_total, dsi16_total;          /* bytes: as they are now, and with 16 colours each */
    /* the stress test, and the before and after (run[0] before, run[1] after) */
    Run run[2];
    int testing;                              /* 0 no, 1 the stress test, 2 both versions, 3 taking both to the same land */
    int had_test, had_both;                   /* run[] holds results of one, or of both */
    const SxGame *pair[2];
    int pair_i[2];                            /* -1: not picked yet */
    int stress_i;
    int results;                              /* the before and after shows had_both's table, not the screens */
    /* capture */
    int layout;                               /* CAP_STACKED ... */
    Clip *clip;
    char saved[96];
    /* the world viewer */
    SxWorld *worlds;
    int nworlds, listed, world, world_open, world_scroll;
    SxWorld info;
    MapTile *tiles;
    int32_t mx, mz;                           /* the block at the map's middle, times 16 */
    int zoom;                                 /* -1: half size, 0, 1, 2: 1, 2, 4 pixels a block */
    int map_grab, grab_x, grab_y, show_saved, loading;
    int32_t grab_mx, grab_mz;
} Studio;

/* a library found: by name, the newest version of each game first. 0 = no room */
int  studio_add(StudioHost *h, const char *file, const SxGameInfo *info);
void studio_init(Studio *s, StudioHost *h);
void studio_frame(Studio *s, const StudioInput *in, OwCanvas *c);   /* runs what is showing one frame and draws it */
void studio_quit(Studio *s);                  /* closes everything; the open game saves */
int  studio_open(Studio *s, int i);           /* opens game i in the preview; 1 = open */
int  studio_sound(Studio *s, int16_t *out, int n);   /* takes n samples to play (silence past what there is) */
void studio_say(Studio *s, const char *t);    /* a short message at the bottom */

/* shared by the screens */
void st_text(OwCanvas *c, int x, int y, const char *t, uint16_t col);
void st_right(OwCanvas *c, int x_end, int y, const char *t, uint16_t col);
void st_blit(OwCanvas *c, int x, int y, const uint16_t *px, int w, int h);
void st_number(char *out, size_t n, uint32_t v);         /* 12,345 */
uint16_t st_colour(int percent);
int  st_percent(uint32_t used, uint32_t max);            /* 0..999 */
int  st_measure(const SxGame *g, StudioBar bar[STUDIO_BARS]);   /* fills them in (peaks untouched), gives how many */
void st_value(char *out, size_t n, const StudioBar *b, uint32_t v);   /* v as the bar shows it: in KB, or plain */
int  studio_ran_off(void);                    /* for the checks: texts drawn past their edge so far */

/* the screens */
void picker_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void textures_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void stress_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void compare_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void worlds_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void compare_leave(Studio *s);                /* closes the scratch copies */
void picker_leave(Studio *s);                 /* and the one a cover is being made with */
void worlds_forget(Studio *s);                /* another game: its worlds are not these */
void studio_load_textures(Studio *s);

/* the stress test without a screen */
void run_start(Run *r, const SxGame *g);
void run_frame(Run *r);                       /* one frame of it; r->done at the end */
uint32_t run_peak(const Run *r, int bar, int *scene);    /* the most over all scenes, and where */

/* px (bit 15 = drawn) cut to at most 16 colours, see-through counted as one of them: the nearest pair of colours is
 * joined until few enough are left. Gives how many colours there were (see-through too); *changed the pixels moved */
int  studio_to16(const uint16_t *px, int n, uint16_t *out, int *changed);
#endif
