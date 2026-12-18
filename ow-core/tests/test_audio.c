/* ow-core audio tests: songs, the effect synth and the mixer, with nothing from any game (the songs are
 * tests/demo_songs.c). Prints "audio check" over every sample made, so a change that moves a sample shows.
 * SPDX-License-Identifier: MIT */
#include "ow_song.h"
#include "ow_synth.h"
#include "ow_mix.h"
#include "ow_crc.h"
#include <stdio.h>
#include <string.h>

extern const OwSongDef *const ow_song_table;
extern const int ow_song_count;

static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, m); fails++; } } while (0)
static uint32_t check;                     /* the audio check: a CRC over every sample the tests make */

static int iabs(int v) { return v < 0 ? -v : v; }

/* ---------------------------------------------------------------- songs */
/* renders a whole song in chunks of `chunk` (0: odd sizes); returns its CRC, and its peak and last sample */
static uint32_t render(const OwSongDef *d, uint32_t id, int rate, uint32_t seed, int chunk, int *peak, int *last, int *early)
{
    static int16_t buf[1000];
    OwSong s;
    uint32_t crc = 0, at = 0;
    int n, k = 0, i;
    ow_song_start(&s, d, id, rate, seed);
    *peak = *last = *early = 0;
    while ((n = ow_song_render(&s, buf, chunk ? chunk : 1 + (k * 37) % 997)) > 0) {
        for (i = 0; i < n; i++) {
            if (iabs(buf[i]) > *peak) *peak = iabs(buf[i]);
            if (at + (uint32_t)i < 64 && iabs(buf[i]) > 300) *early = 1;
        }
        *last = buf[n - 1];
        crc = ow_crc32(crc, buf, (size_t)n * 2);
        at += (uint32_t)n;
        k++;
    }
    CHECK(at == s.len && ow_song_render(&s, buf, 10) == 0, "a song renders exactly its length, then nothing");
    return crc;
}

static void test_songs(void)
{
    OwSong s;
    int16_t b[16];
    int i, peak, last, early, p2, l2, e2;
    for (i = 0; i < ow_song_count; i++) {
        const OwSongDef *d = &ow_song_table[i];
        uint32_t a, c;
        if (!d->form[0]) continue;
        a = render(d, (uint32_t)i, 16384, 1, 1000, &peak, &last, &early);
        CHECK(render(d, (uint32_t)i, 16384, 1, 0, &p2, &l2, &e2) == a, "the same samples whatever the chunk size");
        CHECK(peak >= 2000 && peak <= 12000, "a song is heard and keeps the mixer's headroom");
        CHECK(last == 0 && !early, "a song fades in from silence and out to silence");
        c = render(d, (uint32_t)i, 16384, 2, 1000, &p2, &l2, &e2);
        CHECK(c != a, "another seed changes the details");
        CHECK(render(d, (uint32_t)i + 100, 16384, 1, 1000, &p2, &l2, &e2) != a, "the id is part of the seed");
        check = ow_crc32(check, &a, 4);
        a = render(d, (uint32_t)i, 22050, 7, 512, &p2, &l2, &e2);
        check = ow_crc32(check, &a, 4);
        printf("song %-8s peak %5d  crc %08X\n", d->name, peak, (unsigned)a);
    }
    ow_song_start(&s, NULL, 0, 16384, 1);
    CHECK(s.len == 0 && ow_song_render(&s, b, 16) == 0, "no song: nothing");
    ow_song_start(&s, &ow_song_table[1], 1, 3000, 1);
    CHECK(s.len == 0 && ow_song_render(&s, b, 16) == 0, "a rate under 4000: nothing");
    ow_song_start(&s, &ow_song_table[1], 1, 16384, 1);
    CHECK(ow_song_feed(&s, b, 16) == 16 && s.pos == 16, "ow_song_feed renders");
}

/* ---------------------------------------------------------------- effects */
enum { E_THUD, E_RUSH, E_BLIP, E_CALL, E_STRING, E_BELL, E_HUM, E_COUNT };
static const uint16_t E_RATE[E_COUNT] = { 11025, 11025, 16384, 8192, 11025, 11025, 6000 };
static const uint16_t E_MS[E_COUNT]   = {   300,   500,    80,  400,   600,   400,  700 };

