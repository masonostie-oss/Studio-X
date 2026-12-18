/* ow-core mixer: see ow_mix.h. Moved from Voxel-X 0.9.4 app/sound.c; the same samples for the same calls.
 * SPDX-License-Identifier: MIT */
#include "ow_mix.h"
#include <string.h>

static int clamp100(int v) { return v < 0 ? 0 : v > 100 ? 100 : v; }

void ow_mix_init(OwMix *m, int rate)
{
    memset(m, 0, sizeof(*m));
    m->rate = rate > 0 ? rate : 16384;
    m->master = 100;
    m->music_vol = 70;
    m->effects = 100;
    m->seed = 0x2545F491u;
    m->music_level = 256;
}

void ow_mix_volume(OwMix *m, int master, int music, int effects)
{
    m->master = clamp100(master);
    m->music_vol = clamp100(music);
    m->effects = clamp100(effects);
}

uint32_t ow_mix_rand(OwMix *m)
{
    uint32_t x = m->seed;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return m->seed = x;
}

uint32_t ow_mix_vary(OwMix *m, int lo_pct, int hi_pct)
{
    return (uint32_t)(65536 * lo_pct / 100 + (int)(ow_mix_rand(m) % (uint32_t)(65536 * (hi_pct - lo_pct) / 100 + 1)));
}

int ow_mix_play(OwMix *m, const int16_t *pcm, uint32_t len, uint32_t rate, int32_t vol, uint32_t pitch)
{
    OwMixVoice *v = NULL;
    int i;
    if (m->rate <= 0 || !pcm || !len || vol <= 0) return -1;
    for (i = 0; i < OW_MIX_VOICES; i++) if (!m->voice[i].on) { v = &m->voice[i]; break; }
    if (!v) {                                      /* all busy: the quietest makes way, if this is louder */
        v = &m->voice[0];
        for (i = 1; i < OW_MIX_VOICES; i++) if (m->voice[i].vol < v->vol) v = &m->voice[i];
        if (v->vol > vol) return -1;
    }
    v->pcm = pcm;
    v->len = len;
    v->pos = 0;
    v->step = (uint32_t)(((uint64_t)rate * pitch) / (uint32_t)m->rate);
    v->vol = vol > 512 ? 512 : vol;
    v->loop = 0;
    v->on = 1;
    return (int)(v - m->voice);
}

void ow_mix_ambience(OwMix *m, const int16_t *pcm, uint32_t len, uint32_t rate)
{
    int32_t vol = m->amb.vol;
    memset(&m->amb, 0, sizeof(m->amb));
    m->amb.vol = vol;
    if (!pcm || len < 2 || m->rate <= 0) return;
    m->amb.pcm = pcm;
    m->amb.len = len;
    m->amb.step = (uint32_t)(((uint64_t)rate << 16) / (uint32_t)m->rate);
    m->amb.loop = 1;
    m->amb.on = 1;
}

void ow_mix_ambience_level(OwMix *m, int32_t vol) { m->amb.vol = vol < 0 ? 0 : vol > 512 ? 512 : vol; }

void ow_mix_music(OwMix *m, OwMixMusic fn, void *user)
{
    m->music = fn;
    m->music_user = user;
    m->music_level = 256;
    m->fade = m->fade_len = 0;
    m->music_ended = 0;
    m->music_gen++;
}

void ow_mix_music_level(OwMix *m, int32_t level) { m->music_level = level < 0 ? 0 : level > 256 ? 256 : level; }

void ow_mix_music_stop(OwMix *m)
{
    m->music = NULL;
    m->music_user = NULL;
    m->fade = m->fade_len = 0;
    m->music_gen++;
}

void ow_mix_music_fade(OwMix *m, int32_t samples)
{
    if (!m->music || m->fade_len) return;
    if (samples <= 0) { ow_mix_music_stop(m); return; }
    m->fade = m->fade_len = samples;
}

int ow_mix_music_on(const OwMix *m) { return m->music != NULL; }

void ow_mix_idle(OwMix *m, OwMixIdle fn, void *user) { m->idle = fn; m->idle_user = user; }

static uint32_t isqrt(uint64_t v)
{
    uint64_t r = 0, b = (uint64_t)1 << 62;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return (uint32_t)r;
}

