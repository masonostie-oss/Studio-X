/* The numbers: how the game plays as sliders beside it, and its creatures, blocks, items and recipes as tables, all changed
 * while it runs. Save writes what was changed to a file; the game itself is never touched. What there is to change comes
 * from the game. See studio.h. SPDX-License-Identifier: MIT */
#include "studio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUMBER_DIR "numbers"
#define X0 (PANEL_X + 10)
#define W (PANEL_W - 20)
#define LIST_Y (TOP_Y + 66)
#define ROW_H 18
#define NAME_W 172
#define EDIT_H 56                             /* the picked cell's slider, under a table */
#define FOOT_Y (TOP_Y + BODY_H - 40)

static int lower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int holds(const char *t, const char *what)
{
    for (; *t; t++) {
        int i = 0;
        while (what[i] && lower(t[i]) == lower(what[i])) i++;
        if (!what[i]) return 1;
    }
    return !what[0];
}

/* ---------------------------------------------------------------- files of changes */
int tune_save(Studio *s, const char *mark)
{
    char when[32], path[120], b[96];
    if (!s->nums.changed) return 0;
    s->host->stamp(when, sizeof(when));
    fs_make(NUMBER_DIR);
    snprintf(path, sizeof(path), NUMBER_DIR "/%.20s %.12s %.20s%.20s.txt", s->nums.g->info->name, s->nums.g->info->version, when, mark);
    if (!numbers_write(&s->nums, path, when)) { studio_say(s, "Could not write in the numbers folder."); return 0; }
    s->nums_kept = 1;
    snprintf(b, sizeof(b), "Saved %d change%s: %.60s", s->nums.changed, s->nums.changed == 1 ? "" : "s", path);
    studio_say(s, b);
    if (!mark[0] && s->host->show) s->host->show(path);
    return 1;
}
void tune_keep(Studio *s) { if (s->nums.changed && !s->nums_kept) tune_save(s, " kept"); }

/* every number a file changed tells the tape, so a replay being recorded plays back the same */
static void tell_all(Studio *s)
{
    int i = 0, t, r, c;
    char key[KEY_LEN];
    while (numbers_next(&s->nums, &i, &t, &r, &c)) {
        numbers_key(&s->nums, t, r, c, key);
        tape_number(&s->tape, key, numbers_get(&s->nums, t, r, c));
    }
}
static void change(Studio *s, int t, int r, int c, int32_t v)
{
    char key[KEY_LEN];
    if (!numbers_set(&s->nums, t, r, c, v)) return;
    s->nums_kept = 0;
    numbers_key(&s->nums, t, r, c, key);
    tape_number(&s->tape, key, numbers_get(&s->nums, t, r, c));
}
static void all_back(Studio *s)
{
    int i = 0, t, r, c;
    while (numbers_next(&s->nums, &i, &t, &r, &c)) change(s, t, r, c, numbers_normal(&s->nums, t, r, c));
}
static int take_file(Studio *s, const char *path)
{
    char which[32], b[96];
    int missing, got = numbers_read(&s->nums, path, &missing, which), i;
    if (got < 0 && which[0]) {
        for (i = 0; i < s->host->n && strcmp(s->host->g[i].name, which); i++) ;
        if (i == s->host->n || !studio_open(s, i)) { snprintf(b, sizeof(b), "Those numbers are for %.31s, which isn't here.", which); studio_say(s, b); return 1; }
        got = numbers_read(&s->nums, path, &missing, which);
    }
    if (got < 0) return 0;
    tell_all(s);
    s->nums_kept = 1;
    if (missing) snprintf(b, sizeof(b), "%d changes taken. %d aren't in this version.", got, missing);
    else snprintf(b, sizeof(b), "%d change%s taken from the file.", got, got == 1 ? "" : "s");
    studio_say(s, b);
    return 1;
}
int tune_drop(Studio *s, const char *path)
{
    size_t n = strlen(path);
    if (n < 5 || (strcmp(path + n - 4, ".txt") && strcmp(path + n - 4, ".TXT")) || !take_file(s, path)) return 0;
    s->tab = TAB_NUMBERS;
    return 1;
}
/* the newest file of this game's */
static void bring_back(Studio *s)
{
    char name[128], best[128] = "", path[200];
    const char *stamp, *top = "";
    int i;
    size_t k = strlen(s->game->info->name);
    for (i = 0; fs_list(NUMBER_DIR, 0, i, name, sizeof(name)); i++) {
        if (strncmp(name, s->game->info->name, k) || name[k] != ' ' || !(stamp = strchr(name + k + 1, ' '))) continue;
        if (strcmp(stamp, top) <= 0) continue;
        strcpy(best, name);
        top = strchr(best + k + 1, ' ');
    }
    snprintf(path, sizeof(path), NUMBER_DIR "/%s", best);
    if (!best[0] || !take_file(s, path)) studio_say(s, "There is no saved list for this game yet.");
}

