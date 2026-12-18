/* ow-core tool: writes every song of a game's table to <folder>/song_<name>.wav (mono, 16-bit) to listen to.
 * Build it together with a file that defines the table under these two names:
 *     const OwSongDef *const ow_song_table;   const int ow_song_count;
 * (tests/demo_songs.c does, for ow-core's demo songs). Song i is played with id i, so a game whose table is
 * indexed by its song numbers gets the same samples here as in the game. Entries with an empty form are skipped.
 *   cc -std=c99 -O2 -Iow-core ow-core/tools/ow_songs_wav.c ow-core/ow_song.c my_songs.c -o songs_wav
 *   ./songs_wav [rate=22050] [seed=1] [folder=build/sounds]     (the folder must exist)
 * SPDX-License-Identifier: MIT */
#include "ow_song.h"
#include <stdio.h>
#include <stdlib.h>

extern const OwSongDef *const ow_song_table;
extern const int ow_song_count;

static void put32(unsigned char *p, uint32_t v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); }

int main(int argc, char **argv)
{
    static OwSong s;
    int16_t buf[1024];
    unsigned char hdr[44] = "RIFF\0\0\0\0WAVEfmt \20\0\0\0\1\0\1\0\0\0\0\0\0\0\0\0\2\0\20\0data";
    int rate = argc > 1 ? atoi(argv[1]) : 22050, song, n, k, made = 0;
    uint32_t seed = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 0) : 1u;
    const char *dir = argc > 3 ? argv[3] : "build/sounds";
    if (rate < 4000 || rate > 96000) { fprintf(stderr, "rate %d: use 4000 to 96000 Hz\n", rate); return 1; }
    for (song = 0; song < ow_song_count; song++) {
        const OwSongDef *d = &ow_song_table[song];
        char path[512], name[32];
        const char *p = d->name ? d->name : "";
        FILE *f;
        if (!d->form || !d->form[0]) continue;
        for (k = 0; *p && k < 31; p++)      /* "Disc: cat" -> disc_cat */
            if (*p >= 'A' && *p <= 'Z') name[k++] = (char)(*p + 32);
            else if ((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) name[k++] = *p;
            else if (*p == ' ' && k && name[k - 1] != '_') name[k++] = '_';
        name[k] = 0;
        if (!k) snprintf(name, sizeof(name), "%d", song);
        snprintf(path, sizeof(path), "%s/song_%s.wav", dir, name);
        if (!(f = fopen(path, "wb"))) { fprintf(stderr, "cannot write %s\n", path); return 1; }
        ow_song_start(&s, d, (uint32_t)song, rate, seed);
        put32(hdr + 4, 36 + s.len * 2);
        put32(hdr + 24, (uint32_t)rate);
        put32(hdr + 28, (uint32_t)rate * 2);
        put32(hdr + 40, s.len * 2);
        fwrite(hdr, 1, 44, f);
        while ((n = ow_song_render(&s, buf, 1024)) > 0)
            for (k = 0; k < n; k++) {
                unsigned char b[2];
                put16(b, (uint16_t)buf[k]);
                fwrite(b, 1, 2, f);
            }
        fclose(f);
        printf("%s  %u.%u s\n", path, (unsigned)(s.len / (uint32_t)rate), (unsigned)(s.len % (uint32_t)rate * 10 / (uint32_t)rate));
        made++;
    }
    printf("%d songs\n", made);
    return 0;
}
