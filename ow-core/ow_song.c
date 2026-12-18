/* ow-core songs: see ow_song.h. Moved from Voxel-X 0.9.4 app/song.c; every sample is the same as there.
 * SPDX-License-Identifier: MIT */
#include "ow_song.h"
#include "ow_sintab.h"
#include <string.h>

const OwTimbre ow_song_timbres[OW_T_COUNT] = {
    {  700,  9000, 1600, 16, 14 },   /* OW_T_PAD */
    { 1100, 12000, 2200, 32, 12 },   /* OW_T_PADW */
    {    4,  1500,  350, 16, 70 },   /* OW_T_PIANO */
    {    3,  2400,  700, 56, 45 },   /* OW_T_BELL */
    {    8,  3200,  900, 48, 30 },   /* OW_T_GLASS */
    {   20,  2600,  220, 16, 30 },   /* OW_T_BASS */
    {    3,   280,  120, 32, 50 },   /* OW_T_PLUCK */
    {    4,   450,  100, 16, 60 },   /* OW_T_PLBASS */
    { 2200, 20000, 2800,  8, 40 },   /* OW_T_DRONE */
    {   90,  1100,  700, 16, 50 },   /* OW_T_PULSE */
    {  380,  4200, 1500, 23, 45 },   /* OW_T_EERIE */
    {   70,  5000,  260, 16, 18 },   /* OW_T_FLUTE */
};

static const uint8_t MODES[OW_SONG_MODES][7] = {
    { 0, 2, 4, 5, 7, 9, 11 },   /* 0 ionian */
    { 0, 2, 3, 5, 7, 9, 10 },   /* 1 dorian */
    { 0, 1, 3, 5, 7, 8, 10 },   /* 2 phrygian */
    { 0, 2, 4, 6, 7, 9, 11 },   /* 3 lydian */
    { 0, 2, 4, 5, 7, 9, 10 },   /* 4 mixolydian */
    { 0, 2, 3, 5, 7, 8, 10 },   /* 5 aeolian */
    { 0, 2, 3, 5, 7, 8, 11 },   /* 6 harmonic minor */
    { 0, 1, 3, 6, 7, 8, 10 },   /* 7 phrygian with a raised fourth */
};

/* ---- the working state in OwSong.w: six voices of six words, then the player */
enum { NV = 6, VW = 6 };            /* voice words: phase, increment, mod phase, envelope, rate, control */
enum { W_STEP = 36, W_LEFT, W_LPY, W_GAIN, W_GINC, W_SPS, W_CB, W_TOTAL, W_FADE, W_LPQ };
enum { V_PAD0, V_PAD1, V_BASS, V_LEAD, V_ARP, V_ECHO };
enum { M_OFF = -1, M_NONE = -2 };
#define ONE (1 << 24)
/* control word: stage (0 off, 1 attack, 2 decay, 3 release) | note << 2 | velocity << 9 */

static uint32_t mix32(uint32_t a)
{
    a ^= a >> 16; a *= 0x7feb352dU; a ^= a >> 15; a *= 0x846ca68bU; a ^= a >> 16;
    return a;
}
static uint32_t hv(const OwSong *s, int step, uint32_t salt)
{
    return mix32(s->seed * 0x9E3779B1U ^ mix32((uint32_t)step * 0x85EBCA77U + salt * 0xC2B2AE35U + s->id));
}

static int midi_of(const OwSongDef *d, int deg)
{
    int o = deg >= 0 ? deg / 7 : -((6 - deg) / 7);
    return d->root + 12 * o + MODES[d->mode & 7][deg - 7 * o];
}
static int seclen(const OwSongDef *d, int c)
{
    int bars = (int)strlen(d->prog);
    return (c == 'i' ? bars / 2 : c == 'o' ? 2 : bars) * d->bar;
}
static int locate(const OwSongDef *d, int step, int *t)   /* the section a step falls in, and the step within it */
{
    const char *f;
    if (step < 0) return 0;
    for (f = d->form; *f; f++) {
        int n = seclen(d, *f);
        if (step < n) { *t = step; return *f; }
        step -= n;
    }
    return 0;
}
static int chord_of(const OwSongDef *d, int c, int t)
{
    return c == 'o' ? d->prog[0] - '1' : d->prog[t / d->bar] - '1';
}
static char pat_at(const char *p, int variant, int pos, int bar)
{
    int count = ((int)strlen(p) + 1) / (bar + 1);
    if (count < 1) return '.';
    return p[(variant % count) * (bar + 1) + pos];
}
static int is_note(int ch) { return ch >= 'a' && ch <= 'z'; }