/* ---------------------------------------------------------------- the rows that show */
static const Studio *sorting;
static int order(const void *a, const void *b)
{
    const Studio *s = sorting;
    const Numbers *n = &s->nums;
    int x = *(const int16_t *)a, y = *(const int16_t *)b, c = s->num_sort - 1, d, hx, hy;
    int32_t u, v;
    if (c < 0) return x - y;
    if (c == SX_COLUMNS) d = strcmp(n->t[s->num_table].id(x), n->t[s->num_table].id(y));
    else {
        hx = numbers_has(n, s->num_table, x, c); hy = numbers_has(n, s->num_table, y, c);
        if (hx != hy) return hy - hx;                     /* those without one always last */
        u = numbers_get(n, s->num_table, x, c); v = numbers_get(n, s->num_table, y, c);
        d = u < v ? -1 : u > v;
    }
    if (!d) return x - y;
    return s->num_down ? -d : d;
}
static void list_rows(Studio *s)
{
    const Numbers *n = &s->nums;
    const SxTable *t = &n->t[s->num_table];
    int r, c;
    s->num_listed = 0;
    for (r = 0; r < t->rows && s->num_listed < 1024; r++) {
        int ch = 0, any = 0;
        for (c = 0; c < n->cols[s->num_table]; c++) { any |= numbers_has(n, s->num_table, r, c); ch |= numbers_changed(n, s->num_table, r, c); }
        if (!any || (s->num_only && !ch)) continue;
        if (!holds(t->row(r), s->find) && !(t->group && holds(t->group(r), s->find))) continue;
        s->num_list[s->num_listed++] = (int16_t)r;
    }
    sorting = s;
    if (s->num_sort) qsort(s->num_list, (size_t)s->num_listed, sizeof(int16_t), order);
}

