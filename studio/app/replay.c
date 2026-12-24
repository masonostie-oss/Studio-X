/* See replay.h. A replay's folder: info.txt, then a folder a piece (00, 01, ...) with world/, moves.orp, facts.txt
 * and, if the player had changed any of the game's numbers, numbers.txt.
 * SPDX-License-Identifier: MIT */
#include "replay.h"
#include "ow_bytes.h"
#include "ow_kv.h"
#include "ow_replay.h"
#include <stdlib.h>
#include <string.h>

#define MOVES_HEAD (8 + SX_EXTRA)
#define WORLD_MOST (64u * 1024 * 1024)        /* a bigger world is not copied every half minute */
#define PIECE_GAP 30

/* ---------------------------------------------------------------- a piece */
void piece_free(Piece *p)
{
    free(p->step);
    free(p->fact);
    free(p->number);
    memset(p, 0, sizeof(*p));
}
static void piece_clear(Piece *p, const SxGameInfo *info)
{
    int i;
    p->steps = p->facts = p->names = p->numbers = 0;
    p->step_bytes = info->step_bytes;
    p->rate = info->steps_a_second;
    for (i = 0; i < SX_FACTS && info->facts[i].name; i++) snprintf(p->name[p->names++], sizeof(p->name[0]), "%s", info->facts[i].name);
}
static int grow(void **q, int *room, int want, size_t each)
{
    void *n;
    int m = *room;
    if (want <= m) return 1;
    while (m < want) m = m * 2 + 256;
    if (!(n = realloc(*q, (size_t)m * each))) return 0;
    *q = n;
    *room = m;
    return 1;
}
static int add_steps(Piece *p, const uint8_t *s, int n)
{
    int room = p->step_room;
    if (!grow((void **)&p->step, &room, (p->steps + n) * p->step_bytes, 1)) return 0;
    p->step_room = room;
    memcpy(p->step + p->steps * p->step_bytes, s, (size_t)(n * p->step_bytes));
    p->steps += n;
    return 1;
}
static int add_fact(Piece *p, const FactRow v)
{
    if (!grow((void **)&p->fact, &p->fact_room, p->facts + 1, sizeof(FactRow))) return 0;
    memcpy(p->fact[p->facts++], v, sizeof(FactRow));
    return 1;
}
static int add_number(Piece *p, int at, const char *key, int32_t v)
{
    NumberAt *q = p->numbers ? &p->number[p->numbers - 1] : NULL;
    if (!q || q->at != at || strcmp(q->key, key)) {       /* a slider being dragged: once a step is enough */
        if (!grow((void **)&p->number, &p->number_room, p->numbers + 1, sizeof(NumberAt))) return 0;
        q = &p->number[p->numbers++];
        q->at = at;
        snprintf(q->key, sizeof(q->key), "%s", key);
    }
    q->v = v;
    return 1;
}
static int write_numbers(const Piece *p, const char *dir)
{
    char path[FS_PATH];
    FILE *f;
    int i;
    if (!p->numbers) return 1;
    snprintf(path, sizeof(path), "%.380s/numbers.txt", dir);
    if (!(f = fopen(path, "wb"))) return 0;
    for (i = 0; i < p->numbers; i++) fprintf(f, "%d %d %s\n", p->number[i].at, (int)p->number[i].v, p->number[i].key);
    i = !ferror(f);
    return !fclose(f) && i;
}
static int read_numbers(Piece *p, const char *dir)
{
    char path[FS_PATH], line[KEY_LEN + 40];
    FILE *f;
    int ok = 1;
    snprintf(path, sizeof(path), "%.380s/numbers.txt", dir);
    if (!(f = fopen(path, "rb"))) return 1;               /* most have none */
    while (ok && fgets(line, sizeof(line), f)) {
        int at, v, n = 0;
        line[strcspn(line, "\r\n")] = 0;
        ok = sscanf(line, "%d %d %n", &at, &v, &n) == 2 && n && at >= 0 && add_number(p, at, line + n, v);
    }
    fclose(f);
    return ok;
}
static int write_facts(const char *dir, char name[][28], int names, FactRow *row, int rows)
{
    char path[FS_PATH];
    FILE *f;
    int i, k;
    snprintf(path, sizeof(path), "%.380s/facts.txt", dir);
    if (!(f = fopen(path, "wb"))) return 0;
    for (i = 0; i < names; i++) fprintf(f, "%s%s", i ? "|" : "", name[i]);
    fputc('\n', f);
    for (k = 0; k < rows; k++) for (i = 0; i < names; i++) fprintf(f, "%d%c", (int)row[k][i], i == names - 1 ? '\n' : ' ');
    i = !ferror(f);
    return !fclose(f) && i;
}
/* the world is there already */
static int piece_save(Piece *p, const char *dir)
{
    static OwRecorder rec;
    char path[FS_PATH];
    uint8_t h[MOVES_HEAD] = { 'S', 'X', 'M', 'V', 1 };
    int i;
    h[5] = (uint8_t)p->step_bytes; h[6] = (uint8_t)p->rate;
    memcpy(h + 8, p->extra, SX_EXTRA);
    snprintf(path, sizeof(path), "%.380s/moves.orp", dir);
    if (!ow_rec_start(&rec, path, p->step_bytes, h, sizeof(h))) return 0;
    for (i = 0; i < p->steps; i++) ow_rec_frame(&rec, p->step + i * p->step_bytes);
    return ow_rec_finish(&rec, 0) && write_facts(dir, p->name, p->names, p->fact, p->facts) && write_numbers(p, dir);
}
int piece_load(Piece *p, const char *dir)
{
    static OwPlayer pl;
    char path[FS_PATH], line[600], *c;
    uint8_t h[MOVES_HEAD];
    FILE *f;
    FILE *peek;
    int n, i, ok = 1;
    p->steps = p->facts = p->names = p->numbers = 0;
    if (!read_numbers(p, dir)) return 0;
    snprintf(path, sizeof(path), "%.380s/moves.orp", dir);
    if (!(peek = fopen(path, "rb"))) return 0;            /* a step's size first, to open it with */
    n = (int)fread(h, 1, sizeof(h), peek);
    fclose(peek);
    if (n != (int)sizeof(h) || memcmp(h, "SXMV\1", 5) || !h[5] || h[5] > SX_STEP_MAX || !h[6]) return 0;
    p->step_bytes = h[5]; p->rate = h[6];
    memcpy(p->extra, h + 8, SX_EXTRA);
    if (!ow_play_open(&pl, path, p->step_bytes, h, sizeof(h))) return 0;
    while (ok && (n = ow_play_next(&pl)) > 0) ok = add_steps(p, pl.chunk, n);
    ok &= pl.complete && pl.frames == (uint32_t)p->steps;
    ow_play_close(&pl);
    snprintf(path, sizeof(path), "%.380s/facts.txt", dir);
    if (!ok || !(f = fopen(path, "rb"))) return 0;
    if (!fgets(line, sizeof(line), f)) { fclose(f); return 0; }
    line[strcspn(line, "\r\n")] = 0;
    for (c = line; c && *c && p->names < SX_FACTS; ) {
        char *e = strchr(c, '|');
        if (e) *e++ = 0;
        snprintf(p->name[p->names++], sizeof(p->name[0]), "%.27s", c);
        c = e;
    }
    while (ok) {
        FactRow v;
        int x;
        memset(v, 0, sizeof(v));
        for (i = 0; i < p->names && fscanf(f, "%d", &x) == 1; i++) v[i] = x;
        if (i < p->names || !i) break;
        ok = add_fact(p, v);
    }
    fclose(f);
    return ok && p->facts > 0;
}

