/* SPDX-License-Identifier: MIT */
#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include "ow_win_audio.h"

static HWAVEOUT au_dev;
static WAVEHDR au_hdr[OW_WIN_AUDIO_BUFS];
static int16_t au_pcm[OW_WIN_AUDIO_BUFS][OW_WIN_AUDIO_LEN];
static int au_ok, au_next;
static OwAudioFill au_fill;
static void *au_user;

int ow_win_audio_open(int rate, OwAudioFill fill, void *user)
{
    WAVEFORMATEX f;
    int i;
    if (au_ok || !fill) return au_ok;
    memset(&f, 0, sizeof(f));
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = 1;
    f.nSamplesPerSec = (DWORD)rate;
    f.wBitsPerSample = 16;
    f.nBlockAlign = 2;
    f.nAvgBytesPerSec = (DWORD)rate * 2;
    if (waveOutOpen(&au_dev, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return 0;
    for (i = 0; i < OW_WIN_AUDIO_BUFS; i++) {
        memset(&au_hdr[i], 0, sizeof(au_hdr[i]));
        au_hdr[i].lpData = (LPSTR)au_pcm[i];
        au_hdr[i].dwBufferLength = sizeof(au_pcm[i]);
        waveOutPrepareHeader(au_dev, &au_hdr[i], sizeof(WAVEHDR));
    }
    au_fill = fill;
    au_user = user;
    au_next = 0;
    au_ok = 1;
    return 1;
}

void ow_win_audio_pump(void)                 /* the device plays them in order, so refill in order */
{
    int k;
    if (!au_ok) return;
    for (k = 0; k < OW_WIN_AUDIO_BUFS && !(au_hdr[au_next].dwFlags & WHDR_INQUEUE); k++) {
        au_fill(au_user, au_pcm[au_next], OW_WIN_AUDIO_LEN);
        waveOutWrite(au_dev, &au_hdr[au_next], sizeof(WAVEHDR));
        au_next = (au_next + 1) % OW_WIN_AUDIO_BUFS;
    }
}

void ow_win_audio_close(void)
{
    int i;
    if (!au_ok) return;
    waveOutReset(au_dev);
    for (i = 0; i < OW_WIN_AUDIO_BUFS; i++) waveOutUnprepareHeader(au_dev, &au_hdr[i], sizeof(WAVEHDR));
    waveOutClose(au_dev);
    au_ok = 0;
}
