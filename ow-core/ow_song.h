/* ow-core songs: a small integer FM synth that plays a song written as note strings. Six voices (two pads,
 * bass, lead, arpeggio and an echo of the lead), a table sine, attack-decay-release envelopes and a one-pole
 * low-pass. A seed varies ornaments, arpeggios, voicings and touch, so each play differs a little while the
 * tune stays. Integer only and allocation-free: all working state is in OwSong, so the DSi runs the same code.
 * Moved from Voxel-X 0.9.4 (app/song.c) unchanged in what it writes; the songs themselves stay in each game.
 * SPDX-License-Identifier: MIT */
#ifndef OW_SONG_H
#define OW_SONG_H
#include <stdint.h>

/* ---- timbres: attack, decay (time constant) and release in ms; FM ratio in 16ths; FM depth */
typedef struct { uint16_t atk, dec, rel; uint8_t ratio, depth; } OwTimbre;
enum {
    OW_T_PAD,     /* soft swell */
    OW_T_PADW,    /* warmer, organ-like */
    OW_T_PIANO,   /* struck, brightness falls with the note */
    OW_T_BELL,    /* 3.5 ratio, a little inharmonic */
    OW_T_GLASS,   /* soft and glassy */
    OW_T_BASS,    /* round */
    OW_T_PLUCK,   /* short and bright */
    OW_T_PLBASS,  /* bouncy bass */
    OW_T_DRONE,   /* half-ratio, dark and slow */
    OW_T_PULSE,   /* slow throbs */
    OW_T_EERIE,   /* 1.44 ratio, unsettled */
    OW_T_FLUTE,   /* airy lead */
    OW_T_COUNT
};
extern const OwTimbre ow_song_timbres[OW_T_COUNT];   /* the built-in set */

/* ---- modes (OwSongDef.mode): 0 ionian, 1 dorian, 2 phrygian, 3 lydian, 4 mixolydian, 5 aeolian,
 * 6 harmonic minor, 7 phrygian with a raised fourth */
#define OW_SONG_MODES 8

/* A song. Notes are scale steps written as letters: 'h' is the tonic at `root`, 'i' the next step up,
 * 'o' the octave, 'g' the step below and so on; '-' holds, '.' rests. prog gives the chord root of each
 * bar ('1'..'7'). The form is a string of sections, each the whole progression unless noted:
 *   i  intro, first half of the progression: pads and bass       A B  phrase A or B (mel[0], mel[1]), all playing
 *   a b  the same phrase with seeded ornaments                   p  interlude: pads, bass, arpeggio
 *   q  pads, bass, arpeggio and a few seeded chord-tone notes      o  two-bar ending on the tonic (mel[2])
 * bassp and arpp hold one or more one-bar patterns split by '|'. Bass: r root, f fifth, t third, o octave.
 * Arpeggio: 0 root, 1 third, 2 fifth, 3 octave, 4 the third above.
 * The layout is the same as Voxel-X 0.9.1's SongDef, so its tables need only the type and timbre names. */
typedef struct {
    const char *name;
    uint8_t bpm, bar, root, mode;       /* bpm counts quarter notes; a step is an eighth; bar is steps per bar */
    int8_t pad, bass, arp;              /* centre of the pads, bass and arpeggio, in semitones from root */
    const char *prog, *form, *mel[3], *bassp, *arpp;
    uint8_t tim[4];                     /* timbres: pads, bass, lead (and echo), arpeggio */
    uint8_t vol[5];                     /* pads, bass, lead, arpeggio, echo (echo 0: none) */
    uint8_t master, lp, echo, echoup, colour, dens;
    /* master in 64ths; lp is the low-pass (256 open) at 16384 Hz; echo is the delay in steps (0 none), echoup
     * lifts it an octave; colour: pads play 0 the triad, 1 third, fifth and seventh, 2 third, fifth and ninth;
     * dens is the chance in 100 of a note on each beat in a q section. vol[2] must not be 0 when the echo plays */
} OwSongDef;

typedef struct {                /* a song in progress, fixed size */
    const OwSongDef *def;       /* NULL: nothing plays */
    const OwTimbre *tim;        /* ow_song_timbres after ow_song_start; a game may point it at its own set */
    uint32_t id;                /* mixed into the seed, so two songs with one seed still differ */
    int rate;
    uint32_t seed, pos, len;    /* pos and len in samples; len 0 = nothing to play */
    int32_t w[48];              /* the composer's working state (voices, phases, envelopes) */
} OwSong;

/* starts def at `rate` Hz (4000 or more) from `seed`; id is the game's number for the song (Voxel-X uses its
 * SONG_ number). def NULL or a rate under 4000: len 0, nothing plays */
void ow_song_start(OwSong *s, const OwSongDef *def, uint32_t id, int rate, uint32_t seed);
/* writes up to `frames` mono samples (signed 16-bit, within -12000..12000 so a mixer has headroom) and
 * returns how many it wrote; 0 once the song has ended. Any chunk size gives the same samples */
int  ow_song_render(OwSong *s, int16_t *out, int frames);
/* the same with the shape of a mixer's music source (OwMixMusic in ow_mix.h): song is an OwSong * */
int  ow_song_feed(void *song, int16_t *out, int frames);
#endif