/* ---------------------------------------------------------------- the pieces of the screen */
/* a bar to drag, with a tick where normal is. Gives the value */
static int32_t slider(Studio *s, OwCanvas *c, int x, int y, int w, const SxColumn *q, int32_t v, int32_t normal)
{
    OwUi *u = &s->ui;
    int64_t span = (int64_t)q->highest - q->lowest;
    int in = w - 8, at, tick;
    if (u->in.ptr_down && !u->swallow && ow_ui_inside(u->press_x, u->press_y, x, y, w, 16)) {
        int64_t p = u->last_x - x - 4;
        int32_t got;
        p = p < 0 ? 0 : p > in ? in : p;
        got = (int32_t)(q->lowest + (p * span + in / 2) / in);
        if (q->step > 1) got = q->lowest + (got - q->lowest + q->step / 2) / q->step * q->step;
        at = (int)((int64_t)(normal - q->lowest) * in / (span ? span : 1));
        if (p >= at - 1 && p <= at + 1) got = normal;     /* it holds on to normal */
        u->drag_owned = 1;
        if (u->last_x != u->press_x || v == normal || !u->was_down) v = got;
    }
    at = (int)((int64_t)(v - q->lowest) * in / (span ? span : 1));
    tick = (int)((int64_t)(normal - q->lowest) * in / (span ? span : 1));
    at = at < 0 ? 0 : at > in ? in : at;
    tick = tick < 0 ? 0 : tick > in ? in : tick;
    ow_fill(c, x, y + 6, w, 4, BACK);
    ow_fill(c, x, y + 6, at + 4, 4, v == normal ? OW_RGB(12, 14, 18) : GOOD);
    ow_fill(c, x + tick + 3, y + 3, 2, 10, DIM);
    ow_fill(c, x + at, y + 1, 8, 14, INK);
    ow_fill(c, x + at + 1, y + 2, 6, 12, v == normal ? OW_RGB(14, 16, 20) : GOOD);
    return v;
}
static void type_it(Studio *s, int r, int c)
{
    char b[24];
    s->num_row = r;
    s->num_col = c;
    numbers_text(numbers_cell(&s->nums, s->num_table, r, c), numbers_get(&s->nums, s->num_table, r, c), b, sizeof(b));
    ask(s, ASK_NUMBER, b);
}
void tune_typed(Studio *s, const char *text)
{
    int32_t v;
    if (!s->nums.tables) return;
    if (numbers_parse(numbers_cell(&s->nums, s->num_table, s->num_row, s->num_col), text, &v)) change(s, s->num_table, s->num_row, s->num_col, v);
    else studio_say(s, "That isn't a number.");
}
static void with_unit(const Studio *s, int t, int r, int c, int32_t v, char *b, size_t n)
{
    const SxColumn *q = numbers_cell(&s->nums, t, r, c);
    char a[24];
    numbers_text(q, v, a, sizeof(a));
    snprintf(b, n, "%s%s%.24s", a, q->unit[0] && q->unit[0] != '%' ? " " : "", q->unit);
}

