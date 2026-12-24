/* A game's numbers as they are now, beside what the game started with: which were changed, and lists of changes as files.
 * Everything goes by name, so a list made in one version works in the next. Nothing here draws or knows any one game.
 * SPDX-License-Identifier: MIT */
#ifndef SX_NUMBERS_H
#define SX_NUMBERS_H
#include <stddef.h>
#include "../sx_api.h"

#define KEY_LEN 120                           /* "Creatures|zombie|Health" */
typedef struct {
    const SxGame *g;
    const SxTable *t;
    int tables, cells, changed;
    int at[SX_TABLES], cols[SX_TABLES];       /* a table's first cell, and how many columns it has */
    int32_t *normal, *now;
    uint8_t *have;                            /* 1: there is a number there */
} Numbers;
/* reads what g has as normal: right after it opened, before anything is changed. 1 = it has some */
int  numbers_open(Numbers *n, const SxGame *g);
void numbers_close(Numbers *n);
void numbers_give(const Numbers *n, const SxGame *g);    /* another copy of the same library gets them all as they are now */
int  numbers_has(const Numbers *n, int t, int r, int c);
int32_t numbers_get(const Numbers *n, int t, int r, int c);
int32_t numbers_normal(const Numbers *n, int t, int r, int c);
int  numbers_changed(const Numbers *n, int t, int r, int c);
int  numbers_set(Numbers *n, int t, int r, int c, int32_t v);    /* kept inside its range. 1 = it is another number now */
void numbers_reset(Numbers *n);               /* all back to normal */
const SxColumn *numbers_cell(const Numbers *n, int t, int r, int c);
void numbers_text(const SxColumn *q, int32_t v, char *b, size_t max);    /* as shown, without its unit */
int  numbers_parse(const SxColumn *q, const char *text, int32_t *v);     /* typed as shown. 0 = not a number */

/* by name */
void numbers_key(const Numbers *n, int t, int r, int c, char key[KEY_LEN]);
int  numbers_find(const Numbers *n, const char *key, int *t, int *r, int *c);
int  numbers_set_key(Numbers *n, const char *key, int32_t v);            /* 0: no such number here */
int  numbers_next(const Numbers *n, int *i, int *t, int *r, int *c);     /* the changed ones in turn, from i 0; 0 past the last */

/* a file of changes: a line each that says it in words, and holds the game's own values. 1 = written */
int  numbers_write(const Numbers *n, const char *path, const char *date);
void numbers_line(const Numbers *n, int t, int r, int c, char *b, size_t max);   /* "Zombie, Health: 30, was 10 hearts" */
/* makes those changes too. Gives how many, -1 if it is not such a file or not for this game (which: its name) */
int  numbers_read(Numbers *n, const char *path, int *missing, char which[32]);
#endif
