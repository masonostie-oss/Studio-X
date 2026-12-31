/* Studio-X's screens: the game picker, the preview with its DSi budget bars, the numbers, the scenes, the replays, the before and after,
 * the stress test, the texture viewer and the world viewer. Everything is drawn into one 15-bit canvas with ow-core's canvas and menu kit,
 * so the checks can draw the same screens without a window. Nothing here knows any one game: a game says what it has in
 * its SxGameInfo. SPDX-License-Identifier: MIT */
#ifndef SX_STUDIO_H
#define SX_STUDIO_H
#include <stddef.h>
#include "ow_canvas.h"
#include "ow_ui.h"
#include "../sx_api.h"
#include "capture.h"
#include "replay.h"
#include "files.h"

#define STUDIO_W 800
#define STUDIO_H 432
#define STUDIO_BARS 9
#define STUDIO_WARN 85                /* percent of a limit where a bar turns amber, */
#define STUDIO_HOT  97                /* and red */
#define GAMES_MAX 24
#define SCENES_MAX 12
#define SLOTS 5
#define PC_SIDE 1000                  /* added to a library's number: the game's PC version, the file beside it with -pc in its name */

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
#define GOOD_INK OW_RGB(15, 29, 18)          /* green to read, on the panels */

/* what the window (win_main.c) or a check does for the screens */
typedef struct {
    int n;                                    /* game libraries found */
    struct { char file[260]; char name[32], version[20], about[64]; } g[GAMES_MAX];
    /* starts a fresh copy of library i in a slot: 0 the preview, on the player's own sd folder; the others are scratch
     * copies with scratch SD cards and no randomness: 1 and 2 for tests, 3 the practice world a scene opens in, 4 a PC version
     * beside the DSi's (i + PC_SIDE). NULL, with *why set, if it won't */
    const SxGame *(*open)(int i, int slot, const char **why);
    const char *card[SLOTS];                  /* the slots' SD card folders, each with its '/' */
    void (*close)(int slot);                  /* the preview's is asked to save first */
    uint32_t (*us)(void);                     /* a microsecond clock */
    void (*stamp)(char *out, int n);          /* the date and time, to name a file with */
    void (*show)(const char *path);           /* opens the folder a file is in; NULL: can't */
} StudioHost;