/* one number a row, under headings, each with its own slider */
static void dials(Studio *s, OwCanvas *c, int y, int end)
{
    const Numbers *n = &s->nums;
    const SxTable *t = &n->t[s->num_table];
    const char *was = "";
    char b[64];
    int i, bar = 150, bx = X0 + 206;
    for (i = s->num_scroll; i < s->num_listed && y + ROW_H <= end; i++) {
        int r = s->num_list[i], ch = numbers_changed(n, s->num_table, r, 0), f;
        const SxColumn *q = numbers_cell(n, s->num_table, r, 0);
        const char *g = t->group ? t->group(r) : "";
        int32_t v = numbers_get(n, s->num_table, r, 0), w;
        if (!s->num_sort && strcmp(g, was)) {
            if (y + ROW_H * 2 > end) break;
            st_text(c, X0, y + 6, g, DIM);
            ow_fill(c, X0 + ow_text_w(g, 1) + 8, y + 9, W - 10 - ow_text_w(g, 1) - 8, 1, LINE);
            was = g;
            y += ROW_H;
        }
        st_text(c, X0 + 6, y + 5, q->name, ch ? INK : OW_RGB(24, 25, 27));
        w = slider(s, c, bx, y + 1, bar, q, v, numbers_normal(n, s->num_table, r, 0));
        if (w != v) change(s, s->num_table, r, 0, w);
        with_unit(s, s->num_table, r, 0, numbers_get(n, s->num_table, r, 0), b, sizeof(b));
        if (ow_ui_area(&s->ui, bx + bar + 6, y, 104, ROW_H - 1, &f)) { type_it(s, r, 0); return; }
        if (f) ow_fill(c, bx + bar + 6, y, 104, ROW_H - 1, LINE);
        st_text(c, bx + bar + 10, y + 5, b, ch ? GOOD_INK : INK);
        if (ch && ow_ui_button(&s->ui, c, X0 + W - 26, y + 1, 16, 15, "x")) change(s, s->num_table, r, 0, numbers_normal(n, s->num_table, r, 0));
        y += ROW_H;
    }
}
/* rows and columns; the picked cell's slider is under it */
static void table(Studio *s, OwCanvas *c, int y, int end)
{
    const Numbers *n = &s->nums;
    const SxTable *t = &n->t[s->num_table];
    int cols = n->cols[s->num_table], nw = t->word && cols > 3 ? 112 : NAME_W, at[SX_COLUMNS + 1], i, k, f, words = 0;
    char b[64];
    for (k = 0; k < cols; k++) words += t->word && s->num_listed && t->word(s->num_list[0], k) != NULL;
    at[0] = X0 + nw;                                      /* a column of words is wider than one of numbers */
    for (k = 0; k < cols; k++) {
        int all = W - 10 - nw, plain = words && words < cols && cols > 3 ? 50 : all / cols;
        int word = t->word && s->num_listed && t->word(s->num_list[0], k) != NULL;
        at[k + 1] = at[k] + (word && cols > 3 ? (all - plain * (cols - words)) / words : plain);
    }
    for (k = -1; k < cols; k++) {                         /* the heads sort */
        int x = k < 0 ? X0 : at[k], w = k < 0 ? nw : at[k + 1] - at[k], id = k < 0 ? SX_COLUMNS + 1 : k + 1;
        const char *head = k < 0 ? "Name" : t->column[k].name;
        if (ow_ui_area(&s->ui, x, y - 20, w - 2, 18, &f)) {
            if (s->num_sort != id) { s->num_sort = id; s->num_down = k >= 0; }
            else if (s->num_down == (k >= 0)) s->num_down = !s->num_down;
            else s->num_sort = 0;
            s->num_scroll = 0;
        }
        ow_fill(c, x, y - 20, w - 2, 18, f ? OW_RGB(12, 14, 18) : LINE);
        snprintf(b, sizeof(b), "%s%s", head, s->num_sort == id ? s->num_down ? " v" : " ^" : "");
        if (k < 0) st_text(c, x + 5, y - 15, b, s->num_sort == id ? INK : DIM);
        else st_right(c, x + w - 7, y - 15, b, s->num_sort == id ? INK : DIM);
    }
    for (i = s->num_scroll; i < s->num_listed && y + ROW_H <= end; i++, y += ROW_H) {
        int r = s->num_list[i];
        if (i & 1) ow_fill(c, X0, y, W - 12, ROW_H, OW_RGB(5, 6, 8));
        snprintf(b, sizeof(b), "%.60s", t->row(r));
        while (ow_text_w(b, 1) > nw - 8) b[strlen(b) - 1] = 0;
        st_text(c, X0 + 5, y + 5, b, r == s->num_row ? INK : OW_RGB(24, 25, 27));
        for (k = 0; k < cols; k++) {
            int x = at[k], cw = at[k + 1] - x, on = r == s->num_row && k == s->num_col, ch;
            const char *word = t->word ? t->word(r, k) : NULL;
            char a[24];
            if (!numbers_has(n, s->num_table, r, k)) { st_right(c, x + cw - 7, y + 5, "-", LINE); continue; }
            ch = numbers_changed(n, s->num_table, r, k);
            if (ow_ui_area(&s->ui, x, y, cw - 2, ROW_H - 1, &f)) {
                if (on) { type_it(s, r, k); return; }     /* again: type it */
                s->num_row = r; s->num_col = k;
            }
            if (on || f) ow_fill(c, x, y, cw - 2, ROW_H - 1, on ? OW_RGB(9, 11, 15) : LINE);
            numbers_text(&t->column[k], numbers_get(n, s->num_table, r, k), a, sizeof(a));
            snprintf(b, sizeof(b), "%s%s%.30s", a, word ? " " : "", word ? word : "");
            while (ow_text_w(b, 1) > cw - 8) b[strlen(b) - 1] = 0;
            st_right(c, x + cw - 7, y + 5, b, ch ? GOOD_INK : INK);
        }
    }
}
static void editor(Studio *s, OwCanvas *c, int y)
{
    const Numbers *n = &s->nums;
    const SxTable *t = &n->t[s->num_table];
    const SxColumn *q;
    int r = s->num_row, k = s->num_col, step;
    int32_t v, w;
    char b[128], a[48], was[24];
    ow_fill(c, X0, y, W, EDIT_H - 4, OW_RGB(6, 7, 10));
    if (r >= t->rows || k >= n->cols[s->num_table] || !numbers_has(n, s->num_table, r, k)) {
        st_text(c, X0 + 8, y + 8, "Click a number to change it. Click it again to type one.", DIM);
        st_text(c, X0 + 8, y + 22, t->about ? t->about : "", DIM);
        return;
    }
    q = &t->column[k];
    v = numbers_get(n, s->num_table, r, k);
    with_unit(s, s->num_table, r, k, v, a, sizeof(a));
    numbers_text(q, numbers_normal(n, s->num_table, r, k), was, sizeof(was));
    if (t->word && t->word(r, k)) snprintf(b, sizeof(b), "%.40s: %s %.24s", t->row(r), a, t->word(r, k));
    else snprintf(b, sizeof(b), "%.40s, %s: %s", t->row(r), q->name, a);
    st_text(c, X0 + 8, y + 7, b, INK);
    snprintf(b, sizeof(b), "normally %s", was);
    st_right(c, X0 + W - 8, y + 7, b, DIM);
    step = q->step > 0 ? q->step : 1;
    if (q->places == SX_YES_NO) {
        if (ow_ui_button_lit(&s->ui, c, X0 + 8, y + 24, 70, 20, "Yes", v != 0)) change(s, s->num_table, r, k, 1);
        if (ow_ui_button_lit(&s->ui, c, X0 + 82, y + 24, 70, 20, "No", v == 0)) change(s, s->num_table, r, k, 0);
    } else {
        w = v;
        if (ow_ui_button(&s->ui, c, X0 + 8, y + 24, 22, 20, "-")) w = v - step;
        w = slider(s, c, X0 + 36, y + 26, W - 36 - 142, q, w, numbers_normal(n, s->num_table, r, k));
        if (ow_ui_button(&s->ui, c, X0 + W - 136, y + 24, 22, 20, "+")) w = v + step;
        if (w != v) change(s, s->num_table, r, k, w);
        if (ow_ui_button(&s->ui, c, X0 + W - 108, y + 24, 44, 20, "Type")) { type_it(s, r, k); return; }
    }
    if (numbers_changed(n, s->num_table, r, k) && ow_ui_button(&s->ui, c, X0 + W - 58, y + 24, 50, 20, "Reset"))
        change(s, s->num_table, r, k, numbers_normal(n, s->num_table, r, k));
}