static uint32_t note_inc(int n, int rate)
{
    static const uint32_t HZ[12] = {   /* MIDI 60..71 in Hz, 16.16 */
        17145893, 18165441, 19245614, 20390018, 21602472, 22887021,
        24247954, 25689813, 27217409, 28835840, 30550508, 32367136 };
    int o;
    uint32_t f;
    if (n < 12) n = 12;
    if (n > 120) n = 120;
    o = n / 12 - 5;
    f = o >= 0 ? HZ[n % 12] << o : HZ[n % 12] >> -o;
    return (uint32_t)(((uint64_t)f << 16) / (uint32_t)rate);
}
static int32_t rate_of(int32_t cb, int ms)    /* per-sample decay rate for a time constant, Q24 */
{
    int32_t c = cb * 1000 / (ms ? ms : 1);
    return c < 1 ? 1 : c > 65535 ? 65535 : c;
}
static const OwTimbre *timbre_of(const OwSong *s, int v)
{
    const OwSongDef *d = s->def;
    return &s->tim[v <= V_PAD1 ? d->tim[0] : v == V_BASS ? d->tim[1] : v == V_ARP ? d->tim[3] : d->tim[2]];
}

static void note_on(OwSong *s, int v, int n, int vel)
{
    int32_t *w = s->w + v * VW;
    const OwTimbre *t = timbre_of(s, v);
    int32_t peak, a;
    if (vel <= 0) return;
    if (vel > 255) vel = 255;
    if (n < 12) n = 12;
    if (n > 120) n = 120;
    peak = vel << 16;
    w[1] = (int32_t)note_inc(n, s->rate);
    if (w[3] >= peak) {
        w[4] = rate_of(s->w[W_CB], t->dec);
        w[5] = 2 | n << 2 | vel << 9;
    } else {
        a = (int32_t)t->atk * s->rate / 1000;
        a = (peak - w[3]) / (a > 0 ? a : 1);
        w[4] = a > 0 ? a : 1;
        w[5] = 1 | n << 2 | vel << 9;
    }
}
static void note_off(OwSong *s, int v)
{
    int32_t *w = s->w + v * VW;
    int st = w[5] & 3;
    if (st == 1 || st == 2) {
        w[4] = rate_of(s->w[W_CB], timbre_of(s, v)->rel);
        w[5] = (w[5] & ~3) | 3;
    }
}

/* the lead at a step: a note, M_OFF or M_NONE; *vel its touch */
static int mel_at(const OwSong *s, int step, int *vel)
{
    static const uint8_t PICK[4] = { 0, 2, 4, 7 };
    const OwSongDef *d = s->def;
    uint32_t h = hv(s, step, 1);
    int t = 0, c = locate(d, step, &t), n, ch, varied;
    const char *m;
    *vel = d->vol[2] * (216 + (int)(h >> 26)) >> 8;
    if (!c) return M_NONE;
    if (c == 'q') {
        int deg;
        if (t % 2 || (int)(h % 100) >= d->dens) return M_NONE;
        deg = chord_of(d, c, t) + PICK[(h >> 8) & 3];
        if (deg > 9) deg -= 7;
        *vel = *vel * 3 / 4;
        return midi_of(d, deg);
    }
    if (c == 'i' || c == 'p') return t == 0 ? M_OFF : M_NONE;
    m = d->mel[c == 'o' ? 2 : (c | 32) - 'a'];
    n = (int)strlen(m);
    if (t >= n) return t == n ? M_OFF : M_NONE;
    varied = c == 'a' || c == 'b';
    ch = m[t];
    if (ch == '.') {      /* seeded: approach the next note from the step above */
        if (varied && t + 1 < n && is_note(m[t + 1]) && (h & 255) < 90) {
            *vel = *vel * 3 / 4;
            return midi_of(d, m[t + 1] - 'h' + 1);
        }
        return M_OFF;
    }
    if (ch == '-') {      /* seeded: a long note steps up a third halfway */
        if (varied && t > 0 && is_note(m[t - 1]) && t + 1 < n && m[t + 1] == '-' && (h & 255) < 56) {
            *vel = *vel * 4 / 5;
            return midi_of(d, m[t - 1] - 'h' + 2);
        }
        return M_NONE;
    }
    return is_note(ch) ? midi_of(d, ch - 'h') : M_NONE;
}