static void make(OwSynth *s, int e, void *user)
{
    static const int MIX[4] = { 100, 40, 20, 5 }, METAL[3] = { 610, 1530, 2470 };
    OwVox v;
    OwSvf f;
    int i, k;
    (void)user;
    memset(&v, 0, sizeof(v));
    switch (e) {
    case E_THUD: ow_synth_knock(s, 0, 140, 50, 40, 26000); ow_synth_hiss(s, 0, 60, 1, 15, OW_SVF_LOW, 800, 500, 80, 0, 9000); break;
    case E_RUSH: ow_synth_hiss(s, 0, 500, 120, 90, OW_SVF_BAND, 400, 2400, 90, 10, 24000);
                 for (k = 0; k < 6; k++) ow_synth_bubble(s, 50 + (int)ow_synth_rnd(s, 300), 300 + (int)ow_synth_rnd(s, 500), 15, 8000);
                 break;
    case E_BLIP: v.hz0 = 500 * 16; v.hz1 = 1200 * 16; v.f1 = 900; v.f2 = 1800; v.q = 50; v.wave = 2; v.att = 2; v.rel_pct = 60;
                 ow_synth_voice(s, 0, 70, &v, 24000); break;
    case E_CALL: v.hz0 = 240 * 16; v.hz1 = 200 * 16; v.f1 = 700; v.f2 = 1400; v.q = 25; v.breath = 20; v.wave = 1; v.att = 30;
                 v.vib = 6; v.vib_pct = 3; v.am = 8; v.am_pct = 40; v.rel_pct = 40;
                 ow_synth_voice(s, 0, 380, &v, 26000); break;
    case E_STRING: ow_synth_pluck(s, 262 * 16, 300, MIX, 24000); break;
    case E_BELL: ow_synth_clang(s, 0, METAL, 3, 120, 20000); break;
    default: {                             /* a hum that loops: its ends blended, as a game's rain is */
        uint32_t p = 0;
        int x = ow_synth_ms(s, 50);
        s->loop = 1;
        ow_svf_init(&f, s->rate, 300, 40);
        for (i = 0; i < s->n; i++) {
            s->acc[i] += ow_svf_run(&f, ow_synth_saw(p) / 2 + ow_synth_noise(s) / 8, OW_SVF_LOW) * 3 / 4;
            p += ow_synth_inc(s, 110 * 16);
        }
        s->n -= x;
        for (i = 0; i < x; i++) s->acc[i] = (int32_t)(((int64_t)s->acc[i] * i + (int64_t)s->acc[s->n + i] * (x - i)) / x);
        break;
    }
    }
}

static OwSample fx[E_COUNT];
static int16_t fx_pcm[40000];
static int32_t work[12000];

static void test_effects(void)
{
    static int16_t again[40000];
    OwSample fx2[E_COUNT];
    uint32_t need, most, used = 0, crc;
    int e, i;
    ow_synth_bake_need(E_RATE, E_MS, E_COUNT, &need, &most);
    CHECK(need <= sizeof(fx_pcm) / 2 && most <= sizeof(work) / 4, "the test's memory is enough");
    CHECK(most == 6615 && need == 3307 + 5512 + 1310 + 3276 + 6615 + 4410 + 4200, "the memory a bake needs");
    ow_synth_bake(fx, E_COUNT, E_RATE, E_MS, make, NULL, fx_pcm, work);
    for (e = 0; e < E_COUNT; e++) {
        int peak = 0, at = 0;
        for (i = 0; i < (int)fx[e].len; i++) if (iabs(fx[e].pcm[i]) > peak) { peak = iabs(fx[e].pcm[i]); at = i; }
        CHECK(fx[e].rate == E_RATE[e] && fx[e].pcm == fx_pcm + used, "effects follow one another in the memory");
        CHECK(peak <= OW_SYNTH_PEAK + 1 && (peak >= OW_SYNTH_PEAK - 2 || (int)fx[e].len - at <= 32), "each effect is levelled to the same peak");
        if (e != E_HUM) CHECK(iabs(fx[e].pcm[fx[e].len - 1]) <= OW_SYNTH_PEAK / 32 + 1, "a one-shot fades out at its end");
        used += fx[e].len;
    }
    CHECK(fx[E_HUM].len == 4200 - 300 && iabs(fx[E_HUM].pcm[fx[E_HUM].len - 1]) > 100, "the loop is shortened and not faded");
    crc = ow_crc32(0, fx_pcm, used * 2);
    ow_synth_bake(fx2, E_COUNT, E_RATE, E_MS, make, NULL, again, work);
    CHECK(ow_crc32(0, again, used * 2) == crc, "a bake makes the same samples each time");
    check = ow_crc32(check, &crc, 4);
    printf("effects: %d made, %u samples, crc %08X\n", E_COUNT, (unsigned)used, (unsigned)crc);
}