/* ---------------------------------------------------------------- the screen */
void tune_tab(Studio *s, const StudioInput *in, OwCanvas *c)
{
    const Numbers *n = &s->nums;
    char b[96];
    int i, x, y = TOP_Y, end, rows, k, f;
    size_t len;
    studio_keys(s, in, c);
    ow_fill(c, PANEL_X, y, PANEL_W, BODY_H, PANEL);
    if (!n->tables) {
        st_text(c, X0, y + 10, "This version has no numbers to change yet.", INK);
        st_text(c, X0, y + 26, "The game itself has to hold them in one list. Try its newest version.", DIM);
        return;
    }
    if (in->restart) { studio_restart(s); return; }
    for (i = 0, x = X0; i < n->tables; i++) {             /* which table */
        int w = ow_text_w(n->t[i].name, 1) + 16;
        if (ow_ui_button_lit(&s->ui, c, x, y + 4, w, 18, n->t[i].name, i == s->num_table) && i != s->num_table) {
            s->num_table = i;
            s->num_scroll = s->num_sort = s->num_row = s->num_col = 0;
        }
        x += w + 4;
    }
    if (ow_ui_button(&s->ui, c, X0 + W - 60, y + 4, 60, 18, s->paused ? "Go on" : "Pause")) s->paused = !s->paused;

    /* the search box: a click on it takes the keys, Enter, Esc or a click elsewhere gives them back */
    if (s->ui.released && !ow_ui_tapped(&s->ui, X0, y + 26, 190, 18)) s->finding = 0;
    if (ow_ui_area(&s->ui, X0, y + 26, 190, 18, &f)) s->finding = 1;
    if (s->finding) {
        len = strlen(s->find);
        if (in->back && len) s->find[--len] = 0;
        if (in->typed >= ' ' && in->typed < 127 && len < sizeof(s->find) - 1 && (len || in->typed != ' ')) { s->find[len++] = in->typed; s->find[len] = 0; s->num_scroll = 0; }
        if (in->enter || in->esc || (in->ptr_down && s->touching)) s->finding = 0;
    }
    ow_fill(c, X0, y + 26, 190, 18, s->finding ? OW_RGB(9, 11, 15) : BACK);
    snprintf(b, sizeof(b), "%s%s", s->find, s->finding ? "_" : "");
    st_text(c, X0 + 6, y + 31, b[0] ? b : "Search", b[0] ? INK : DIM);
    if (s->find[0] && ow_ui_button(&s->ui, c, X0 + 194, y + 26, 18, 18, "x")) s->find[0] = 0;
    snprintf(b, sizeof(b), "Changed only (%d)", n->changed);
    if (ow_ui_button_lit(&s->ui, c, X0 + W - 126, y + 26, 126, 18, b, s->num_only)) { s->num_only = !s->num_only; s->num_scroll = 0; }

    list_rows(s);
    k = !n->t[s->num_table].column;
    y = k ? LIST_Y - 18 : LIST_Y;
    end = FOOT_Y - 6 - (k ? 0 : EDIT_H);
    rows = (end - y) / ROW_H;
    if (in->ptr_x >= PANEL_X) s->num_scroll -= in->wheel * 2;
    i = s->num_listed - (k ? rows - 2 : rows);
    if (s->num_scroll > i) s->num_scroll = i;
    if (s->num_scroll < 0) s->num_scroll = 0;
    if (!s->num_listed) st_text(c, X0 + 6, y + 6, s->num_only && !n->changed ? "Nothing changed yet. Everything is as the game has it." : "Nothing by that name here.", DIM);
    else if (k) dials(s, c, y, end);
    else table(s, c, y, end);
    if (s->ask) return;
    if (s->num_listed > rows) {                           /* where in the list */
        int h = (end - y) * rows / s->num_listed, at;
        h = h < 12 ? 12 : h;
        at = (end - y - h) * s->num_scroll / (i > 0 ? i : 1);
        ow_fill(c, X0 + W - 6, y, 4, end - y, BACK);
        ow_fill(c, X0 + W - 6, y + at, 4, h, OW_RGB(12, 14, 18));
        if (s->ui.in.ptr_down && ow_ui_inside(s->ui.press_x, s->ui.press_y, X0 + W - 9, y, 11, end - y)) {
            s->num_scroll = (s->ui.last_y - y - h / 2) * (i > 0 ? i : 1) / (end - y - h > 0 ? end - y - h : 1);
            s->ui.drag_owned = 1;
        }
    }
    if (!k) { editor(s, c, end + 4); if (s->ask) return; }

    y = FOOT_Y;
    ow_fill(c, X0, y - 4, W, 1, LINE);
    if (ow_ui_button_lit(&s->ui, c, X0, y, 150, 20, "Save your changes", n->changed && !s->nums_kept)) {
        if (n->changed) tune_save(s, ""); else studio_say(s, "Nothing changed yet, so there is nothing to save.");
    }
    if (ow_ui_button(&s->ui, c, X0 + 156, y, 150, 20, "Bring back the last")) bring_back(s);
    if (n->changed && ow_ui_button(&s->ui, c, X0 + W - 110, y, 110, 20, "All to normal")) all_back(s);
    st_text(c, X0, y + 27, "It changes the game while it runs here. The game's own files stay as they are.", DIM);
}