/* pads: the chord's tones, each voice moving to the nearest one (smooth voice leading) */
static void pads(OwSong *s, int cd, uint32_t h)
{
    static const int8_t COL[3][3] = { { 0, 2, 4 }, { 2, 4, 6 }, { 2, 4, 8 } };
    const OwSongDef *d = s->def;
    int centre = d->root + d->pad, used = 0, v, k;
    for (v = 0; v < 2; v++) {
        int prev = (s->w[v * VW + 5] >> 2) & 127, best = -1, bn = 0;
        if (!prev) prev = centre + (v ? 4 : 0) + (int)((h >> (v * 4)) & 3) - 1;
        for (k = 0; k < 3; k++) {
            int pc, nn, dd;
            if (used >> k & 1) continue;
            pc = midi_of(d, cd + COL[d->colour][k]);
            dd = ((prev - pc) % 12 + 12) % 12;
            nn = dd <= 6 ? prev - dd : prev - dd + 12;
            while (nn > centre + 8) nn -= 12;
            while (nn < centre - 8) nn += 12;
            if (best < 0 || (nn > prev ? nn - prev : prev - nn) < (bn > prev ? bn - prev : prev - bn)) { best = k; bn = nn; }
        }
        used |= 1 << best;
        note_on(s, v, bn, d->vol[0] * (232 + (int)((h >> (8 + v * 8)) & 23)) >> 8);
    }
}

static void do_step(OwSong *s, int st)
{
    const OwSongDef *d = s->def;
    int t = 0, c, cd, b, sb, n, vel, v, root;
    uint32_t h;
    char ch;
    if (st == s->w[W_TOTAL]) { for (v = 0; v < NV; v++) note_off(s, v); return; }
    if (st > s->w[W_TOTAL]) return;
    c = locate(d, st, &t);
    if (!c) return;
    h = hv(s, st, 2);
    cd = chord_of(d, c, t);
    b = t / d->bar;
    sb = t % d->bar;
    if (sb == 0) pads(s, cd, h);
    /* bass, around root + d->bass */
    n = midi_of(d, cd) - d->root;
    n = ((n % 12) + 12) % 12;
    root = d->root + d->bass + (n > 6 ? n - 12 : n);
    ch = pat_at(d->bassp, b, sb, d->bar);
    if (ch == '.') note_off(s, V_BASS);
    else if (ch != '-') {
        n = ch == 'f' ? midi_of(d, cd + 4) - midi_of(d, cd) : ch == 't' ? midi_of(d, cd + 2) - midi_of(d, cd)
          : ch == 'o' ? 12 : 0;
        note_on(s, V_BASS, root + n, d->vol[1] * (228 + (int)((h >> 20) & 27)) >> 8);
    }
    /* arpeggio, a seeded pattern for each bar */
    if (c != 'i') {
        static const uint8_t AT[5] = { 0, 2, 4, 7, 9 };
        ch = pat_at(d->arpp, (int)(hv(s, st - sb, 3) % 7), sb, d->bar);
        if (ch >= '0' && ch <= '4') {
            int base = cd >= 4 ? cd - 7 : cd;
            note_on(s, V_ARP, midi_of(d, base + AT[ch - '0']) + d->arp, d->vol[3] * (200 + (int)(h >> 26)) >> 8);
        }
    }
    /* the lead, and its echo a few steps behind */
    n = mel_at(s, st, &vel);
    if (n >= 0) note_on(s, V_LEAD, n, vel);
    else if (n == M_OFF) note_off(s, V_LEAD);
    if (d->echo && d->vol[4]) {
        n = mel_at(s, st - d->echo, &vel);
        if (n >= 0) note_on(s, V_ECHO, n + (d->echoup ? 12 : 0), vel * d->vol[4] / d->vol[2]);
        else if (n == M_OFF) note_off(s, V_ECHO);
    }
}