/* ---------------------------------------------------------------- a replay's folder */
static void piece_dir(char out[FS_PATH], const char *dir, int i) { snprintf(out, FS_PATH, "%.380s/%02d", dir, i); }
static void take(char *out, size_t n, const OwKv *kv, const char *key)
{
    const char *v = ow_kv_get(kv, key);
    snprintf(out, n, "%s", v ? v : "");
}
int replay_read(Replay *r, const char *dir)
{
    static OwKv kv;
    char path[FS_PATH], two[64];
    int i;
    memset(r, 0, sizeof(*r));
    snprintf(path, sizeof(path), "%.380s/info.txt", dir);
    if (strlen(dir) >= sizeof(r->dir) || !ow_kv_load(&kv, path)) return 0;
    strcpy(r->dir, dir);
    take(r->name, sizeof(r->name), &kv, "name");
    take(r->game, sizeof(r->game), &kv, "game");
    take(r->version, sizeof(r->version), &kv, "version");
    take(r->base, sizeof(r->base), &kv, "compare_with");
    take(r->date, sizeof(r->date), &kv, "date");
    take(two, sizeof(two), &kv, "note");
    snprintf(r->note, sizeof(r->note), "%s", two);
    take(two, sizeof(two), &kv, "note2");
    strncat(r->note, two, sizeof(r->note) - strlen(r->note) - 1);
    r->pieces = ow_kv_int(&kv, "pieces", 0, 0, PIECES_MAX);
    for (i = 0; i < r->pieces; i++) {                     /* how long each is, from the end of its moves */
        uint8_t h[8], t[12];
        FILE *f;
        int ok;
        piece_dir(path, dir, i);
        strcat(path, "/moves.orp");
        if (!(f = fopen(path, "rb"))) return 0;
        ok = fread(h, 1, 8, f) == 8 && h[6] && !fseek(f, -12, SEEK_END) && fread(t, 1, 12, f) == 12;
        fclose(f);
        if (!ok) return 0;
        r->len[i] = (int)(ow_r32(t) % 1000000 / h[6]);
        r->seconds += r->len[i];
    }
    return r->pieces > 0 && r->game[0];
}
int replay_write(const Replay *r)
{
    static OwKv kv;
    char path[FS_PATH], a[61];
    ow_kv_clear(&kv);
    ow_kv_set(&kv, "game", r->game);
    ow_kv_set(&kv, "version", r->version);
    ow_kv_set(&kv, "name", r->name);
    ow_kv_set(&kv, "date", r->date);
    ow_kv_set(&kv, "compare_with", r->base);
    ow_kv_set_int(&kv, "pieces", r->pieces);
    if (r->note[0]) {                                     /* a value holds 63 letters */
        snprintf(a, sizeof(a), "%.60s", r->note);
        if (strlen(r->note) > 60) while (a[0] && a[strlen(a) - 1] == ' ') a[strlen(a) - 1] = 0;
        ow_kv_set(&kv, "note", a);
        if (strlen(r->note) > strlen(a)) ow_kv_set(&kv, "note2", r->note + strlen(a));
    }
    snprintf(path, sizeof(path), "%.380s/info.txt", r->dir);
    return ow_kv_save(&kv, path);
}
int replay_second(const Replay *r, int piece, int second)
{
    int i;
    for (i = 0; i < piece && i < r->pieces; i++) second += r->len[i];
    return second;
}
void replay_clock(char *b, size_t n, int piece, int second, const Replay *r)
{
    int s = replay_second(r, piece, second);
    snprintf(b, n, "%d:%02d", s / 60, s % 60);
}

