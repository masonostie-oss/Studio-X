/* Studio-X: what the app and a game library say to each other. A game library (games/<name>.dll) is a game's own DSi
 * front end, unchanged, compiled for the PC against the stand-in DSi in studio/nds. It gives out one function,
 * sx_game(), and the app does the rest. SPDX-License-Identifier: MIT */
#ifndef SX_API_H
#define SX_API_H
#include <stdint.h>

#define SX_ABI 5
#define SX_W 256
#define SX_H 192
#define SX_WIDE_W 512                 /* a game's PC version: the picture of its window */
#define SX_WIDE_H 384
#define SX_AUDIO_RATE 32768
#define SX_IO_BYTES 8192              /* both engines' registers */

/* the DSi's own limits (GBATEK, and BlocksDS's ds_arm9.mem and ds_arm9_crt0.s) */
#define SX_POLY_MAX 2048
#define SX_VERT_MAX 6144
#define SX_RAM_MAX  (16u * 1024 * 1024 - 0xC000)      /* main memory, less the 48 KB libnds keeps */
#define SX_FRAME_CYCLES 560190u                       /* bus cycles in a frame, at 59.8261 frames a second */
#define SX_PROG_MAX (4u * 1024 * 1024 - 512 * 1024)   /* where a program's code and fixed data must fit */

/* buttons, as libnds numbers them */
enum { SX_A = 1 << 0, SX_B = 1 << 1, SX_SELECT = 1 << 2, SX_START = 1 << 3, SX_RIGHT = 1 << 4, SX_LEFT = 1 << 5,
       SX_UP = 1 << 6, SX_DOWN = 1 << 7, SX_R = 1 << 8, SX_L = 1 << 9, SX_X = 1 << 10, SX_Y = 1 << 11,
       SX_TOUCH = 1 << 12, SX_LID = 1 << 13,
       SX_UNSEEN = 1 << 14 };         /* to a PC version: nobody looks at this frame, so it need not be drawn */

typedef struct { uint32_t keys; int touch_x, touch_y; } SxInput;

typedef struct {
    uint32_t frames;
    /* 3D, of the last frame drawn: polygons and vertices the hardware would keep after dropping hidden and off-screen
     * ones, what the game sent, and what did not fit (the hardware leaves those out of the picture) */
    int polys, verts, sent, lost;
    uint32_t gx_cycles;               /* what the 3D engine needs to take the frame's commands in, by GBATEK's timings,
                                       * out of SX_FRAME_CYCLES. An estimate */
    uint32_t drawn;                   /* pixels the drawer tried, hidden ones too: 49,152 = the whole screen once */
    uint32_t code_ns;                 /* time this PC spent in the game's own code this frame. Not a DSi's: only good
                                       * for comparing one frame, scene or version with another on the same PC */
    uint32_t tex_used, tex_max;       /* texture memory in use, and in the banks the game gave to textures */
    uint32_t pal_used, pal_max;       /* the same for texture palettes; max 0 = no bank given */
    int textures;
    uint32_t heap, heap_peak, heap_big;   /* bytes the game holds from malloc, the most so far, its biggest piece */
    uint32_t heap_refused;            /* bytes of the last malloc that did not fit, 0 = none */
    uint32_t prog;                    /* the program itself: code and fixed data */
    int prog_measured;                /* 1: prog comes from the real DSi build; 0: worked out from the PC build */
    const char *fatal;                /* the game stopped with this message, else NULL */
    const char *unsupported;          /* something the stand-in DSi can't do that the game asked for, else NULL */
} SxStats;

/* a game's own meter, shown under the DSi's */
typedef struct { const char *name, *unit; uint32_t used, max; } SxMeter;

/* one picture for the texture viewer. Pixels are RGB555 with bit 15 = drawn */
#define SX_TEX_SIDE 32
typedef struct {
    char name[40];
    int w, h;
    uint16_t pc[SX_TEX_SIDE * SX_TEX_SIDE];     /* as the PC build has it */
    uint16_t dsi[SX_TEX_SIDE * SX_TEX_SIDE];    /* as it sits in the DSi's texture memory now */
    int has_dsi;
    int dsi_bytes, dsi_pal_bytes;               /* what it takes there */
    const char *dsi_format;
    uint16_t tint;                              /* a colour the game multiplies it by (grass, leaves), 0 = none */
} SxTex;

/* a saved world, for the world viewer */
#define SX_WORLD_LINES 6
#define SX_PLACES 4
typedef struct {
    char path[240], name[32];                   /* its folder, and what the player called it */
    char line[SX_WORLD_LINES][44];              /* what to say about it; "" = no more. Filled by world_open */
    struct { char name[16]; int32_t x, z; } place[SX_PLACES];   /* places to go to, the first where the map opens */
    int places;
} SxWorld;

