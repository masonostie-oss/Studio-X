/* ow-core effect synth: see ow_synth.h. Moved from Voxel-X 0.9.4 app/sound.c; every sample is the same.
 * SPDX-License-Identifier: MIT */
#include "ow_synth.h"
#include "ow_sintab.h"
#include <string.h>

/* Q15 sine at table step i: the 20.12 table times 8, with 1.0 held at 32767 */
static int32_t q15_at(uint32_t i) { int32_t v = SINTAB[i]; return v * 8 - (v >= 4096); }
#define SINE(ph) q15_at((uint32_t)(ph) >> 22)

void ow_synth_begin(OwSynth *s, int32_t *acc, int n, int rate, uint32_t seed)
{
    s->acc = acc;
    s->n = n;
    s->rate = rate;
    s->loop = 0;
    s->inc_k = (1u << 28) / (uint32_t)rate;
    s->seed = seed ? seed : 1u;
    if (n > 0) memset(acc, 0, (size_t)n * sizeof(acc[0]));
}

int32_t ow_synth_noise(OwSynth *s)
{
    uint32_t x = s->seed;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    s->seed = x;
    return (int32_t)(x >> 16) - 32768;
}
uint32_t ow_synth_rnd(OwSynth *s, uint32_t n) { return n ? (uint32_t)(ow_synth_noise(s) + 32768) % n : 0; }
int32_t ow_synth_sine(uint32_t ph) { return SINE(ph); }
int32_t ow_synth_tri(uint32_t ph) { int32_t v = (int32_t)(ph >> 15); return v < 65536 ? v - 32768 : 98303 - v; }
int32_t ow_synth_saw(uint32_t ph) { return (int32_t)(ph >> 16) - 32768; }
uint32_t ow_synth_inc(const OwSynth *s, int32_t hz16) { return (uint32_t)hz16 * s->inc_k; }
int ow_synth_ms(const OwSynth *s, int ms) { return ms * s->rate / 1000; }
int32_t ow_synth_fall(const OwSynth *s, int tau)
{
    int32_t t = ow_synth_ms(s, tau);
    return t < 2 ? 0 : 65536 - 65536 / t;
}

void ow_svf_hz(OwSvf *s, int hz)
{
    int i = hz * 256 / s->rate;                /* sin(pi hz / (2 rate)) in the table */
    if (i > 85) i = 85;                        /* a sixth of the doubled rate */
    if (i < 1) i = 1;
    s->f = 2 * q15_at((uint32_t)i);
}
void ow_svf_init(OwSvf *s, int rate, int hz, int q_pct)
{
    s->lo = s->bp = 0;
    s->q = 32768 * q_pct / 100;
    s->rate = rate;
    ow_svf_hz(s, hz);
}
int32_t ow_svf_run(OwSvf *s, int32_t in, int mode)
{
    int32_t hi = 0;
    int k;
    for (k = 0; k < 2; k++) {
        s->lo += (int32_t)(((int64_t)s->f * s->bp) >> 15);
        hi = in - s->lo - (int32_t)(((int64_t)s->q * s->bp) >> 15);
        s->bp += (int32_t)(((int64_t)s->f * hi) >> 15);
        if (s->bp > 4000000) s->bp = 4000000;
        if (s->bp < -4000000) s->bp = -4000000;
    }
    return mode == 0 ? s->lo : mode == 1 ? s->bp : hi;
}

void ow_synth_knock(OwSynth *s, int at, int hz, int end_pct, int tau, int amp)
{
    int i, i0 = ow_synth_ms(s, at), n = ow_synth_ms(s, tau * 5), N = s->n;
    int32_t *acc = s->acc;
    uint32_t ph = 0;
    int32_t env = amp, k = ow_synth_fall(s, tau), hz16 = hz * 16, d16 = hz * 16 * (end_pct - 100) / 100;
    int64_t h = (int64_t)hz16 << 16, dh = n ? ((int64_t)d16 << 16) / n : 0;
    for (i = 0; i < n && i0 + i < N; i++) {
        acc[i0 + i] += SINE(ph) * env >> 15;
        ph += ow_synth_inc(s, (int32_t)(h >> 16));
        h += dh;
        env = (int32_t)(((int64_t)env * k) >> 16);
    }
}

void ow_synth_hiss(OwSynth *s, int at, int len, int att, int tau, int mode, int hz0, int hz1, int q_pct, int grain, int amp)
{
    int i, i0 = ow_synth_ms(s, at), n = ow_synth_ms(s, len), a = ow_synth_ms(s, att) + 1, N = s->n;
    int32_t *acc = s->acc;
    OwSvf f;
    int32_t env = amp, k = tau ? ow_synth_fall(s, tau) : 65536, g = 32767;
    ow_svf_init(&f, s->rate, hz0, q_pct);
    for (i = 0; i < n && i0 + i < N; i++) {
        int32_t v, e;
        if ((i & 15) == 0) ow_svf_hz(&f, hz0 + (hz1 - hz0) * i / n);
        if (grain && ow_synth_rnd(s, 100) < (uint32_t)grain) g = 4000 + (int32_t)ow_synth_rnd(s, 28768);
        v = ow_svf_run(&f, ow_synth_noise(s), mode);
        e = i < a ? env * i / a : env;
        if (i >= a) env = (int32_t)(((int64_t)env * k) >> 16);
        if (n - i < 64) e = e * (n - i) / 64;
        acc[i0 + i] += (int32_t)(((int64_t)v * e >> 15) * g >> 15);
    }
}