/* ---------------------------------------------------------------- recording */
int tape_can(const SxGame *g) { return g && g->listen && g->start_from && g->info->save_now && g->info->look && g->info->facts; }

static void ring_dir(char out[FS_PATH], int at) { snprintf(out, FS_PATH, TAPE_DIR "/%d", at); }

/* a finished piece into a replay's folder. The ring keeps its own copy for the bug button */
static int keep(Tape *t, int at, Replay *r)
{
    char a[FS_PATH], b[FS_PATH];
    if (r->pieces >= PIECES_MAX) return 0;
    if (!t->p[at].steps || !t->p[at].facts) return 1;
    if (!r->pieces && (!fs_make(REPLAY_DIR) || !fs_make(r->dir))) return 0;
    piece_dir(b, r->dir, r->pieces);
    if (!fs_make(b)) return 0;
    ring_dir(a, at);
    strcat(b, "/world");
    if (!fs_copy_tree(a, b, WORLD_MOST)) return 0;
    b[strlen(b) - 6] = 0;
    if (!piece_save(&t->p[at], b)) return 0;
    r->len[r->pieces++] = t->p[at].steps / t->p[at].rate;
    r->seconds += r->len[r->pieces - 1];
    return 1;
}
static void hear(Tape *t)                     /* what the game did since the last look */
{
    static uint8_t b[64 * SX_STEP_MAX];
    FactRow v[8];
    Piece *p = &t->p[t->at];
    int n, i;
    while ((n = t->g->take(b, 64)) > 0) if (!add_steps(p, b, n)) t->on = 0;
    while ((n = t->g->take_facts(v[0], 8)) > 0) for (i = 0; i < n; i++) if (!add_fact(p, v[i])) t->on = 0;
}
static void lose(Tape *t)                     /* the steps no longer follow on: another world, or the title */
{
    t->on = t->kept = 0;
    t->wait = 20;
}
/* ends the piece, saves the game and goes on from the save, as the next piece's start */
static int cut(Tape *t)
{
    char to[FS_PATH];
    const SxGame *g = t->g;
    const char *from;
    uint8_t extra[SX_EXTRA];
    uint32_t us = t->us();
    int next;
    if (t->on) hear(t);
    if (!(from = g->info->save_now(extra))) return 0;
    next = t->on ? (t->at + 1) % (TAPE_KEEP + 1) : t->at;
    ring_dir(to, next);
    fs_remove_tree(to);
    if (!fs_copy_tree(from, to, WORLD_MOST)) { t->too_big = 1; return 0; }
    if (!g->start_from(to, extra, SX_GO_ON)) return 0;
    if (t->on && t->recording && !keep(t, t->at, &t->r)) { t->r.pieces = -1; return 0; }
    if (t->on && t->kept < TAPE_KEEP) t->kept++;
    t->at = next;
    piece_clear(&t->p[next], g->info);
    memcpy(t->p[next].extra, extra, SX_EXTRA);
    if (t->nums) {
        int i = 0, k, r, c;
        char key[KEY_LEN];
        while (numbers_next(t->nums, &i, &k, &r, &c)) {
            numbers_key(t->nums, k, r, c, key);
            add_number(&t->p[next], 0, key, numbers_get(t->nums, k, r, c));
        }
    }
    g->listen(SX_TAKE);
    t->on = 1;
    t->cuts++;
    us = t->us() - us;
    t->gap = us > 120000 ? PIECE_GAP * 4 : PIECE_GAP;     /* a big world: less often, so it is hardly felt */
    return 1;
}
static void end_early(Tape *t)                /* a replay that can't go on ends with what it has */
{
    if (!t->recording) return;
    if (t->r.pieces >= 0 && !keep(t, t->at, &t->r)) t->r.pieces = -1;
    t->recording = 0;
    t->want = -1;
}
void tape_open(Tape *t, const SxGame *g, uint32_t (*us)(void))
{
    int i;
    if (t->g && t->g->listen && t->on) t->g->listen(SX_PLAIN);
    for (i = 0; i <= TAPE_KEEP; i++) piece_free(&t->p[i]);
    memset(t, 0, sizeof(*t));
    t->g = tape_can(g) && fs_scratch(TAPE_DIR) ? g : NULL;
    t->us = us;
    t->wait = 30;
    t->gap = PIECE_GAP;
}
void tape_number(Tape *t, const char *key, int32_t v)
{
    if (!t->g || !t->on) return;
    hear(t);                                              /* the steps made with the old one */
    add_number(&t->p[t->at], t->p[t->at].steps, key, v);
}
void tape_frame(Tape *t)
{
    const SxGame *g = t->g;
    if (!g || t->too_big || g->stats->fatal) return;
    if (t->on) {
        hear(t);
        if (g->broke()) {
            end_early(t);
            lose(t);
        }
    }
    if (t->wait > 0) { t->wait--; return; }
    if (t->on && !t->want && (t->hold || t->p[t->at].steps < t->gap * t->p[t->at].rate)) return;
    if (g->info->busy && g->info->busy()) return;
    if (!cut(t)) {
        end_early(t);
        lose(t);
        t->wait = 60;
        return;
    }
    if (t->want > 0) { t->want = 0; t->recording = 1; }
}
void tape_record(Tape *t, const char *date)
{
    Replay *r = &t->r;
    int i;
    char at[32];
    if (!t->g || t->want || t->recording) return;
    memset(r, 0, sizeof(*r));
    snprintf(at, sizeof(at), "%.24s", date);
    snprintf(r->date, sizeof(r->date), "%.23s", date);
    snprintf(r->dir, sizeof(r->dir), REPLAY_DIR "/%s", at);
    for (i = 2; fs_is_dir(r->dir) && i < 100; i++) snprintf(r->dir, sizeof(r->dir), REPLAY_DIR "/%s %d", at, i);
    snprintf(r->name, sizeof(r->name), "%.39s", at);
    snprintf(r->game, sizeof(r->game), "%.31s", t->g->info->name);
    snprintf(r->version, sizeof(r->version), "%.19s", t->g->info->version);
    strcpy(r->base, r->version);
    t->want = 1;
}
int tape_seconds(const Tape *t)
{
    return t->recording ? t->r.seconds + t->p[t->at].steps / (t->p[t->at].rate ? t->p[t->at].rate : 1) : 0;
}
int tape_stop(Tape *t)
{
    int ok = t->r.pieces >= 0;
    if (t->recording) { hear(t); ok = keep(t, t->at, &t->r); }
    t->recording = t->want = 0;
    if (!ok) return -1;
    if (!t->r.pieces) return 0;
    t->wait = 0;
    return replay_write(&t->r) ? (t->r.seconds ? t->r.seconds : 1) : -1;
}
int tape_last(Tape *t, const char *dir, const char *name, const char *date, const char *note)
{
    static Replay r;
    int i;
    if (!t->g || !t->on) return 0;
    hear(t);
    memset(&r, 0, sizeof(r));
    snprintf(r.dir, sizeof(r.dir), "%s", dir);
    snprintf(r.name, sizeof(r.name), "%.39s", name);
    snprintf(r.date, sizeof(r.date), "%.23s", date);
    snprintf(r.note, sizeof(r.note), "%s", note);
    snprintf(r.game, sizeof(r.game), "%.31s", t->g->info->name);
    snprintf(r.version, sizeof(r.version), "%.19s", t->g->info->version);
    strcpy(r.base, r.version);
    if (!fs_make(dir)) return 0;
    for (i = t->kept; i >= 0; i--) if (!keep(t, (t->at + TAPE_KEEP + 1 - i) % (TAPE_KEEP + 1), &r)) return 0;
    return r.pieces && replay_write(&r);
}