/* ---- playing the same moves again (replays and the bug button) ----
 * A step is one tick of the game with what the player did in it, in the game's own words (SimIn, ow_input), not buttons, so
 * new menus or controls never spoil a recording. Facts are what a player would notice, looked at once a second */
#define SX_FACTS 16
#define SX_STEP_MAX 32                /* bytes in one step, at most (ow-core's OW_FRAME_MAX) */
#define SX_EXTRA 64
enum { SX_NUMBER, SX_FINE, SX_SAME };  /* a fact: a plain number; 4096ths, shown to a tenth; a check number, only same or not */
typedef struct { const char *name; int kind; } SxFact;
enum { SX_PLAIN, SX_TAKE, SX_GIVE };  /* the player plays; the same, and the steps are written down; recorded steps play */
enum { SX_GO_ON, SX_LOAD };

/* ---- jump to a scene: rows of choices, each with its options */
#define SX_CHOICES 8
typedef struct { const char *name; const char *const *option; } SxChoice;   /* option ends with NULL */

/* ---- numbers that can be changed while the game runs (live tuning and the data tables). A table has rows (creatures, blocks)
 * and columns (health, speed). Values are the game's own whole numbers; a column says how to show them: v * mul / div with
 * so many places, then the unit. Studio-X takes what a game starts with as normal */
#define SX_TABLES 8
#define SX_COLUMNS 6
#define SX_YES_NO -1                  /* as places: 0 is no, 1 is yes */
typedef struct {
    const char *name;
    int32_t lowest, highest, step;            /* step: what - and + do */
    int32_t mul, div; int places;
    const char *unit;
} SxColumn;
/* ---- the creature viewer */
typedef struct {
    const char *name;
    int32_t wide, tall;                       /* 4096ths of a block */
    int most;                                 /* the game has at most so many at once */
    const char *const *pose;                  /* ends with NULL; the first is how it is most of the time */
} SxCreature;

typedef struct {
    const char *name, *about;                 /* about: one line under the table */
    const SxColumn *column;                   /* ends with a NULL name; NULL: a table of single numbers, each with its own cell() */
    int rows;
    const char *(*id)(int row);               /* the row's name in files: never changes from version to version, no '|' */
    const char *(*row)(int row);              /* and for people */
    const char *(*group)(int row);            /* single numbers: the heading it goes under */
    const SxColumn *(*cell)(int row, int col);
    const char *(*word)(int row, int col);    /* after the number, such as "stick"; NULL: nothing */
    int  (*get)(int row, int col, int32_t *v);    /* 0: this row has no such number */
    void (*set)(int row, int col, int32_t v);     /* from the next tick on */
} SxTable;

/* What a game tells Studio-X about itself, in studio/games/<game>/game.c. Anything it doesn't have stays NULL or 0 and
 * the app leaves that part out */
