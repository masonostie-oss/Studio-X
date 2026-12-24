/* The part of Windows' sound that a PC front end uses: there is no device, so it goes on silent. The DSi's side is the one
 * that is heard. SPDX-License-Identifier: MIT */
#ifndef SX_MM_H
#define SX_MM_H
#include "plat/ow_win.h"
typedef struct { WORD wFormatTag, nChannels; DWORD nSamplesPerSec, nAvgBytesPerSec; WORD nBlockAlign, wBitsPerSample, cbSize; } WAVEFORMATEX;
typedef struct { LPSTR lpData; DWORD dwBufferLength, dwBytesRecorded; size_t dwUser; DWORD dwFlags, dwLoops; void *lpNext; size_t reserved; } WAVEHDR;
#define WAVE_FORMAT_PCM 1
#define WAVE_MAPPER 0xFFFFFFFFu
#define CALLBACK_NULL 0
#define MMSYSERR_NOERROR 0
#define WHDR_INQUEUE 16
static inline int waveOutOpen(HWAVEOUT *d, unsigned id, const WAVEFORMATEX *f, size_t a, size_t b, DWORD c) { (void)d; (void)id; (void)f; (void)a; (void)b; (void)c; return 1; }
static inline int waveOutPrepareHeader(HWAVEOUT d, WAVEHDR *h, unsigned n) { (void)d; (void)h; (void)n; return 0; }
static inline int waveOutUnprepareHeader(HWAVEOUT d, WAVEHDR *h, unsigned n) { (void)d; (void)h; (void)n; return 0; }
static inline int waveOutWrite(HWAVEOUT d, WAVEHDR *h, unsigned n) { (void)d; (void)h; (void)n; return 0; }
static inline int waveOutReset(HWAVEOUT d) { (void)d; return 0; }
static inline int waveOutClose(HWAVEOUT d) { (void)d; return 0; }
#endif