int32_t ow_mix_near(int32_t dx, int32_t dy, int32_t dz, uint32_t range)
{
    uint64_t sq = (uint64_t)((int64_t)dx * dx) + (uint64_t)((int64_t)dy * dy) + (uint64_t)((int64_t)dz * dz);
    uint32_t d = isqrt(sq);
    if (d >= range) return 0;
    return (int32_t)(256 - (uint64_t)d * 256 / range);
}

int ow_mix_voices(const OwMix *m)
{
    int i, n = 0;
    for (i = 0; i < OW_MIX_VOICES; i++) n += m->voice[i].on;
    return n;
}

/* one voice into the sum: linear between samples, vol Q8 */
static void mix_voice(OwMixVoice *v, int32_t *sum, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        uint32_t k = v->pos >> 16;
        int32_t s0, s1;
        if (k + 1 >= v->len) {
            if (!v->loop) { v->on = 0; return; }
            v->pos -= (v->len - 1) << 16;
            k = v->pos >> 16;
        }
        s0 = v->pcm[k]; s1 = v->pcm[k + 1];
        sum[i] += (s0 + (((s1 - s0) * (int32_t)((v->pos >> 4) & 0xFFF)) >> 12)) * v->vol;
        v->pos += v->step;
    }
}

void ow_mix_render(OwMix *m, int16_t *out, int frames)
{
    int32_t *sum = m->sum;
    int16_t *mus = m->mus;
    /* the gains once per call, so no division runs per sample */
    int32_t fxg = m->master * m->effects * 65536 / (256 * 10000);   /* Q16, applied to the Q8 voice sum */
    int32_t mug = m->master * m->music_vol * 4096 / 10000;          /* Q12 */
    while (frames > 0) {
        int n = frames < OW_MIX_CHUNK ? frames : OW_MIX_CHUNK, i, j, any = 0;
        memset(sum, 0, sizeof(m->sum));
        for (j = 0; j < OW_MIX_VOICES; j++) if (m->voice[j].on) { mix_voice(&m->voice[j], sum, n); any = 1; }
        if (m->amb.on && m->amb.vol > 0) { mix_voice(&m->amb, sum, n); any = 1; }
        /* (sum * fxg) >> 16 without a 64-bit multiply: fxg is 0..256, so with sum = hi * 65536 + lo
         * (lo 0..65535) it is hi * fxg + (lo * fxg >> 16) exactly; with nothing playing the sum stays 0 */
        if (any) for (i = 0; i < n; i++) sum[i] = (sum[i] >> 16) * fxg + (int32_t)(((uint32_t)sum[i] & 0xFFFFu) * (uint32_t)fxg >> 16);
        if (m->music) {
            uint32_t gen = m->music_gen;
            int fading = m->fade_len != 0, got;
            int32_t g = mug * m->music_level >> 8;     /* the level and fade as the chunk starts */
            if (fading) g = (int32_t)((int64_t)g * m->fade / m->fade_len);   /* once a chunk is smooth enough */
            got = m->music(m->music_user, mus, n);
            if (got < 0) got = 0;
            if (got > n) got = n;
            if (fading && m->music_gen == gen) {
                m->fade -= n;
                if (m->fade <= 0) { ow_mix_music_stop(m); got = 0; }
            }
            for (i = 0; i < got; i++) sum[i] += mus[i] * g >> 12;
            if (got < n && m->music && m->music_gen == gen) {   /* it ended by itself */
                ow_mix_music_stop(m);
                m->music_ended = 1;
            }
        } else if (m->idle) m->idle(m->idle_user, m, n);
        for (i = 0; i < n; i++) {                  /* a soft knee above 24000, then a hard stop */
            int32_t s = sum[i];
            if (s > 24000) s = 24000 + (s - 24000) / 4;
            else if (s < -24000) s = -24000 + (s + 24000) / 4;
            out[i] = (int16_t)(s > 32767 ? 32767 : s < -32767 ? -32767 : s);
        }
        out += n;
        frames -= n;
    }
}

void ow_mix_fill(void *mix, int16_t *out, int frames) { ow_mix_render((OwMix *)mix, out, frames); }