void ow_synth_bubble(OwSynth *s, int at, int hz, int tau, int amp)
{
    int i, i0 = ow_synth_ms(s, at), n = ow_synth_ms(s, tau * 4), N = s->n;
    int32_t *acc = s->acc;
    uint32_t ph = 0;
    int32_t env = amp, k = ow_synth_fall(s, tau), h = hz * 16, up = 65536 + 65536 / (ow_synth_ms(s, tau) + 8);   /* about an octave over its life */
    for (i = 0; i < n && i0 + i < N; i++) {
        acc[i0 + i] += SINE(ph) * env >> 15;
        ph += ow_synth_inc(s, h);
        h = (int32_t)(((int64_t)h * up) >> 16);
        env = (int32_t)(((int64_t)env * k) >> 16);
    }
}

void ow_synth_voice(OwSynth *s, int at, int len, const OwVox *v, int amp)
{
    int i, i0 = ow_synth_ms(s, at), n = ow_synth_ms(s, len), a = ow_synth_ms(s, v->att) + 1, rel = n * v->rel_pct / 100 + 1, N = s->n;
    int32_t *acc = s->acc;
    OwSvf b1, b2;
    uint32_t ph = 0, vp = 0, ap = 0;
    int64_t hh = (int64_t)v->hz0 << 16, dh = n ? ((int64_t)(v->hz1 - v->hz0) << 16) / n : 0;
    int32_t vq = v->vib_pct * 328;             /* per cent in Q15 */
    ow_svf_init(&b1, s->rate, v->f1, v->q);
    ow_svf_init(&b2, s->rate, v->f2, v->q);
    for (i = 0; i < n && i0 + i < N; i++) {
        int32_t h = (int32_t)(hh >> 16), src, out, e;
        hh += dh;
        h += (int32_t)(((int64_t)h * vq * SINE(vp)) >> 30);
        src = v->wave == 0 ? ow_synth_saw(ph) : v->wave == 1 ? (ph < 0x60000000u ? 24000 : -10000) : ow_synth_tri(ph);
        src += ow_synth_noise(s) * v->breath / 100;
        out = ow_svf_run(&b1, src, 1) + ow_svf_run(&b2, src, 1) * 3 / 5;
        e = amp;
        if (i < a) e = e * i / a;
        if (n - i < rel) e = e * (n - i) / rel;
        if (v->am) e = (int32_t)((int64_t)e * (32768 - v->am_pct * (SINE(ap) + 32768) / 200) >> 15);
        acc[i0 + i] += (int32_t)((int64_t)out * e >> 15);
        ph += ow_synth_inc(s, h);
        vp += ow_synth_inc(s, v->vib * 16);
        ap += ow_synth_inc(s, v->am * 16);
    }
}

void ow_synth_pluck(OwSynth *s, int hz16, int tau, const int *mix, int amp)
{
    int i, h, N = s->n, a3 = ow_synth_ms(s, 3);
    int32_t *acc = s->acc;
    for (h = 0; h < 4; h++) {
        uint32_t ph = (uint32_t)h * 0x2000000u, inc = ow_synth_inc(s, hz16 * (h + 1));
        int32_t env = amp * mix[h] / 100, k = ow_synth_fall(s, tau / (h + 1) + 10);
        if (!mix[h]) continue;
        for (i = 0; i < N; i++) {
            int32_t e = i < a3 ? env * i / (a3 + 1) : env;
            acc[i] += SINE(ph) * e >> 15;
            ph += inc;
            if (i >= a3) env = (int32_t)(((int64_t)env * k) >> 16);
        }
    }
}

void ow_synth_clang(OwSynth *s, int at, const int *hz, int n, int tau, int amp)
{
    int i;
    for (i = 0; i < n; i++) ow_synth_knock(s, at, hz[i], 100, tau * (n - i) / n + 8, amp / (i + 1) + amp / 4);
}

void ow_synth_bake_need(const uint16_t *rate, const uint16_t *ms, int count, uint32_t *pcm_samples, uint32_t *work_samples)
{
    uint32_t total = 0, most = 0, len;
    int f;
    for (f = 0; f < count; f++) {
        len = (uint32_t)rate[f] * ms[f] / 1000u;
        total += len;
        if (len > most) most = len;
    }
    if (pcm_samples) *pcm_samples = total;
    if (work_samples) *work_samples = most;
}

void ow_synth_bake(OwSample *out, int count, const uint16_t *rate, const uint16_t *ms,
                   OwSynthMaker make, void *user, int16_t *pcm, int32_t *work)
{
    uint32_t at = 0;
    int f, i;
    for (f = 0; f < count; f++) {
        OwSynth s;
        uint32_t len = (uint32_t)rate[f] * ms[f] / 1000u;
        int32_t peak = 1, N;
        int64_t gain;
        int16_t *p = pcm + at;
        ow_synth_begin(&s, work, (int)len, rate[f] ? (int)rate[f] : 1, (0x9E3779B9u ^ (uint32_t)f * 0x85EBCA77u) | 1u);
        if (make && rate[f]) make(&s, f, user);
        N = s.n < 0 ? 0 : s.n > (int)len ? (int)len : s.n;
        for (i = 0; i < N; i++) {
            int32_t a = work[i] < 0 ? -work[i] : work[i];
            if (a > peak) peak = a;
        }
        gain = ((int64_t)OW_SYNTH_PEAK << 16) / peak;
        for (i = 0; i < N; i++) {
            int32_t v = (int32_t)(((int64_t)work[i] * gain) >> 16);
            if (N - i < 32 && !s.loop) v = v * (N - i) / 32;    /* no click at the end */
            p[i] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
        out[f].pcm = p;
        out[f].len = (uint32_t)N;
        out[f].rate = rate[f];
        at += (uint32_t)N;                          /* a shortened effect leaves the end unused */
    }
}