/* ---------------------------------------------------------------- playing one */
#define UNSEEN(g) ((g)->wide ? (uint32_t)SX_UNSEEN : 0u)     /* a PC version draws nothing while nobody looks */
void player_start(Player *q, const SxGame *g, const char *card, const Replay *r, const Numbers *mine)
{
    player_free(q);
    q->g = g;
    q->mine = mine && mine->changed ? mine : NULL;
    numbers_open(&q->nums, g);
    q->r = *r;
    snprintf(q->card, sizeof(q->card), "%.15s", card);
    if (!tape_can(g)) { q->stage = -1; snprintf(q->why, sizeof(q->why), "This version can't play replays."); }
}
void player_free(Player *q)
{
    piece_free(&q->p);
    numbers_close(&q->nums);
    memset(q, 0, sizeof(*q));
}
int player_enter(Player *q)
{
    SxInput in;
    int more;
    if (q->stage) return q->stage;
    memset(&in, 0, sizeof(in));
    more = q->g->info->into && q->g->info->into(q->frame, &in);
    if (!more && q->frame) return q->stage = 1;
    in.keys |= UNSEEN(q->g);
    q->g->step(&in);
    if (q->g->stats->fatal || ++q->frame > 20000) {
        snprintf(q->why, sizeof(q->why), "It never got into the game: %.40s", q->g->stats->fatal ? q->g->stats->fatal : "no world opened");
        return q->stage = -1;
    }
    return 0;
}
int player_piece(Player *q, int piece)
{
    char a[FS_PATH], b[FS_PATH];
    q->piece = piece;
    piece_dir(a, q->r.dir, piece);
    if (!piece_load(&q->p, a)) { snprintf(q->why, sizeof(q->why), "Part %d of it is damaged or missing.", piece + 1); return 0; }
    if (q->p.step_bytes != q->g->info->step_bytes || q->p.rate != q->g->info->steps_a_second) {
        snprintf(q->why, sizeof(q->why), "Its moves are of another kind than this version's.");
        return 0;
    }
    snprintf(b, sizeof(b), "%splay%d", q->card, q->loads++ & 1);        /* turn about: the last one may still be in use */
    fs_remove_tree(b);
    strcat(a, "/world");
    if (!fs_copy_tree(a, b, 0xFFFFFFFFu)) { snprintf(q->why, sizeof(q->why), "Its world could not be copied. Is the disk full?"); return 0; }
    return player_world(q, b);
}
int player_world(Player *q, const char *dir)
{
    q->g->listen(SX_PLAIN);
    numbers_reset(&q->nums);
    q->next_number = q->lacks = 0;
    player_numbers(q, 0);
    if (!q->g->start_from(dir, q->p.extra, SX_LOAD)) { snprintf(q->why, sizeof(q->why), "This version can't open its world."); return 0; }
    q->g->listen(SX_GIVE);
    return 1;
}
int player_waits(const Player *q, int step) { return q->next_number < q->p.numbers && q->p.number[q->next_number].at <= step; }
void player_numbers(Player *q, int step)
{
    int i = 0, t, r, c;
    char key[KEY_LEN];
    if (!player_waits(q, step) && (step || q->next_number)) return;
    for (; player_waits(q, step); q->next_number++) q->lacks += !numbers_set_key(&q->nums, q->p.number[q->next_number].key, q->p.number[q->next_number].v);
    while (q->mine && numbers_next(q->mine, &i, &t, &r, &c)) {
        numbers_key(q->mine, t, r, c, key);
        numbers_set_key(&q->nums, key, numbers_get(q->mine, t, r, c));
    }
}
int player_step(Player *q, int step)
{
    int i;
    player_numbers(q, step);
    for (i = 0; i < 200; i++) if (q->g->give(q->p.step + step * q->p.step_bytes, 1)) return 1;
    snprintf(q->why, sizeof(q->why), "The game got stuck.");
    return 0;
}

