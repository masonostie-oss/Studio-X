/* See numbers.h. SPDX-License-Identifier: MIT */
#include "numbers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEAD "Studio-X numbers"

static int cell_at(const Numbers *n, int t, int r, int c) { return n->at[t] + r * n->cols[t] + c; }
void numbers_close(Numbers *n)
{
    free(n->normal);
    free(n->now);
    free(n->have);
    memset(n, 0, sizeof(*n));
}
int numbers_open(Numbers *n, const SxGame *g)
{
    int t, r, c;
    numbers_close(n);
    if (!g || !g->info->tables) return 0;
    n->g = g;
    n->t = g->info->tables;
    for (t = 0; t < SX_TABLES && n->t[t].name; t++) {
        n->at[t] = n->cells;
        n->cols[t] = 1;
        if (n->t[t].column) for (c = 0; c < SX_COLUMNS && n->t[t].column[c].name; c++) n->cols[t] = c + 1;
        n->cells += n->t[t].rows * n->cols[t];
    }
    n->tables = t;
    n->normal = (int32_t *)calloc((size_t)n->cells + 1, sizeof(int32_t));
    n->now = (int32_t *)calloc((size_t)n->cells + 1, sizeof(int32_t));
    n->have = (uint8_t *)calloc((size_t)n->cells + 1, 1);
    if (!n->normal || !n->now || !n->have) { numbers_close(n); return 0; }
    for (t = 0; t < n->tables; t++) for (r = 0; r < n->t[t].rows; r++) for (c = 0; c < n->cols[t]; c++) {
        int i = cell_at(n, t, r, c);
        int32_t v = 0;
        n->have[i] = n->t[t].get(r, c, &v) != 0;
        n->normal[i] = n->now[i] = v;
    }
    return n->tables > 0;
}
void numbers_give(const Numbers *n, const SxGame *g)
{
    int t, r, c;
    for (t = 0; t < n->tables; t++) for (r = 0; r < n->t[t].rows; r++) for (c = 0; c < n->cols[t]; c++) {
        int i = cell_at(n, t, r, c);
        int32_t v;
        if (n->have[i] && g->info->tables[t].get(r, c, &v) && v != n->now[i]) g->info->tables[t].set(r, c, n->now[i]);
    }
}
int numbers_has(const Numbers *n, int t, int r, int c) { return n->have[cell_at(n, t, r, c)]; }
int32_t numbers_get(const Numbers *n, int t, int r, int c) { return n->now[cell_at(n, t, r, c)]; }
int32_t numbers_normal(const Numbers *n, int t, int r, int c) { return n->normal[cell_at(n, t, r, c)]; }
int numbers_changed(const Numbers *n, int t, int r, int c) { int i = cell_at(n, t, r, c); return n->now[i] != n->normal[i]; }
const SxColumn *numbers_cell(const Numbers *n, int t, int r, int c) { return n->t[t].column ? &n->t[t].column[c] : n->t[t].cell(r, c); }
int numbers_set(Numbers *n, int t, int r, int c, int32_t v)
{
    const SxColumn *q = numbers_cell(n, t, r, c);
    int i = cell_at(n, t, r, c);
    if (!n->have[i]) return 0;
    if (v != n->normal[i]) v = v < q->lowest ? q->lowest : v > q->highest ? q->highest : v;
    if (v == n->now[i]) return 0;
    n->changed += (v != n->normal[i]) - (n->now[i] != n->normal[i]);
    n->now[i] = v;
    n->g->info->tables[t].set(r, c, v);
    return 1;
}
int numbers_next(const Numbers *n, int *i, int *t, int *r, int *c)
{
    for (; *i < n->cells; ++*i) {
        if (n->now[*i] == n->normal[*i]) continue;
        for (*t = n->tables - 1; n->at[*t] > *i; --*t) ;
        *r = (*i - n->at[*t]) / n->cols[*t];
        *c = (*i - n->at[*t]) % n->cols[*t];
        ++*i;
        return 1;
    }
    return 0;
}
void numbers_reset(Numbers *n)
{
    int i = 0, t, r, c;
    while (numbers_next(n, &i, &t, &r, &c)) numbers_set(n, t, r, c, numbers_normal(n, t, r, c));
}

