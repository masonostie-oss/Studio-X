/* ow-core demo songs: three short tunes written for the ow-core tests and tools/ow_songs_wav.c, to show how
 * a game writes its own table. Our own melodies, nothing taken from any game. A game's table file defines
 * ow_song_table and ow_song_count the same way to render its songs with the tool.
 * SPDX-License-Identifier: MIT */
#include "ow_song.h"

static const OwSongDef DEMO_SONGS[] = {
    /* 0: an empty slot, as a game's "no song" entry; the tool skips it */
    { "", 0, 8, 60, 0, 0, 0, 0, "1", "", { "", "", "" }, "", "", { 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 }, 0, 0, 0, 0, 0, 0 },
    /* 1: Lantern, C major, warm and walking */
    { "Lantern", 96, 8, 60, 0, -5, -24, 12, "1645", "iABo",
      { "h-j-l-o-n-l-j---k-m-o-m-l-j-i---",
        "o-n-l-m-o---q-o-n-l-j-k-l---.---",
        "j-i-h-----------" },
      "r---f---", "0.2.3.2.|0...2.4.",
      { OW_T_PAD, OW_T_BASS, OW_T_PIANO, OW_T_BELL }, { 80, 105, 170, 65, 50 }, 72, 200, 3, 1, 0, 20 },
    /* 2: Hollow, A minor, slow, in threes, with chord tones drifting over the pads */
    { "Hollow", 72, 6, 57, 5, -3, -24, 0, "1647", "iAqBo",
      { "l---j-k-----m-l-j-----h-",
        "o---n-l-----m-n-o---q---",
        "j---h-------" },
      "r-----", "0.2.3.|..2.4.",
      { OW_T_PADW, OW_T_BASS, OW_T_GLASS, OW_T_PLUCK }, { 75, 100, 150, 55, 50 }, 72, 180, 4, 0, 1, 14 },
    /* 3: Tinker, F mixolydian, quick and plucky, phrases repeated with seeded ornaments */
    { "Tinker", 120, 8, 65, 4, -5, -24, -12, "1514", "iAaBbo",
      { "h.j.l.j.m-l-j...l.o.n.l.m---....",
        "o.n.l.n.o.q.o.n.l-j-k-m-l---....",
        "l.j.h-----------" },
      "r.o.f.o.|r...f.r.", "..2...2.|.1.2.1..",
      { OW_T_PAD, OW_T_PLBASS, OW_T_PLUCK, OW_T_PLUCK }, { 60, 130, 165, 70, 0 }, 72, 230, 0, 0, 2, 20 },
};

const OwSongDef *const ow_song_table = DEMO_SONGS;
const int ow_song_count = (int)(sizeof(DEMO_SONGS) / sizeof(DEMO_SONGS[0]));
