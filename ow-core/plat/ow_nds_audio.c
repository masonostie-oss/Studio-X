/* SPDX-License-Identifier: MIT */
#include <nds.h>
#include <string.h>
#include "ow_nds_audio.h"

#define RING OW_NDS_AUDIO_RING
#define LEAD OW_NDS_AUDIO_LEAD
static int16_t snd_ring[RING] __attribute__((aligned(32)));
static uint32_t snd_wr, snd_last;                    /* samples written, and the last play count read */
static OwAudioFill snd_fn;
static void *snd_user;

static uint32_t snd_played(void)                    /* timer 3's 16-bit count widened by the frame-to-frame step */
{
    uint16_t now = TIMER_DATA(3);
    snd_last += (uint16_t)(now - (uint16_t)snd_last);
    return snd_last;
}

static void snd_fill(uint32_t from, uint32_t n, int mix)
{
    while (n) {
        uint32_t at = from & (RING - 1), k = RING - at < n ? RING - at : n;
        if (mix) snd_fn(snd_user, snd_ring + at, (int)k);
        else memset(snd_ring + at, 0, k * 2);
        from += k;
        n -= k;
    }
}

void ow_nds_audio_start(OwAudioFill fill, void *user)
{
    snd_fn = fill;
    snd_user = user;
    soundEnable();
    memset(snd_ring, 0, sizeof(snd_ring));
    DC_FlushRange(snd_ring, sizeof(snd_ring));
    TIMER_CR(2) = 0;
    TIMER_CR(3) = 0;
    TIMER_DATA(2) = (uint16_t)(65536 - 2048);        /* the sound clock is half the bus clock: 2048 bus ticks a sample */
    TIMER_DATA(3) = 0;
    TIMER_CR(3) = TIMER_ENABLE | TIMER_CASCADE;
    soundPlaySample(snd_ring, SoundFormat_16Bit, sizeof(snd_ring), OW_NDS_AUDIO_RATE, 127, 64, true, 0);
    TIMER_CR(2) = TIMER_ENABLE | TIMER_DIV_1;
    snd_wr = snd_last = 0;
}

void ow_nds_audio_pump(void)
{
    uint32_t play, to;
    if (!snd_fn) return;
    play = snd_played();
    to = play + LEAD;
    if ((int32_t)(snd_wr - (play + 64)) < 0) snd_wr = play + 64;   /* fell behind (a long frame): skip ahead */
    if ((int32_t)(to - snd_wr) > 0) {
        snd_fill(snd_wr, to - snd_wr, 1);
        snd_wr = to;
    }
    snd_fill(snd_wr, RING - LEAD - 512, 0);          /* the rest, up to a margin behind the play position */
    DC_FlushRange(snd_ring, sizeof(snd_ring));
}