typedef struct {
    const char *name, *version, *about;         /* about: for the game picker, at most 38 letters */
    int  cover;                                 /* the picker's picture: 0 = the title screen, else this many frames into the
                                                 * first stress scene */
    int  (*meter)(int i, SxMeter *m);           /* the game's own meters, 0 past the last */
    int  (*tex_count)(void);                    /* its pictures */
    int  (*tex_get)(int i, SxTex *t);           /* 0 = no such picture */
    /* the stress test: heavy scenes, driven through the buttons or by changing the game between frames. scene is called
     * before each frame with that frame's number, from 0, and fills in the buttons. It gives 0 when the scene is over, 1
     * while it is being set up (not counted), 2 for a frame to measure. Scene -1 gets from the title into the game. These run on a copy with a scratch SD card, never on the player's worlds */
    const char *const *scene_names;             /* ends with NULL */
    int  (*scene)(int i, int frame, SxInput *in);
    /* saved worlds. Nothing can be written while these run: the stand-in DSi refuses the game's own file writes too */
    int  (*world_list)(const char *sd, int i, SxWorld *w);   /* path and name of world i; 0 past the last */
    int  (*world_open)(const char *path, SxWorld *w);        /* 1 = open */
    int  (*world_tile)(int32_t tx, int32_t tz, uint16_t px[256]);   /* 16 x 16 blocks from above, x across, z down; RGB555.
                                                              * 2 = something here was changed and saved, 1 = as made, 0 none */
    void (*world_close)(void);
    /* replays. The game's file calls sx_took() after each tick, or takes the tick from sx_next() (nds/sx_play.c) */
    int  step_bytes, steps_a_second;
    const SxFact *facts;                        /* ends with a NULL name, at most SX_FACTS */
    void (*look)(int32_t v[SX_FACTS]);          /* the facts now */
    int  (*run)(const uint8_t *step);           /* one recorded step, now, loading whatever it needs: 1 = done, 0 = could not */
    int  (*into)(int frame, SxInput *in);       /* from the title into the game, by the buttons: 1 = on its way, 0 = there */
    int  (*busy)(void);                         /* 1: a bad moment to save and go on (digging, a chest open) */
    /* saves the game now and gives the folder that holds it, NULL if it can't; extra: what a save doesn't keep */
    const char *(*save_now)(uint8_t extra[SX_EXTRA]);
    /* the state kept in a copy of that folder. SX_GO_ON: the game that just saved it goes on from exactly what was saved, so
     * playing it again starts the same (dir is only read). SX_LOAD: a scratch copy becomes that game; dir is its own to write in */
    int  (*start_from)(const char *dir, const uint8_t extra[SX_EXTRA], int how);
    /* scenes, on a scratch copy only: the choices (ends with a NULL name), called before each frame until it gives 0 (there)
     * or -1 (not in this version), and whether it came out as picked */
    const SxChoice *(*choices)(void);
    int  (*place)(const int *pick, int frame, SxInput *in);
    int  (*place_right)(const int *pick, char *why, int n);
    const char *const *ready;                   /* ready-made scenes, "Name|Place=Desert|Time=Noon": first options for the rest */
    const SxTable *tables;                      /* ends with a NULL name, at most SX_TABLES */
    int  (*creature)(int i, SxCreature *c);     /* its creatures; 0 past the last */
    /* on a scratch copy only, before each frame: creature i in a pose, turned (65536 is all the way round), seen from so far away
     * (4096ths of a block), on an empty stage where nothing moves by itself. -1: nobody. -2 - i: nobody, seen as i is. 1 while it is
     * getting there (in: the buttons for that), 0 there */
    int  (*show)(int i, int pose, int32_t turn, int32_t away, int frame, SxInput *in);
    void (*eye)(int32_t v[2], int set);         /* which way the player looks now, in the game's own units: a PC version that follows
                                                 * the DSi's gets it every frame, as steps are only 20 a second or so */
} SxGameInfo;

typedef struct {
    int abi;
    const SxGameInfo *info;
    /* starts the game: sd is the folder that stands in for the SD card, at most 7 letters with its '/'; seed 0 = random.
     * io is SX_IO_BYTES at address 0x04000000, where the DSi's registers are; games share it, each keeping its own values */
    int  (*start)(const char *sd, uint32_t seed, void *io);
    void (*step)(const SxInput *in);            /* runs the game up to its next picture (a 60th of a second) */
    void (*stop)(void);
    const uint16_t *top, *bottom;               /* 256 x 192, RGB555 */
    const SxStats *stats;
    int  (*audio)(int16_t *out, int n);         /* takes up to n waiting samples, mono, SX_AUDIO_RATE; gives how many */
    /* the info's calls, with file writing shut off where it must be */
    int  (*world_list)(const char *sd, int i, SxWorld *w);
    int  (*world_open)(const char *path, SxWorld *w);
    int  (*world_tile)(int32_t tx, int32_t tz, uint16_t px[256]);
    void (*world_close)(void);
    int  (*start_from)(const char *dir, const uint8_t extra[SX_EXTRA], int how);
    /* recorded steps (nds/sx_play.c) */
    void (*listen)(int mode);                   /* SX_PLAIN, SX_TAKE or SX_GIVE; forgets steps and facts not yet taken */
    int  (*take)(uint8_t *out, int max);        /* SX_TAKE: up to max steps done since the last call, oldest first */
    int  (*take_facts)(int32_t *out, int max);  /* up to max rows of SX_FACTS; the first is the start, then one a second */
    int  (*broke)(void);                        /* 1: the steps do not follow on (another world, too many waiting) */
    int  (*give)(const uint8_t *step, int now); /* SX_GIVE: now: run it (1, or 0 if it can't). Else it waits for the game's own next tick; 0 = full */
    uint32_t (*done)(void);                     /* steps done since listen */
    /* the game's PC front end (a library named like the DSi's with -pc after it): its window's picture, RGB555. It has no top,
     * bottom or audio, touch is the mouse on this picture, and the DSi's limits don't count. NULL: this is the DSi's */
    const uint16_t *wide;
} SxGame;

typedef const SxGame *(*SxGameFn)(void);
#ifdef _WIN32
#define SX_EXPORT __declspec(dllexport)
#else
#define SX_EXPORT __attribute__((visibility("default")))
#endif
#endif
