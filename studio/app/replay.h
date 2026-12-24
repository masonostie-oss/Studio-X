/* Replays: a stretch of play kept as the world it began in and every step the player made, so any version of the game can
 * play it again. Long ones are cut into pieces of about half a minute, each starting from its own saved world: a change in
 * one never spoils the rest, and a version is checked on worlds as old players have them. What is compared is what a player
 * would notice (SxFact), once a second. Nothing here draws or knows any one game. SPDX-License-Identifier: MIT */
#ifndef SX_REPLAY_H
#define SX_REPLAY_H
#include "../sx_api.h"
#include "files.h"
#include "numbers.h"

#define PIECES_MAX 100
#define TAPE_KEEP 3                           /* finished pieces kept for the bug button: at least the last minute */
#define TAPE_DIR "sxlast"
#define REPLAY_DIR "replays"
typedef int32_t FactRow[SX_FACTS];
/* a number that was not as the game has it: set before the step at. The piece's first ones are at 0 */
typedef struct { int at; int32_t v; char key[KEY_LEN]; } NumberAt;

typedef struct {
    uint8_t extra[SX_EXTRA];
    uint8_t *step;                            /* steps of step_bytes each */
    int steps, step_room, step_bytes, rate;
    FactRow *fact;                            /* one at the start, then one a second */
    int facts, fact_room;
    char name[SX_FACTS][28];                  /* of the facts, as the version that wrote them has them */
    int names;
    NumberAt *number;
    int numbers, number_room;
} Piece;
void piece_free(Piece *p);
int  piece_load(Piece *p, const char *dir);   /* from a piece's folder; 1 = good */

typedef struct {
    char dir[96];                             /* its folder */
    char name[40], game[32], version[20];     /* recorded in */
    char base[20];                            /* what a check compares with is from this version */
    char note[120], date[24];
    int pieces, seconds, len[PIECES_MAX];     /* len: each piece's seconds */
} Replay;
int  replay_read(Replay *r, const char *dir);
int  replay_write(const Replay *r);

/* ---- recording: always on while a game plays, for the bug button; a replay keeps the pieces from its start on */
typedef struct {
    const SxGame *g;
    int on, wait;                             /* a piece is being recorded; frames until the next try to start one */
    int at, kept;                             /* the piece's number in the ring, and how many finished ones are behind it */
    Piece p[TAPE_KEEP + 1];
    int gap;                                  /* seconds a piece should have */
    int too_big;                              /* the world is too big to copy every half minute */
    int want, recording;                      /* a replay should start as soon as it can; one is running */
    Replay r;
    uint32_t (*us)(void);
    const Numbers *nums;                      /* the player's changed numbers go into every piece; NULL: none */
    int cuts, hold;                           /* pieces begun so far; hold: none is ended unless it has to be (the PC version follows it) */
} Tape;
void tape_open(Tape *t, const SxGame *g, uint32_t (*us)(void));    /* another game, or a fresh start; g NULL: none */
void tape_frame(Tape *t);                     /* after each of the game's frames */
void tape_number(Tape *t, const char *key, int32_t v);    /* one was changed just now */
int  tape_can(const SxGame *g);               /* this game can be recorded */
void tape_record(Tape *t, const char *date);
int  tape_seconds(const Tape *t);             /* of the replay being recorded */
int  tape_stop(Tape *t);                      /* ends the replay: its seconds, 0 = there was nothing to keep, -1 = could not be written */
/* the last minute or so, as a replay in the folder dir (which must not be there yet). 1 = written */
int  tape_last(Tape *t, const char *dir, const char *name, const char *date, const char *note);

/* ---- playing one */
typedef struct {
    const SxGame *g;
    char card[16];                            /* the game's own scratch SD card */
    Replay r;
    Piece p;
    int stage;                                /* 0 getting into the game, 1 in it, -1 it can't */
    int frame, piece, loads;
    Numbers nums;                             /* this copy's, and the next of the piece's to set */
    int next_number, lacks;                   /* lacks: this many are not in this version */
    const Numbers *mine;                      /* the player's changes on top, to see what they do; NULL: only the piece's own */
    char why[80];
} Player;
void player_start(Player *q, const SxGame *g, const char *card, const Replay *r, const Numbers *mine);
int  player_enter(Player *q);                 /* a frame of getting in: 1 = there, 0 = not yet, -1 = it can't, with why */
int  player_piece(Player *q, int piece);      /* loads a piece and its world: 1, or 0 with why */
int  player_world(Player *q, const char *dir);           /* its world, from a copy at dir that it may write in, for the piece in q->p: 1, or 0 with why */
int  player_step(Player *q, int step);        /* plays a step now: 1, or 0: the game never took it, or it stopped (why) */
int  player_waits(const Player *q, int step);    /* 1: a number changes right before this step */
void player_numbers(Player *q, int step);     /* sets those due by it */
void player_free(Player *q);

typedef struct { int fact, kind, piece, second; int32_t was, is; } Differ;
enum { CHECK_GOING, CHECK_SAME, CHECK_CHANGED, CHECK_BROKE, CHECK_CANT };
typedef struct {
    Player q;
    int state, step, row;
    int map[SX_FACTS];                        /* recorded fact -> this version's, -1: it has none by that name */
    Differ d[SX_FACTS];                       /* the first second each fact differs at */
    int nd, first_piece, first_second;        /* where to look first */
    int broke_piece, broke_second;
    FactRow *now;                             /* this version's facts, all pieces, to take over as the new right answer */
    int rows, room, of_piece[PIECES_MAX];
    int done_seconds;
} Check;
void check_start(Check *k, const SxGame *g, const char *card, const Replay *r, const Numbers *mine);
void check_work(Check *k, uint32_t (*us)(void), uint32_t budget);   /* for so many microseconds */
void check_line(const Check *k, char *b, size_t n);     /* the result in one line */
void differ_line(const Check *k, int i, char *b, size_t n);
int  check_accept(Check *k);                  /* its facts become what later checks compare with. 1 = written */
void check_free(Check *k);
void replay_clock(char *b, size_t n, int piece, int second, const Replay *r);   /* m:ss into the whole replay */
int  replay_second(const Replay *r, int piece, int second);
#endif