/* ---------------------------------------------------------------- as text */
void numbers_text(const SxColumn *q, int32_t v, char *b, size_t max)
{
    if (q->places == SX_YES_NO) snprintf(b, max, "%s", v ? "yes" : "no");
    else snprintf(b, max, "%.*f", q->places, (double)v * q->mul / q->div);
}
int numbers_parse(const SxColumn *q, const char *text, int32_t *v)
{
    char *e;
    double d;
    if (q->places == SX_YES_NO && (text[0] == 'y' || text[0] == 'Y' || text[0] == 'n' || text[0] == 'N')) { *v = text[0] == 'y' || text[0] == 'Y'; return 1; }
    d = strtod(text, &e);
    if (e == text) return 0;
    d = d * q->div / q->mul;
    *v = d < -1e9 ? -1000000000 : d > 1e9 ? 1000000000 : (int32_t)(d < 0 ? d - 0.5 : d + 0.5);
    return 1;
}
void numbers_key(const Numbers *n, int t, int r, int c, char key[KEY_LEN])
{
    snprintf(key, KEY_LEN, "%.24s|%.64s|%.24s", n->t[t].name, n->t[t].id(r), n->t[t].column ? n->t[t].column[c].name : "value");
}
int numbers_find(const Numbers *n, const char *key, int *t, int *r, int *c)
{
    char have[KEY_LEN];
    for (*t = 0; *t < n->tables; ++*t) {
        size_t k = strlen(n->t[*t].name);
        if (strncmp(key, n->t[*t].name, k) || key[k] != '|') continue;
        for (*r = 0; *r < n->t[*t].rows; ++*r) for (*c = 0; *c < n->cols[*t]; ++*c) {
            numbers_key(n, *t, *r, *c, have);
            if (!strcmp(have, key)) return numbers_has(n, *t, *r, *c);
        }
    }
    return 0;
}
int numbers_set_key(Numbers *n, const char *key, int32_t v)
{
    int t, r, c;
    if (!numbers_find(n, key, &t, &r, &c)) return 0;
    numbers_set(n, t, r, c, v);
    return 1;
}
void numbers_line(const Numbers *n, int t, int r, int c, char *b, size_t max)
{
    const SxColumn *q = numbers_cell(n, t, r, c);
    char now[24], was[24], word[40] = "";
    numbers_text(q, numbers_get(n, t, r, c), now, sizeof(now));
    numbers_text(q, numbers_normal(n, t, r, c), was, sizeof(was));
    if (n->t[t].word && n->t[t].word(r, c)) snprintf(word, sizeof(word), " %.36s", n->t[t].word(r, c));
    else if (q->unit[0]) snprintf(word, sizeof(word), "%s%.36s", q->unit[0] == '%' ? "" : " ", q->unit);
    if (n->t[t].column) snprintf(b, max, "%.60s, %s: %s%s, was %s", n->t[t].row(r), q->name, now, word, was);
    else snprintf(b, max, "%s: %s%s, was %s", q->name, now, word, was);
}
int numbers_write(const Numbers *n, const char *path, const char *date)
{
    FILE *f = fopen(path, "wb");
    char key[KEY_LEN], b[200];
    int i = 0, t, r, c, ok;
    if (!f) return 0;
    fprintf(f, HEAD "\r\nGame: %s\r\nVersion: %s\r\nDate: %s\r\nChanged: %d\r\n\r\n", n->g->info->name, n->g->info->version, date, n->changed);
    fprintf(f, "To put these into the game, send this file in our chat. To use them again, drop it on\r\nStudio-X's window.\r\n\r\n");
    while (numbers_next(n, &i, &t, &r, &c)) {
        numbers_key(n, t, r, c, key);
        numbers_line(n, t, r, c, b, sizeof(b));
        fprintf(f, "%s\r\n    %s|%d|%d\r\n", b, key, (int)numbers_get(n, t, r, c), (int)numbers_normal(n, t, r, c));
    }
    ok = !ferror(f);
    return !fclose(f) && ok;
}
int numbers_read(Numbers *n, const char *path, int *missing, char which[32])
{
    FILE *f = fopen(path, "rb");
    char line[300], *e, *a;
    int got = 0;
    *missing = 0;
    which[0] = 0;
    if (!f) return -1;
    if (!fgets(line, sizeof(line), f) || strncmp(line, HEAD, sizeof(HEAD) - 1)) { fclose(f); return -1; }
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "Game: ", 6)) {
            snprintf(which, 32, "%.31s", line + 6);
            if (!n->g || strcmp(which, n->g->info->name)) { fclose(f); return -1; }
        }
        if (strncmp(line, "    ", 4) || !(e = strrchr(line, '|'))) continue;
        *e = 0;                                           /* what it was there: only for reading */
        if (!(e = strrchr(line, '|'))) continue;
        *e++ = 0;
        for (a = line; *a == ' '; a++) ;
        if (numbers_set_key(n, a, (int32_t)strtol(e, NULL, 10))) got++;
        else ++*missing;
    }
    fclose(f);
    return got;
}