/* ---------------------------------------------------------------- checking a version */
void check_start(Check *k, const SxGame *g, const char *card, const Replay *r, const Numbers *mine)
{
    check_free(k);
    player_start(&k->q, g, card, r, mine);
    k->step = -1;
    k->broke_piece = -1;
}
void check_free(Check *k)
{
    player_free(&k->q);
    free(k->now);
    memset(k, 0, sizeof(*k));
}
static void compare(Check *k, const FactRow v)
{
    const Piece *p = &k->q.p;
    int i, j, row = k->row++;
    if (grow((void **)&k->now, &k->room, k->rows + 1, sizeof(FactRow))) memcpy(k->now[k->rows++], v, sizeof(FactRow));
    k->of_piece[k->q.piece] = k->row;
    if (row >= p->facts) return;
    for (i = 0; i < p->names; i++) {
        if (k->map[i] < 0 || v[k->map[i]] == p->fact[row][i]) continue;
        for (j = 0; j < k->nd && k->d[j].fact != k->map[i]; j++) ;
        if (j < k->nd) continue;
        if (!k->nd) { k->first_piece = k->q.piece; k->first_second = row; }
        k->d[k->nd].fact = k->map[i];
        k->d[k->nd].kind = k->q.g->info->facts[k->map[i]].kind;
        k->d[k->nd].piece = k->q.piece;
        k->d[k->nd].second = row;
        k->d[k->nd].was = p->fact[row][i];
        k->d[k->nd++].is = v[k->map[i]];
    }
}
static void broke(Check *k, const char *why)
{
    k->state = CHECK_BROKE;
    k->broke_piece = k->q.piece;
    k->broke_second = k->step > 0 ? k->step / k->q.p.rate : 0;
    if (why) snprintf(k->q.why, sizeof(k->q.why), "%.79s", why);
}
void check_work(Check *k, uint32_t (*us)(void), uint32_t budget)
{
    SxInput quiet = { k->q.g ? UNSEEN(k->q.g) : 0, 0, 0 };
    uint32_t t = us();
    Player *q = &k->q;
    const SxStats *s = q->g ? q->g->stats : NULL;
    FactRow v;
    char b[80];
    if (!s) return;
    if (q->stage < 0) { k->state = CHECK_CANT; return; }
    while (!k->state && us() - t < budget) {
        if (!q->stage) { if (player_enter(q) < 0) k->state = CHECK_CANT; continue; }
        if (k->step < 0) {                                /* the next piece */
            int i, j, next = k->row || q->loads ? q->piece + 1 : 0;
            if (next >= q->r.pieces) { k->state = k->nd ? CHECK_CHANGED : CHECK_SAME; break; }
            if (!player_piece(q, next)) { k->state = CHECK_CANT; break; }
            for (i = 0; i < SX_FACTS; i++) k->map[i] = -1;
            for (i = 0; i < q->p.names; i++) for (j = 0; j < SX_FACTS && q->g->info->facts[j].name; j++)
                if (!strcmp(q->p.name[i], q->g->info->facts[j].name)) k->map[i] = j;
            k->step = k->row = 0;
            continue;
        }
        if (k->step % 10 == 0) q->g->step(&quiet);      /* a picture now and then, for the DSi's limits */
        if (s->fatal) { broke(k, s->fatal); break; }
        if (s->heap_refused) { broke(k, "Out of the DSi's memory."); break; }
        if (s->lost) { snprintf(b, sizeof(b), "Too much to draw: %d polygons left out.", s->lost); broke(k, b); break; }
        if (k->step < q->p.steps) {
            if (!player_step(q, k->step)) { broke(k, NULL); break; }
            k->step++;
        }
        while (q->g->take_facts(v, 1)) compare(k, v);
        if (k->step >= q->p.steps) { k->done_seconds += q->r.len[q->piece]; k->step = -1; }
    }
}
static void plain(char *b, size_t n, int kind, int32_t v)
{
    if (kind == SX_FINE) snprintf(b, n, "%.1f", v / 4096.0);
    else snprintf(b, n, "%d", (int)v);
}
void differ_line(const Check *k, int i, char *b, size_t n)
{
    const Differ *d = &k->d[i];
    const char *name = k->q.g ? k->q.g->info->facts[d->fact].name : "?";
    char at[16], was[24], is[24];
    replay_clock(at, sizeof(at), d->piece, d->second, &k->q.r);
    plain(was, sizeof(was), d->kind, d->was);
    plain(is, sizeof(is), d->kind, d->is);
    if (d->kind == SX_SAME) snprintf(b, n, "%s  %s: not the same", at, name);
    else if (!strcmp(was, is)) snprintf(b, n, "%s  %s: a hair off", at, name);
    else snprintf(b, n, "%s  %s: was %s, now %s", at, name, was, is);
}
void check_line(const Check *k, char *b, size_t n)
{
    char at[16];
    switch (k->state) {
    case CHECK_SAME: snprintf(b, n, "Same as %s", k->q.r.base); break;
    case CHECK_CHANGED:
        replay_clock(at, sizeof(at), k->first_piece, k->first_second, &k->q.r);
        snprintf(b, n, "Changed from %s, first at %s", k->q.r.base, at);
        break;
    case CHECK_BROKE:
        replay_clock(at, sizeof(at), k->broke_piece, k->broke_second, &k->q.r);
        snprintf(b, n, "Broke at %s", at);
        break;
    case CHECK_CANT: snprintf(b, n, "Can't play here"); break;
    default: snprintf(b, n, "Checking, %d%%", k->q.r.seconds ? (int)((k->done_seconds + (k->step > 0 ? k->step / k->q.p.rate : 0)) * 100 / k->q.r.seconds) : 0);
    }
}
int check_accept(Check *k)
{
    char dir[FS_PATH], name[SX_FACTS][28];
    int i, at = 0, names = 0;
    if (!k->q.g || (k->state != CHECK_CHANGED && k->state != CHECK_SAME)) return 0;
    for (; names < SX_FACTS && k->q.g->info->facts[names].name; names++) snprintf(name[names], sizeof(name[0]), "%s", k->q.g->info->facts[names].name);
    for (i = 0; i < k->q.r.pieces; at += k->of_piece[i++]) {
        piece_dir(dir, k->q.r.dir, i);
        if (at + k->of_piece[i] > k->rows || !write_facts(dir, name, names, k->now + at, k->of_piece[i])) return 0;
    }
    snprintf(k->q.r.base, sizeof(k->q.r.base), "%.19s", k->q.g->info->version);
    return replay_write(&k->q.r);
}