typedef struct {
    int ptr_down, ptr_x, ptr_y, ptr_moved;    /* the mouse, in canvas pixels */
    int wheel;
    uint32_t keys;                            /* SX_ buttons held */
    int dx, dy;                               /* arrow keys pressed this frame, for the texture viewer and the map */
    int restart, pause, picture, clip, replay, bug;   /* shortcut keys pressed this frame */
    char typed;                               /* a letter typed this frame, 0 = none, for when a text is asked for */
    int enter, back, esc;                     /* Enter, Backspace and Esc pressed this frame, for the same */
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

enum { TAB_GAMES, TAB_PLAY, TAB_PAIR, TAB_NUMBERS, TAB_CREATURES, TAB_SCENES, TAB_REPLAYS, TAB_COMPARE, TAB_STRESS, TAB_TEXTURES, TAB_WORLDS, TAB_COUNT };

/* a scene to jump to: a game's choices by name, so a list that grows never spoils it */
#define PICK_LEN 28
typedef struct {
    char name[32];
    char pick[SX_CHOICES][PICK_LEN];
    int ready;                                /* the game's own, not one the player saved */
    int state;                                /* 0 not checked, 1 fine, 2 not (why) */
    char why[64];
} SavedScene;
#define SAVED_MAX 48
/* a replay in the list, and how its last check went */
typedef struct {
    Replay r;
    int state;                                /* CHECK_ ..., 0 = not checked */
    char on[20], line[64];
} ReplayRow;
#define REPLAYS_MAX 200
enum { ASK_NONE, ASK_BUG, ASK_SCENE, ASK_RENAME, ASK_NUMBER };
#define ASK_LEN 118
#define TILE_CACHE 8192
typedef struct { int32_t x, z; uint8_t state; uint16_t px[256]; } MapTile;   /* state: 0 empty, else 1 + what world_tile gave */

/* the PC version beside the DSi's (pair.c) */
#define PAIR_SLOT 4
typedef struct {
    int stage, open;
    Player q;                                 /* the PC side; its piece is the one the tape is recording */
    int cut, given;                           /* which of the tape's pieces it is in, and how many steps it was handed */
    int row, differs, what, since;            /* seconds compared; the first thing that was not the same, and when */
    int flip, press, heavy, slow;
    uint32_t key;
    char why[96];
} Pair;

/* the creature viewer (creatures.c), on scratch copies: g[0] the DSi version, g[1] the PC's */
#define ZOO_MAX 160
typedef struct { int polys, verts, empty, empty_verts; } ZooCost;
typedef struct {
    int of;                                   /* which + 1 of the game the list is of */
    const SxGame *g[2];
    int ready[2], frame[2];
    int n, sel, scroll, pose, pc;
    int32_t turn, away;
    int turning, grabbed, grab_x;
    int measured, m_frame;                    /* how many costs are known */
    SxCreature c[ZOO_MAX];
    ZooCost cost[ZOO_MAX];
    char why[96];
} Zoo;

typedef struct {
    StudioHost *host;
    const SxGame *game;                       /* the preview's; NULL: none open */
    const char *problem;
    int which;                                /* its number in host->g */
    const SxGame *home;                       /* a scene is open: game is the practice world, and this the player's own, waiting */
    int tab, paused, sound;
    OwUi ui;
    int touching;                             /* the press began on a bottom screen: 1 the first, 2 the second; 3: on the PC version, 4: on a creature */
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
    /* a text being asked for, over everything */
    int ask;
    char ask_text[ASK_LEN + 2];
    OwUi ask_ui;
    int keys_off;                             /* until the key that closed it is let go */
    /* the tape, and the bug button */
    Tape tape;
    char last_bug[96];
    uint16_t *bug_top, *bug_bottom;           /* the picture from when it was pressed */
    /* the scenes */
    SavedScene *saved_scene;
    int nsaved, scene_sel, scene_scroll, scenes_of;   /* scenes_of: which + 1 of the game they are for */
    int pick[SX_CHOICES], gone[SX_CHOICES];   /* gone: the scene names an option this version doesn't have */
    int placing, place_frame;                 /* 0 no, 1 going to a scene, 2 checking them all */
    int place_pick[SX_CHOICES], place_i;
    const SxGame *place_g;
    /* the replays */
    ReplayRow *replay;
    int nreplay, replay_sel, replay_scroll, replay_listed, check_on, check_pc, drop_sure;   /* check_on: the library it checks on; check_pc: on its PC version */
    Check check;                              /* the last one, or the one running */
    int checking, check_row, check_all;       /* a check runs, on this row, and goes on to the next */
    /* a replay being watched, on one or two versions */
    int watching, watch_n, watch_paused, watch_from, watch_piece, watch_step, watch_end;
    int with_mine;                            /* replays are checked with the player's changed numbers */
    Player watch[2];
    char watch_title[2][40], watch_what[64];
    /* the numbers */
    Numbers nums;                             /* the open game's; they go along to a scene and to another version */
    int num_table, num_scroll, num_sort, num_down, num_only;    /* num_sort: a column + 1, 0 = the game's own order; num_only: changed ones */
    int num_row, num_col;                     /* the cell picked */
    char find[24];
    int finding;                              /* the keys go to the search box, not to the game */
    Pair twin;
    Zoo zoo;
    int nums_kept;                            /* they are in a file as they are now */
    int16_t num_list[1024];                   /* the rows that show, in order */
    int num_listed;
} Studio;
#define STUDIO_PLAYS(s) ((s)->tab == TAB_PLAY || (s)->tab == TAB_PAIR || (s)->tab == TAB_NUMBERS)    /* the preview runs */

/* a library found: by name, the newest version of each game first. 0 = no room */
int  studio_add(StudioHost *h, const char *file, const SxGameInfo *info);
const char *studio_file(const StudioHost *h, int i);       /* library i's file, or its PC version's for i + PC_SIDE: NULL if there is none */
int  studio_is_pc(const char *file);                       /* a PC version: found through the DSi's, not a game of its own */
void studio_init(Studio *s, StudioHost *h);
void studio_wake(Studio *s, OwCanvas *c);                               /* once a frame, for the checks that play by themselves */
void studio_frame(Studio *s, const StudioInput *in, OwCanvas *c);   /* runs what is showing one frame and draws it */
void studio_quit(Studio *s);                  /* closes everything; the open game saves */
int  studio_open(Studio *s, int i);           /* opens game i in the preview; 1 = open */
int  studio_sound(Studio *s, int16_t *out, int n);   /* takes n samples to play (silence past what there is) */
void studio_say(Studio *s, const char *t);    /* a short message at the bottom */

/* shared by the screens */
int  st_row(Studio *s, OwCanvas *c, int x, int y, int w, const char *name, const char *right, uint16_t col, int lit);   /* a list's row: 1 = clicked */
void studio_end_replay(Studio *s);            /* ends one being recorded, and says so */
void studio_fresh(Studio *s);                 /* another game in the preview: peaks, sound and tape start over */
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
void tune_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void tune_typed(Studio *s, const char *text); /* the picked cell's number, as it was typed */
int  tune_drop(Studio *s, const char *path);  /* a file of changes dropped on the window: 1 = it was one */
void tune_keep(Studio *s);                    /* changes not in a file yet go into one */
int  tune_save(Studio *s, const char *mark);  /* 1 = written */
void studio_restart(Studio *s);                /* the open game from its title, or the scene again */
void studio_tab_picture(Studio *s, const OwCanvas *c, const char *what);    /* a tab as it shows now, as a picture */
void st_twice(OwCanvas *c, int x, int y, const uint16_t *px);     /* a DSi screen, twice as big */
void studio_keys(Studio *s, const StudioInput *in, OwCanvas *c);    /* the preview's screens and its shortcut keys */
void pair_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void pair_frame(Studio *s, const StudioInput *in, int see);    /* the PC version, one frame, after the game's own */
void pair_leave(Studio *s);                   /* closes it */
void creatures_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void creatures_leave(Studio *s);              /* closes its copies; what was counted is kept */
void creatures_forget(Studio *s);
void worlds_forget(Studio *s);                /* another game: its worlds are not these */
void scenes_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void scenes_leave(Studio *s);
void scenes_forget(Studio *s);
void scenes_work(Studio *s);                  /* a frame's worth of getting to one, or of checking them */
int  scene_go(Studio *s, const int pick[SX_CHOICES]);    /* starts opening it in the practice world */
void scene_home(Studio *s);                   /* closes the practice world, back to the player's own */
void scene_save(Studio *s, const char *name); /* the picks as they stand */
void replays_tab(Studio *s, const StudioInput *in, OwCanvas *c);
void replays_leave(Studio *s);
void replays_forget(Studio *s);
void replay_rename(Studio *s, const char *name);
int  replay_drop(Studio *s, const char *path);    /* a replay's folder or a bug's zip dropped on the window: 1 = it was one */
int  bug_unpack(const char *zip, char *dir, size_t n);    /* the replay in a bug's zip, into the replays folder. 1 = there */
void ask(Studio *s, int what, const char *text);          /* a line of text, over everything; then the ASK_ it was for is done */
void ask_box(Studio *s, const StudioInput *in, OwCanvas *c);
void bug_press(Studio *s);                    /* keeps the picture and asks what looked wrong */
int  bug_save(Studio *s, const char *note);   /* 1 = written, at s->last_bug */
void studio_load_textures(Studio *s);

/* the stress test without a screen */
void run_start(Run *r, const SxGame *g);
void run_frame(Run *r);                       /* one frame of it; r->done at the end */
uint32_t run_peak(const Run *r, int bar, int *scene);    /* the most over all scenes, and where */

/* px (bit 15 = drawn) cut to at most 16 colours, see-through counted as one of them: the nearest pair of colours is
 * joined until few enough are left. Gives how many colours there were (see-through too); *changed the pixels moved */
int  studio_to16(const uint16_t *px, int n, uint16_t *out, int *changed);
#endif