/* ---------------------------------------------------------------- the mixer */
static int16_t loud[4096], ramp[1024];
static int src_calls, idle_calls, src_left;
static int const_src(void *user, int16_t *out, int n)   /* user: the sample value; ends after src_left */
{
    int i, k = n < src_left ? n : src_left;
    for (i = 0; i < k; i++) out[i] = (int16_t)(intptr_t)user;
    src_left -= k;
    src_calls++;
    return k;
}
static int second_src(void *user, int16_t *out, int n) { int i; (void)user; for (i = 0; i < n; i++) out[i] = 1000; return n; }
static int chain_src(void *user, int16_t *out, int n)   /* plays 300 samples, then hands over to second_src */
{
    OwMix *m = (OwMix *)user;
    int i, k = n < src_left ? n : src_left;
    for (i = 0; i < k; i++) out[i] = 2000;
    src_left -= k;
    if (k < n) ow_mix_music(m, second_src, NULL);
    return k;
}
static void count_idle(void *user, OwMix *m, int n) { (void)user; (void)m; (void)n; idle_calls++; }

static void test_mix(void)
{
    static OwMix m;
    static int16_t out[16384];
    int i, v, lo = 0, hi = 0, prev;
    uint32_t crc;
    for (i = 0; i < 4096; i++) loud[i] = (int16_t)(i & 64 ? 32767 : -32767);
    for (i = 0; i < 1024; i++) ramp[i] = (int16_t)(i * 30);

    /* the knee and the hard stop: one voice at full scale passes 1:1 below 24000 and is bent above it */
    ow_mix_init(&m, 16384);
    ow_mix_volume(&m, 100, 100, 100);
    for (i = 0; i < 4; i++) ramp[i] = 28000;
    ow_mix_play(&m, ramp, 1024, 16384, 256, 65536);
    ow_mix_render(&m, out, 8);
    CHECK(out[0] == 25000 && out[3] == 25000, "the soft knee: 28000 comes out as 24000 + 4000 / 4");
    for (i = 0; i < 4; i++) ramp[i] = (int16_t)(i * 30);
    ow_mix_init(&m, 16384);
    ow_mix_volume(&m, 100, 100, 100);
    for (v = 0; v < OW_MIX_VOICES; v++) ow_mix_play(&m, loud, 4096, 16384, 512, 65536 + (uint32_t)v * 97);
    ow_mix_ambience(&m, loud, 4096, 11025);
    ow_mix_ambience_level(&m, 512);
    src_left = 1 << 30;
    ow_mix_music(&m, const_src, (void *)(intptr_t)12000);
    ow_mix_render(&m, out, 16384);
    for (i = 0; i < 16384; i++) { if (out[i] < lo) lo = out[i]; if (out[i] > hi) hi = out[i]; }
    CHECK(lo == -32767 && hi == 32767, "every voice at full: the limiter holds at +-32767, never -32768");
    CHECK(m.amb.on && ow_mix_voices(&m) == 0, "one-shots end, the ambience loops on");
    crc = ow_crc32(0, out, sizeof(out));

    /* voice stealing: the quietest makes way, but only for a louder sound */
    ow_mix_init(&m, 22050);
    for (v = 0; v < OW_MIX_VOICES; v++) CHECK(ow_mix_play(&m, ramp, 1024, 22050, 100 + (v * 7) % 16, 65536) == v, "free voices first");
    CHECK(ow_mix_play(&m, ramp, 1024, 22050, 90, 65536) == -1, "a quieter sound waits out a full mixer");
    v = ow_mix_play(&m, ramp, 1024, 22050, 200, 65536);
    CHECK(v >= 0 && m.voice[v].vol == 200 && ow_mix_voices(&m) == OW_MIX_VOICES, "a louder sound takes a voice");
    for (i = 0; i < OW_MIX_VOICES; i++) CHECK(m.voice[i].vol != 100, "the quietest (100) was the one taken");
    v = ow_mix_play(&m, ramp, 1024, 22050, 9999, 65536);
    CHECK(v >= 0 && m.voice[v].vol == 512, "volume held at 512");
    CHECK(ow_mix_play(&m, NULL, 10, 22050, 100, 65536) == -1 && ow_mix_play(&m, ramp, 0, 22050, 100, 65536) == -1
          && ow_mix_play(&m, ramp, 10, 22050, 0, 65536) == -1, "nothing to play: no voice");
    ow_mix_render(&m, out, 2048);
    CHECK(ow_mix_voices(&m) == 0, "voices end with their samples");
    v = ow_mix_play(&m, ramp, 1024, 11025, 256, 131072);
    CHECK(m.voice[v].step == 65536, "pitch 2.0 at half the rate: one sample a sample");

    /* the music fade: falls once a chunk, reaches zero, then the music is gone and the idle hook runs */
    ow_mix_init(&m, 16384);
    ow_mix_volume(&m, 100, 100, 0);
    ow_mix_idle(&m, count_idle, NULL);
    src_left = 1 << 30;
    src_calls = idle_calls = 0;
    ow_mix_music(&m, const_src, (void *)(intptr_t)8000);
    ow_mix_render(&m, out, 512);
    CHECK(out[0] == 8000 * 4096 / 4096 && out[511] == 8000 && idle_calls == 0, "full music level");
    ow_mix_music_fade(&m, 16384);
    ow_mix_render(&m, out, 16384);
    prev = 8001;
    for (i = 0; i < 16384; i += OW_MIX_CHUNK) { CHECK(out[i] <= prev, "the fade only falls"); prev = out[i]; }
    CHECK(out[16383] == 0 && !ow_mix_music_on(&m) && !m.music_ended, "the fade reaches silence and stops the music");
    CHECK(out[OW_MIX_CHUNK * 32] > 3900 && out[OW_MIX_CHUNK * 32] < 4100, "halfway through, half as loud");
    ow_mix_render(&m, out, 1024);
    CHECK(idle_calls == 4, "the idle hook runs for each chunk without music");

    /* the level, a music that ends by itself, and a hand-over to the next */
    ow_mix_music(&m, const_src, (void *)(intptr_t)8000);
    ow_mix_music_level(&m, 128);
    src_left = 300;
    ow_mix_render(&m, out, 1024);
    CHECK(out[0] == 4000 && out[299] == 4000 && out[300] == 0 && !ow_mix_music_on(&m) && m.music_ended, "half level, then the end");
    src_left = 300;
    ow_mix_music(&m, chain_src, &m);
    ow_mix_render(&m, out, 1024);
    CHECK(out[299] == 2000 && out[300] == 0 && out[511] == 0 && out[512] == 1000 && ow_mix_music_on(&m) && !m.music_ended,
          "a music that ends can hand over; the next plays from the next chunk");
    ow_mix_music_stop(&m);
    CHECK(!ow_mix_music_on(&m), "stopped");

    /* gains: master 50 and music 50 make a quarter */
    ow_mix_volume(&m, 50, 50, 50);
    src_left = 1 << 30;
    ow_mix_music(&m, const_src, (void *)(intptr_t)8000);
    ow_mix_render(&m, out, 16);
    CHECK(out[0] == 2000, "master and music volumes multiply");

    /* distance and jitter */
    CHECK(ow_mix_near(0, 0, 0, 160) == 256 && ow_mix_near(80, 0, 0, 160) == 128 && ow_mix_near(0, -160, 0, 160) == 0, "near");
    CHECK(ow_mix_near(30, 40, 0, 100) == 128 && ow_mix_near(2000000000, 2000000000, 2000000000, 0xFFFFFFFFu) > 0, "near: no overflow");
    CHECK(ow_mix_near(5, 5, 5, 0) == 0, "near: range 0 is silent");
    for (i = 0; i < 1000; i++) {
        uint32_t p = ow_mix_vary(&m, 90, 110);
        CHECK(p >= 65536 * 90 / 100 && p <= 65536 * 110 / 100 + 1, "jitter within its range");
    }
    check = ow_crc32(check, &crc, 4);
    printf("mixer: limiter, stealing, fade, hand-over ok, crc %08X\n", (unsigned)crc);
}

