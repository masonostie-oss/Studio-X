/* ow-core mixer: mono 16-bit output from 16 effect voices, one looping ambience voice and one music source.
 * Voices read signed 16-bit samples at any rate, linear between samples, pitch Q16; when all are busy the
 * quietest makes way for a louder one. Master, music and effects volumes are turned into gains once per call,
 * so no division and no 64-bit multiply runs per sample (the DSi's CPU has neither in hardware). The sum goes
 * through a soft knee above 24000 and then a hard stop at 32767. All state is in OwMix; there are no globals.
 * Moved from Voxel-X 0.9.4 (app/sound.c); what a game plays, and when, stays in the game.
 * SPDX-License-Identifier: MIT */
#ifndef OW_MIX_H
#define OW_MIX_H
#include <stdint.h>

#define OW_MIX_VOICES 16
#define OW_MIX_CHUNK  256            /* the mixer works in pieces of this many samples */

typedef struct { const int16_t *pcm; uint32_t len, pos, step; int32_t vol; int on, loop; } OwMixVoice;
struct OwMix;
/* the music: writes up to n samples (n <= OW_MIX_CHUNK) and returns how many. Fewer than n means it ended:
 * the rest of the chunk is silent and the slot empties, unless the source handed over to another by calling
 * ow_mix_music from inside this call (the new one plays from the next chunk). ow_song_feed fits this. */
typedef int (*OwMixMusic)(void *user, int16_t *out, int n);
/* called for each chunk in which no music played, e.g. to count down to the next song and start it */
typedef void (*OwMixIdle)(void *user, struct OwMix *m, int n);

typedef struct OwMix {
    OwMixVoice voice[OW_MIX_VOICES], amb;
    int rate;                           /* the output rate */
    int master, music_vol, effects;     /* 0..100 */
    uint32_t seed;                      /* the mixer's own xorshift, for pitch jitter (ow_mix_vary, ow_mix_rand) */
    OwMixMusic music;                   /* the playing music, NULL none */
    void *music_user;
    int32_t music_level;                /* Q8, 256 full: e.g. how near a jukebox is; read each chunk */
    int32_t fade, fade_len;             /* fading out: fade of fade_len samples left (fade_len 0: no fade) */
    int music_ended;                    /* set when the music ended by itself; the game clears it */
    uint32_t music_gen;                 /* counts music starts and stops (to see a hand-over) */
    OwMixIdle idle;
    void *idle_user;
    int32_t sum[OW_MIX_CHUNK];          /* working buffers */
    int16_t mus[OW_MIX_CHUNK];
} OwMix;

/* everything off; volumes 100 / 70 / 100; rate is the output rate */
void ow_mix_init(OwMix *m, int rate);
void ow_mix_volume(OwMix *m, int master, int music, int effects);   /* 0..100 each */
/* starts pcm (len samples made at `rate` Hz) on a free voice at vol (256 full, held at 512) and pitch
 * (Q16, 65536 = as made). With every voice busy the quietest makes way if it is no louder. The voice, or -1 */
int  ow_mix_play(OwMix *m, const int16_t *pcm, uint32_t len, uint32_t rate, int32_t vol, uint32_t pitch);
/* the ambience: one looping sample (len 2 or more), silent until it has a level */
void ow_mix_ambience(OwMix *m, const int16_t *pcm, uint32_t len, uint32_t rate);
void ow_mix_ambience_level(OwMix *m, int32_t vol);                  /* Q8, 0 = silent */
/* music: play fn now in place of any other (level 256, no fade); fade it out over `samples`
 * (if it is not already fading; 0 or less stops it); stop it at once */
void ow_mix_music(OwMix *m, OwMixMusic fn, void *user);
void ow_mix_music_level(OwMix *m, int32_t level);
void ow_mix_music_fade(OwMix *m, int32_t samples);
void ow_mix_music_stop(OwMix *m);
int  ow_mix_music_on(const OwMix *m);
void ow_mix_idle(OwMix *m, OwMixIdle fn, void *user);
/* the mixer's random numbers: xorshift32, and a pitch spread lo_pct..hi_pct per cent of 1.0 as Q16 */
uint32_t ow_mix_rand(OwMix *m);
uint32_t ow_mix_vary(OwMix *m, int lo_pct, int hi_pct);
/* loudness by distance: 256 at 0 falling straight to 0 at `range`, the distance from dx, dy, dz in the same
 * unit as range (Voxel-X: 1/16 blocks). Whole numbers, an integer square root, no game types */
int32_t ow_mix_near(int32_t dx, int32_t dy, int32_t dz, uint32_t range);
int  ow_mix_voices(const OwMix *m);                                 /* effect voices playing */
/* mixes `frames` samples into out */
void ow_mix_render(OwMix *m, int16_t *out, int frames);
/* the same with the shape a platform's audio output calls (mix is an OwMix *) */
void ow_mix_fill(void *mix, int16_t *out, int frames);
#endif