static void run_voice(int32_t *w, const OwTimbre *t, int32_t cb, int32_t *acc, int n)
{
    uint32_t ph = (uint32_t)w[0], inc = (uint32_t)w[1], mp = (uint32_t)w[2];
    uint32_t minc = (inc >> 4) * t->ratio, dq = t->depth;
    int32_t env = w[3], rate = w[4], ctl = w[5], stage = ctl & 3, peak = ((ctl >> 9) & 255) << 16;
    int i;
    for (i = 0; i < n; i++) {
        int32_t e = env >> 12;
        uint32_t off = (uint32_t)(SINTAB[mp >> 22] * e) * dq;
        acc[i] += (SINTAB[(ph + off) >> 22] * e) >> 12;
        ph += inc;
        mp += minc;
        if (stage == 1) {
            env += rate;
            if (env >= peak) { env = peak; stage = 2; rate = rate_of(cb, t->dec); }
        } else {
            env -= (int32_t)(((uint32_t)(env >> 8) * (uint32_t)rate) >> 16) + 1;
            if (env < 4096) { env = 0; stage = 0; break; }
        }
    }
    w[0] = (int32_t)ph; w[2] = (int32_t)mp; w[3] = env; w[4] = rate;
    w[5] = (ctl & ~3) | stage;
}

void ow_song_start(OwSong *s, const OwSongDef *d, uint32_t id, int rate, uint32_t seed)
{
    const char *f;
    int32_t total = 0, lpq;
    memset(s, 0, sizeof(*s));
    s->tim = ow_song_timbres;
    s->id = id;
    s->rate = rate;
    s->seed = seed;
    if (!d || rate < 4000) return;                 /* len 0: nothing to play */
    s->def = d;
    for (f = d->form; *f; f++) total += seclen(d, *f);
    s->w[W_TOTAL] = total;
    s->w[W_SPS] = rate * 30 / d->bpm;               /* an eighth note */
    s->w[W_CB] = (int32_t)(((uint32_t)1 << 24) / (uint32_t)rate);
    s->w[W_GINC] = ONE / (rate / 3);                /* a third of a second fade in */
    lpq = (int32_t)d->lp * 16384 / rate;
    s->w[W_LPQ] = lpq > 256 ? 256 : lpq < 8 ? 8 : lpq;
    s->len = (uint32_t)(total * s->w[W_SPS] + 4 * rate);   /* four seconds for the last notes to ring */
    s->w[W_FADE] = (int32_t)(s->len - 7 * (uint32_t)rate);
}

int ow_song_render(OwSong *s, int16_t *out, int frames)
{
    const OwSongDef *d = s->def;
    int32_t acc[128];
    int done = 0;
    if (!d) return 0;
    while (done < frames && s->pos < s->len) {
        int n = frames - done, i, v;
        int32_t g, ginc, lpy, lpq, gm;
        if (!s->w[W_LEFT]) {
            do_step(s, s->w[W_STEP]++);
            s->w[W_LEFT] = s->w[W_SPS];
        }
        if ((int32_t)s->pos == s->w[W_FADE])      /* the fade out: reach silence just before the end */
            s->w[W_GINC] = -(s->w[W_GAIN] / (int32_t)(s->len - s->pos)) - 1;
        if (n > 128) n = 128;
        if (n > s->w[W_LEFT]) n = s->w[W_LEFT];
        if ((uint32_t)n > s->len - s->pos) n = (int)(s->len - s->pos);
        if ((int32_t)s->pos < s->w[W_FADE] && (int32_t)s->pos + n > s->w[W_FADE]) n = s->w[W_FADE] - (int32_t)s->pos;
        memset(acc, 0, (size_t)n * sizeof(acc[0]));
        for (v = 0; v < NV; v++)
            if (s->w[v * VW + 5] & 3) run_voice(s->w + v * VW, timbre_of(s, v), s->w[W_CB], acc, n);
        g = s->w[W_GAIN]; ginc = s->w[W_GINC]; lpy = s->w[W_LPY]; lpq = s->w[W_LPQ];
        for (i = 0; i < n; i++) {
            int32_t x;
            g += ginc;
            if (g >= ONE) { g = ONE; ginc = 0; }
            else if (g <= 0) { g = 0; ginc = 0; }
            gm = ((g >> 10) * d->master) >> 6;
            x = (acc[i] * gm) >> 14;
            x = (x - lpy) * lpq;
            lpy += (x + (x > 0 ? 255 : 0)) >> 8;        /* rounded away from zero, so it settles on 0 */
            out[done + i] = (int16_t)(lpy > 12000 ? 12000 : lpy < -12000 ? -12000 : lpy);
        }
        s->w[W_GAIN] = g; s->w[W_GINC] = ginc; s->w[W_LPY] = lpy;
        s->w[W_LEFT] -= n;
        s->pos += (uint32_t)n;
        done += n;
    }
    return done;
}

int ow_song_feed(void *song, int16_t *out, int frames) { return ow_song_render((OwSong *)song, out, frames); }