/* ---------------------------------------------------------------- all together: effects and a song in the mixer */
static void test_scene(void)
{
    static OwMix m;
    static OwSong song;
    static int16_t out[1536];
    uint32_t crc = 0;
    int t;
    ow_mix_init(&m, 16384);
    ow_mix_volume(&m, 90, 80, 100);
    ow_mix_ambience(&m, fx[E_HUM].pcm, fx[E_HUM].len, fx[E_HUM].rate);
    ow_song_start(&song, &ow_song_table[3], 3, 16384, 42);
    ow_mix_music(&m, ow_song_feed, &song);
    for (t = 0; t < 400; t++) {                       /* 400 frames of a DSi-sized call */
        if (t % 9 == 0) ow_mix_play(&m, fx[t / 9 % 6].pcm, fx[t / 9 % 6].len, fx[t / 9 % 6].rate, 120 + t % 100, ow_mix_vary(&m, 85, 115));
        if (t == 100) ow_mix_ambience_level(&m, 90);
        if (t == 300) ow_mix_music_fade(&m, 16384);
        ow_mix_render(&m, out, 1536 - (t & 3));
        crc = ow_crc32(crc, out, (size_t)(1536 - (t & 3)) * 2);
    }
    CHECK(!ow_mix_music_on(&m), "the song faded out");
    check = ow_crc32(check, &crc, 4);
    printf("scene: %08X\n", (unsigned)crc);
}

int main(void)
{
    test_songs();
    test_effects();
    test_mix();
    test_scene();
    printf("audio check: %08X\n", (unsigned)check);
    if (fails) { printf("%d audio checks failed\n", fails); return 1; }
    printf("audio: all checks passed\n");
    return 0;
}
