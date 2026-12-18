/* ow-core effect synth: the building blocks a game makes its sound effects from, once at start-up: a table
 * sine, noise, triangle and saw, an exponential fall, a state-variable filter, and ready-made strokes (a
 * struck sine, filtered noise, a bubble, a formant voice for creatures, a pluck and a metal clang). A game
 * writes one maker per effect from these; ow_synth_bake runs them all and levels each to a common peak.
 * Integer only, no allocation: the caller hands over the memory (ow_synth_bake_need says how much).
 * Moved from Voxel-X 0.9.4 (app/sound.c) unchanged in what it writes. Amplitudes are Q15 (32767 full),
 * phases 32-bit (2^32 one turn), frequencies in Hz unless a name says hz16 (Hz * 16).
 * SPDX-License-Identifier: MIT */
#ifndef OW_SYNTH_H
#define OW_SYNTH_H
#include <stdint.h>

/* the effect being made: makers add samples into acc[0..n-1] */
typedef struct OwSynth {
    int32_t *acc;       /* the effect's samples while it is made */
    int n;              /* how many; a maker may shorten it (a loop that blends its ends) */
    int rate;           /* its sample rate */
    int loop;           /* a maker sets 1 for a looping effect: the bake then leaves its end unfaded */
    uint32_t inc_k;     /* 2^28 / rate, so no division runs per sample (the DSi's CPU has no divider) */
    uint32_t seed;      /* the noise generator (xorshift, never 0) */
} OwSynth;

/* makes acc (n samples, zeroed here) the effect being made at `rate` Hz, with noise from seed */
void     ow_synth_begin(OwSynth *s, int32_t *acc, int n, int rate, uint32_t seed);
int32_t  ow_synth_noise(OwSynth *s);                   /* -32768..32767 */
uint32_t ow_synth_rnd(OwSynth *s, uint32_t n);         /* 0..n-1 from the same noise; 0 when n is 0 */
int32_t  ow_synth_sine(uint32_t ph);                   /* Q15 */
int32_t  ow_synth_tri(uint32_t ph);
int32_t  ow_synth_saw(uint32_t ph);
uint32_t ow_synth_inc(const OwSynth *s, int32_t hz16); /* the phase step a sample for hz16 = Hz * 16 */
int      ow_synth_ms(const OwSynth *s, int ms);        /* samples in ms */
int32_t  ow_synth_fall(const OwSynth *s, int tau);     /* the Q16 factor a sample for a fall with time constant tau ms */

/* a state-variable filter (Chamberlin): low, band and high pass at once. It runs twice a sample (as at twice
 * the rate), so it stays stable up to a third of the rate; higher settings are held there */
enum { OW_SVF_LOW, OW_SVF_BAND, OW_SVF_HIGH };
typedef struct { int32_t lo, bp, f, q; int rate; } OwSvf;
void    ow_svf_init(OwSvf *f, int rate, int hz, int q_pct);   /* q_pct: damping in per cent, lower rings more */
void    ow_svf_hz(OwSvf *f, int hz);                           /* moves the centre */
int32_t ow_svf_run(OwSvf *f, int32_t in, int mode);            /* one sample through it; mode OW_SVF_ */

/* ---- strokes; at, len, att and tau in ms; amp Q15 */
/* a struck sine at `at`: hz falling to hz * end_pct / 100, dying with time constant tau */
void ow_synth_knock(OwSynth *s, int at, int hz, int end_pct, int tau, int amp);
/* filtered noise from at for len: attack att, then falling with tau (0 = held), through a filter in mode whose
 * centre goes from hz0 to hz1; grain: 0 smooth, else a chance in 100 a sample to jump to a new loudness (crunch) */
void ow_synth_hiss(OwSynth *s, int at, int len, int att, int tau, int mode, int hz0, int hz1, int q_pct, int grain, int amp);
/* a sine whose pitch rises quickly as it dies, as a bubble does */
void ow_synth_bubble(OwSynth *s, int at, int hz, int tau, int amp);
/* a voice for creatures: a buzzing source gliding hz0 -> hz1 (both Hz * 16) through two formant bands f1, f2
 * (Hz) with damping q, plus breath (noise, per cent); attack att ms, release the last rel_pct of it;
 * vibrato vib Hz of vib_pct per cent; tremolo am Hz of am_pct per cent; wave 0 saw, 1 pulse, 2 triangle */
typedef struct { int hz0, hz1, f1, f2, q, breath, att, vib, vib_pct, am, am_pct, wave, rel_pct; } OwVox;
void ow_synth_voice(OwSynth *s, int at, int len, const OwVox *v, int amp);
/* a plucked tone over the whole effect: harmonics 1-4 at mix[h] per cent, each dying at its own rate */
void ow_synth_pluck(OwSynth *s, int hz16, int tau, const int *mix, int amp);
/* n inharmonic partials (Hz) struck together: metal */
void ow_synth_clang(OwSynth *s, int at, const int *hz, int n, int tau, int amp);

/* ---- making a game's whole table of effects */
#define OW_SYNTH_PEAK 26000          /* every effect is levelled to this peak; play volumes set how loud */
typedef struct { const int16_t *pcm; uint32_t len, rate; } OwSample;
/* makes effect `index` into s (ow_synth_begin has been called: s->rate, s->n, zeroed s->acc) */
typedef void (*OwSynthMaker)(OwSynth *s, int index, void *user);
/* the memory a bake of `count` effects needs: pcm samples (int16_t) in all, and work samples (int32_t)
 * for the longest. Effect i is rate[i] Hz for ms[i] milliseconds */
void ow_synth_bake_need(const uint16_t *rate, const uint16_t *ms, int count, uint32_t *pcm_samples, uint32_t *work_samples);
/* makes every effect: noise seeded per index, then levelled to OW_SYNTH_PEAK, the last 32 samples faded
 * unless the maker set loop. out[i] points into pcm, one after another; a maker that shortened its effect
 * leaves that much of the end of pcm unused */
void ow_synth_bake(OwSample *out, int count, const uint16_t *rate, const uint16_t *ms,
                   OwSynthMaker make, void *user, int16_t *pcm, int32_t *work);
#endif
