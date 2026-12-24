/* Pictures and clips. See capture.h. SPDX-License-Identifier: MIT */
#include "capture.h"
#include "../sx_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *const CAP_LAYOUT_NAME[CAP_LAYOUTS] = { "Stacked", "Side by side", "Top screen" };
#define GAP 8                                 /* DSi pixels between the screens; 8 keeps every size a multiple of 16 when doubled */

/* the frame at the DSi's own size, RGB555 */
static uint16_t src[(SX_W * 2 + GAP) * (SX_H * 2 + GAP)];
static void size_of(int layout, int *w, int *h)
{
    *w = layout == CAP_SIDE ? SX_W * 2 + GAP : SX_W;
    *h = layout == CAP_STACKED ? SX_H * 2 + GAP : SX_H;
}
static void lay_out(const uint16_t *top, const uint16_t *bottom, int layout)
{
    int w, h, y;
    size_of(layout, &w, &h);
    memset(src, 0, sizeof(src));
    for (y = 0; y < SX_H; y++) {
        memcpy(src + y * w, top + y * SX_W, SX_W * 2);
        if (layout == CAP_STACKED) memcpy(src + (y + SX_H + GAP) * w, bottom + y * SX_W, SX_W * 2);
        if (layout == CAP_SIDE) memcpy(src + y * w + SX_W + GAP, bottom + y * SX_W, SX_W * 2);
    }
}
static int up8(int v) { return v * 255 / 31; }

/* ---------------------------------------------------------------- .png: one block of fixed Huffman codes, with matches
 * against the pixel before and the row above, which is nearly all a doubled picture needs */
typedef struct { uint8_t *p; size_t n, max; uint32_t bits; int nbits; int bad; } Out;
static void byte_out(Out *o, int b)
{
    if (o->n == o->max) {
        uint8_t *q = (uint8_t *)realloc(o->p, o->max * 2 + 65536);
        if (!q) { o->bad = 1; return; }
        o->p = q;
        o->max = o->max * 2 + 65536;
    }
    o->p[o->n++] = (uint8_t)b;
}
static void bits_out(Out *o, uint32_t v, int n)
{
    o->bits |= v << o->nbits;
    for (o->nbits += n; o->nbits >= 8; o->nbits -= 8, o->bits >>= 8) byte_out(o, (int)(o->bits & 255));
}
static void code_out(Out *o, uint32_t v, int n)          /* a Huffman code goes in top bit first */
{
    uint32_t r = 0;
    int i;
    for (i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i);
    bits_out(o, r, n);
}
static void sym_out(Out *o, int s)
{
    if (s < 144) code_out(o, (uint32_t)(0x30 + s), 8);
    else if (s < 256) code_out(o, (uint32_t)(0x190 + s - 144), 9);
    else if (s < 280) code_out(o, (uint32_t)(s - 256), 7);
    else code_out(o, (uint32_t)(0xC0 + s - 280), 8);
}
static void match_out(Out *o, int len, int dist)
{
    static const uint16_t LB[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const uint8_t LX[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const uint16_t DB[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    int i = 28, d = 29;
    while (LB[i] > len) i--;
    while (DB[d] > dist) d--;
    sym_out(o, 257 + i);
    bits_out(o, (uint32_t)(len - LB[i]), LX[i]);
    code_out(o, (uint32_t)d, 5);
    bits_out(o, (uint32_t)(dist - DB[d]), d < 4 ? 0 : d / 2 - 1);
}
static uint32_t crc_of(uint32_t c, const uint8_t *p, size_t n)
{
    int k;
    for (c = ~c; n; n--) for (c ^= *p++, k = 0; k < 8; k++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0);
    return ~c;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static int chunk(FILE *f, const char *kind, const uint8_t *p, size_t n)
{
    uint8_t b[8];
    uint32_t c;
    be32(b, (uint32_t)n);
    memcpy(b + 4, kind, 4);
    if (fwrite(b, 1, 8, f) != 8 || (n && fwrite(p, 1, n, f) != n)) return 0;
    c = crc_of(crc_of(0, b + 4, 4), p, n);
    be32(b, c);
    return fwrite(b, 1, 4, f) == 4;
}
int cap_piece(const char *path, const uint16_t *px, int stride, int w, int h)
{
    int x, y, ok = 0;
    size_t row, n, i;
    uint8_t *raw, head[13], tail[4];
    uint32_t a = 1, b = 0;
    Out o;
    FILE *f;
    row = (size_t)w * 2 * 3 + 1;
    n = row * (size_t)h * 2;
    if (!(raw = (uint8_t *)malloc(n))) return 0;
    for (y = 0; y < h * 2; y++) {
        uint8_t *q = raw + row * (size_t)y;
        *q++ = 0;
        for (x = 0; x < w * 2; x++, q += 3) {
            uint16_t v = px[y / 2 * stride + x / 2];
            q[0] = (uint8_t)up8(v & 31); q[1] = (uint8_t)up8(v >> 5 & 31); q[2] = (uint8_t)up8(v >> 10 & 31);
        }
    }
    memset(&o, 0, sizeof(o));
    byte_out(&o, 0x78); byte_out(&o, 0x01);
    bits_out(&o, 1, 1); bits_out(&o, 1, 2);
    for (i = 0; i < n; ) {
        int best = 0, dist = 0, k;
        for (k = 0; k < 2; k++) {
            size_t d = k ? row : 3;
            int len = 0;
            if (i < d) continue;
            while (len < 258 && i + (size_t)len < n && raw[i + (size_t)len] == raw[i + (size_t)len - d]) len++;
            if (len > best) { best = len; dist = (int)d; }
        }
        if (best >= 3) { match_out(&o, best, dist); i += (size_t)best; }
        else sym_out(&o, raw[i++]);
    }
    sym_out(&o, 256);
    if (o.nbits) bits_out(&o, 0, 8 - o.nbits);
    for (i = 0; i < n; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    be32(tail, b << 16 | a);
    for (i = 0; i < 4; i++) byte_out(&o, tail[i]);
    be32(head, (uint32_t)w * 2); be32(head + 4, (uint32_t)h * 2);
    head[8] = 8; head[9] = 2; head[10] = head[11] = head[12] = 0;
    f = o.bad ? NULL : fopen(path, "wb");
    if (f) {
        ok = fwrite("\x89PNG\r\n\x1a\n", 1, 8, f) == 8 && chunk(f, "IHDR", head, 13) && chunk(f, "IDAT", o.p, o.n) && chunk(f, "IEND", NULL, 0);
        if (fclose(f)) ok = 0;
        if (!ok) remove(path);
    }
    free(o.p);
    free(raw);
    return ok;
}
int cap_picture(const char *path, const uint16_t *top, const uint16_t *bottom, int layout)
{
    int w, h;
    size_of(layout, &w, &h);
    lay_out(top, bottom, layout);
    return cap_piece(path, src, w, w, h);
}

/* ---------------------------------------------------------------- JPEG: baseline 4:2:0. The picture is doubled, so one
 * colour sample for each 2 x 2 is one for each DSi pixel and nothing of the colour is lost */
static const uint8_t ZIG[64] = { 0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,
                                 29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63 };
static const uint8_t QY[64] = { 16,11,10,16,24,40,51,61,12,12,14,19,26,58,60,55,14,13,16,24,40,57,69,56,14,17,22,29,51,87,80,62,18,22,37,56,68,109,103,77,
                                24,35,55,64,81,104,113,92,49,64,78,87,103,121,120,101,72,92,95,98,112,100,103,99 };
static const uint8_t QC[64] = { 17,18,24,47,99,99,99,99,18,21,26,66,99,99,99,99,24,26,56,99,99,99,99,99,47,66,99,99,99,99,99,99,
                                99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99,99 };
static const uint8_t DCY[16] = { 0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0 }, DCC[16] = { 0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0 };
static const uint8_t DCV[12] = { 0,1,2,3,4,5,6,7,8,9,10,11 };
static const uint8_t ACY[16] = { 0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,0x7d }, ACC[16] = { 0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,0x77 };
static const uint8_t AYV[162] = {
    0x01,0x02,0x03,0x00,0x04,0x11,0x05,0x12,0x21,0x31,0x41,0x06,0x13,0x51,0x61,0x07,0x22,0x71,0x14,0x32,0x81,0x91,0xa1,0x08,0x23,0x42,0xb1,0xc1,
    0x15,0x52,0xd1,0xf0,0x24,0x33,0x62,0x72,0x82,0x09,0x0a,0x16,0x17,0x18,0x19,0x1a,0x25,0x26,0x27,0x28,0x29,0x2a,0x34,0x35,0x36,0x37,0x38,0x39,
    0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,0x75,
    0x76,0x77,0x78,0x79,0x7a,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,
    0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,
    0xd9,0xda,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa };
static const uint8_t ACV[162] = {
    0x00,0x01,0x02,0x03,0x11,0x04,0x05,0x21,0x31,0x06,0x12,0x41,0x51,0x07,0x61,0x71,0x13,0x22,0x32,0x81,0x08,0x14,0x42,0x91,0xa1,0xb1,0xc1,0x09,
    0x23,0x33,0x52,0xf0,0x15,0x62,0x72,0xd1,0x0a,0x16,0x24,0x34,0xe1,0x25,0xf1,0x17,0x18,0x19,0x1a,0x26,0x27,0x28,0x29,0x2a,0x35,0x36,0x37,0x38,
    0x39,0x3a,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x73,0x74,
    0x75,0x76,0x77,0x78,0x79,0x7a,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0xa2,0xa3,0xa4,0xa5,
    0xa6,0xa7,0xa8,0xa9,0xaa,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xd2,0xd3,0xd4,0xd5,0xd6,
    0xd7,0xd8,0xd9,0xda,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa };
typedef struct { uint16_t code[256]; uint8_t len[256]; } Huff;
static Huff hdy, hdc, hay, hac;
static uint8_t qt[2][64];
static float qf[2][64];
static int jpeg_ready;
#define QUALITY 92

static void huff(Huff *h, const uint8_t n[16], const uint8_t *v)
{
    int l, i, code = 0;
    for (l = 0; l < 16; l++, code <<= 1) for (i = 0; i < n[l]; i++) { h->code[*v] = (uint16_t)code++; h->len[*v++] = (uint8_t)(l + 1); }
}
static void jpeg_setup(void)
{
    static const float AAN[8] = { 1.0f, 1.387039845f, 1.306562965f, 1.175875602f, 1.0f, 0.785694958f, 0.541196100f, 0.275899379f };
    int i, k;
    if (jpeg_ready) return;
    huff(&hdy, DCY, DCV); huff(&hdc, DCC, DCV); huff(&hay, ACY, AYV); huff(&hac, ACC, ACV);
    for (k = 0; k < 2; k++) for (i = 0; i < 64; i++) {
        int q = ((k ? QC : QY)[i] * (200 - QUALITY * 2) + 50) / 100;
        qt[k][i] = (uint8_t)(q < 1 ? 1 : q > 255 ? 255 : q);
        qf[k][i] = 1.0f / ((float)qt[k][i] * AAN[i / 8] * AAN[i % 8] * 8.0f);
    }
    jpeg_ready = 1;
}
typedef struct { uint8_t *p; size_t n; uint32_t acc; int nb; } JOut;
static void jbits(JOut *o, uint32_t v, int n)
{
    o->acc = o->acc << n | v;
    for (o->nb += n; o->nb >= 8; o->nb -= 8) {
        uint8_t b = (uint8_t)(o->acc >> (o->nb - 8));
        o->p[o->n++] = b;
        if (b == 0xFF) o->p[o->n++] = 0;
    }
}
static void dct8(float *d, int s)                        /* Arai, Agui and Nakajima's, scaled away in qf */
{
    float a0 = d[0] + d[7 * s], a7 = d[0] - d[7 * s], a1 = d[s] + d[6 * s], a6 = d[s] - d[6 * s], a2 = d[2 * s] + d[5 * s], a5 = d[2 * s] - d[5 * s],
          a3 = d[3 * s] + d[4 * s], a4 = d[3 * s] - d[4 * s], b0 = a0 + a3, b3 = a0 - a3, b1 = a1 + a2, b2 = a1 - a2, z1, z2, z3, z4, z5, z11, z13;
    d[0] = b0 + b1; d[4 * s] = b0 - b1;
    z1 = (b2 + b3) * 0.707106781f;
    d[2 * s] = b3 + z1; d[6 * s] = b3 - z1;
    b0 = a4 + a5; b1 = a5 + a6; b2 = a6 + a7;
    z5 = (b0 - b2) * 0.382683433f;
    z2 = 0.541196100f * b0 + z5; z4 = 1.306562965f * b2 + z5; z3 = b1 * 0.707106781f;
    z11 = a7 + z3; z13 = a7 - z3;
    d[5 * s] = z13 + z2; d[3 * s] = z13 - z2; d[s] = z11 + z4; d[7 * s] = z11 - z4;
}
static void coef(JOut *o, int v, int run, const Huff *h)
{
    int a = v < 0 ? -v : v, n = 0, k;
    while (a >> n) n++;
    k = run << 4 | n;
    jbits(o, h->code[k], h->len[k]);
    if (n) jbits(o, (uint32_t)(v < 0 ? v + (1 << n) - 1 : v), n);
}
static void block(JOut *o, float *d, int c, int *dc, const Huff *hd, const Huff *ha)
{
    int i, run = 0, v;
    for (i = 0; i < 8; i++) dct8(d + i * 8, 1);
    for (i = 0; i < 8; i++) dct8(d + i, 8);
    for (i = 0; i < 64; i++) {
        float f = d[ZIG[i]] * qf[c][ZIG[i]];
        v = (int)(f < 0 ? f - 0.5f : f + 0.5f);
        if (!i) { coef(o, v - *dc, 0, hd); *dc = v; continue; }
        if (!v) { run++; continue; }
        for (; run > 15; run -= 16) jbits(o, ha->code[0xF0], ha->len[0xF0]);
        coef(o, v, run, ha);
        run = 0;
    }
    if (run) jbits(o, ha->code[0], ha->len[0]);
}
static size_t put_table(uint8_t *p, int id, const uint8_t n[16], const uint8_t *v, int count)
{
    p[0] = 0xFF; p[1] = 0xC4; p[2] = 0; p[3] = (uint8_t)(19 + count); p[4] = (uint8_t)id;
    memcpy(p + 5, n, 16);
    memcpy(p + 21, v, (size_t)count);
    return (size_t)count + 21;
}
/* src, w by h, doubled. out has room for the worst case (see clip_start). Gives the size */
static size_t jpeg(uint8_t *out, int w, int h)
{
    static float yb[4][64], cb[64], cr[64];
    static const uint8_t SOF[] = { 0xFF,0xC0,0,17,8,0,0,0,0,3,1,0x22,0,2,0x11,1,3,0x11,1 }, SOS[] = { 0xFF,0xDA,0,12,3,1,0,2,0x11,3,0x11,0,63,0 };
    static const uint8_t JFIF[] = { 0xFF,0xD8,0xFF,0xE0,0,16,'J','F','I','F',0,1,1,0,0,1,0,1,0,0 };
    JOut o;
    int k, i, mx, my, dy = 0, du = 0, dv = 0;
    size_t n = sizeof(JFIF);
    memcpy(out, JFIF, n);
    for (k = 0; k < 2; k++) {
        out[n] = 0xFF; out[n + 1] = 0xDB; out[n + 2] = 0; out[n + 3] = 67; out[n + 4] = (uint8_t)k;
        for (i = 0; i < 64; i++) out[n + 5 + (size_t)i] = qt[k][ZIG[i]];
        n += 69;
    }
    memcpy(out + n, SOF, sizeof(SOF));
    out[n + 5] = (uint8_t)(h * 2 >> 8); out[n + 6] = (uint8_t)(h * 2); out[n + 7] = (uint8_t)(w * 2 >> 8); out[n + 8] = (uint8_t)(w * 2);
    n += sizeof(SOF);
    n += put_table(out + n, 0x00, DCY, DCV, 12); n += put_table(out + n, 0x10, ACY, AYV, 162);
    n += put_table(out + n, 0x01, DCC, DCV, 12); n += put_table(out + n, 0x11, ACC, ACV, 162);
    memcpy(out + n, SOS, sizeof(SOS));
    n += sizeof(SOS);
    o.p = out; o.n = n; o.acc = 0; o.nb = 0;
    for (my = 0; my < h; my += 8) for (mx = 0; mx < w; mx += 8) {        /* 8 x 8 DSi pixels are one 16 x 16 unit */
        for (i = 0; i < 64; i++) {
            uint16_t v = src[(my + i / 8) * w + mx + i % 8];
            float r = (float)up8(v & 31), g = (float)up8(v >> 5 & 31), b = (float)up8(v >> 10 & 31), y = 0.299f * r + 0.587f * g + 0.114f * b;
            float *q = yb[i / 32 * 2 + i % 8 / 4] + i / 8 % 4 * 16 + i % 4 * 2;
            q[0] = q[1] = q[8] = q[9] = y - 128;
            cb[i] = (b - y) * 0.564334f;
            cr[i] = (r - y) * 0.713267f;
        }
        for (k = 0; k < 4; k++) block(&o, yb[k], 0, &dy, &hdy, &hay);
        block(&o, cb, 1, &du, &hdc, &hac);
        block(&o, cr, 1, &dv, &hdc, &hac);
    }
    jbits(&o, 0x7F, 7);
    out[o.n++] = 0xFF; out[o.n++] = 0xD9;
    return o.n;
}

/* ---------------------------------------------------------------- .avi */
#define SND_HZ 48000                          /* what players and editors like best */
#define CLIP_MOST 1900000000u
struct Clip {
    FILE *f;
    int layout, w, h, frames, bad;
    int in_rate;
    uint32_t pos;                             /* the resampler's place between two samples, over 65536 */
    int16_t was;
    uint32_t samples, size, movi, biggest;
    uint8_t *jpg;
    int16_t *pcm;
    int pcm_max;
    struct { uint32_t kind, at, n; } *index;
    int nindex, index_max;
};
static void w32(Clip *c, uint32_t v)
{
    uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    if (fwrite(b, 1, 4, c->f) != 4) c->bad = 1;
}
static void w16(Clip *c, unsigned v) { uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) }; if (fwrite(b, 1, 2, c->f) != 2) c->bad = 1; }
static void tag(Clip *c, const char *t) { if (fwrite(t, 1, 4, c->f) != 4) c->bad = 1; }
static void header(Clip *c)                   /* the same size every time, so it is written over at the end */
{
    uint32_t w = (uint32_t)c->w * 2, h = (uint32_t)c->h * 2;
    tag(c, "RIFF"); w32(c, c->size); tag(c, "AVI ");
    tag(c, "LIST"); w32(c, 4 + 64 + 124 + 102); tag(c, "hdrl");
    tag(c, "avih"); w32(c, 56);
    w32(c, 16715); w32(c, 12000000); w32(c, 0); w32(c, 0x110); w32(c, (uint32_t)c->frames); w32(c, 0); w32(c, 2); w32(c, c->biggest); w32(c, w); w32(c, h);
    w32(c, 0); w32(c, 0); w32(c, 0); w32(c, 0);
    tag(c, "LIST"); w32(c, 4 + 64 + 48); tag(c, "strl");
    tag(c, "strh"); w32(c, 56); tag(c, "vids"); tag(c, "MJPG"); w32(c, 0); w32(c, 0); w32(c, 0);
    w32(c, 10000); w32(c, 598261); w32(c, 0); w32(c, (uint32_t)c->frames); w32(c, c->biggest); w32(c, 10000); w32(c, 0); w16(c, 0); w16(c, 0); w16(c, w); w16(c, h);
    tag(c, "strf"); w32(c, 40); w32(c, 40); w32(c, w); w32(c, h); w16(c, 1); w16(c, 24); tag(c, "MJPG"); w32(c, w * h * 3); w32(c, 0); w32(c, 0); w32(c, 0); w32(c, 0);
    tag(c, "LIST"); w32(c, 4 + 64 + 26); tag(c, "strl");
    tag(c, "strh"); w32(c, 56); tag(c, "auds"); w32(c, 0); w32(c, 0); w32(c, 0); w32(c, 0);
    w32(c, 1); w32(c, SND_HZ); w32(c, 0); w32(c, c->samples); w32(c, SND_HZ * 2); w32(c, 0); w32(c, 2); w32(c, 0); w32(c, 0);
    tag(c, "strf"); w32(c, 18); w16(c, 1); w16(c, 1); w32(c, SND_HZ); w32(c, SND_HZ * 2); w16(c, 2); w16(c, 16); w16(c, 0);
}
static void piece(Clip *c, const char *kind, const void *p, uint32_t n)
{
    uint32_t at = (uint32_t)ftell(c->f) - c->movi;
    if (c->nindex == c->index_max) {
        void *q = realloc(c->index, (size_t)(c->index_max + 8192) * sizeof(*c->index));
        if (!q) { c->bad = 1; return; }
        c->index = q;
        c->index_max += 8192;
    }
    memcpy(&c->index[c->nindex].kind, kind, 4);
    c->index[c->nindex].at = at;
    c->index[c->nindex++].n = n;
    tag(c, kind);
    w32(c, n);
    if (fwrite(p, 1, n, c->f) != n || (n & 1 && fputc(0, c->f) == EOF)) c->bad = 1;
    if (n > c->biggest) c->biggest = n;
}
Clip *clip_start(const char *path, int layout, int rate)
{
    Clip *c = (Clip *)calloc(1, sizeof(Clip));
    if (!c) return NULL;
    jpeg_setup();
    size_of(layout, &c->w, &c->h);
    c->layout = layout;
    c->in_rate = rate;
    c->jpg = (uint8_t *)malloc((size_t)c->w * c->h * 24 + 2048);   /* 6 blocks for 64 pixels, under 256 bytes each */
    c->f = c->jpg ? fopen(path, "wb+") : NULL;
    if (!c->f) { free(c->jpg); free(c); return NULL; }
    header(c);
    tag(c, "LIST"); w32(c, 0);
    c->movi = (uint32_t)ftell(c->f);
    tag(c, "movi");
    return c;
}
int clip_frame(Clip *c, const uint16_t *top, const uint16_t *bottom, const int16_t *snd, int n)
{
    int i, k = 0, need = (int)((int64_t)n * SND_HZ / c->in_rate) + 4;
    if (c->bad || (uint32_t)ftell(c->f) > CLIP_MOST) return 0;
    lay_out(top, bottom, c->layout);
    piece(c, "00dc", c->jpg, (uint32_t)jpeg(c->jpg, c->w, c->h));
    c->frames++;
    if (need > c->pcm_max) {
        int16_t *q = (int16_t *)realloc(c->pcm, (size_t)need * 2);
        if (!q) { c->bad = 1; return 0; }
        c->pcm = q;
        c->pcm_max = need;
    }
    for (i = 0; i < n; i++) {                                     /* straight lines between samples, to 48,000 a second */
        for (; c->pos < 65536 && k < need; c->pos += (uint32_t)((uint64_t)c->in_rate * 65536 / SND_HZ))
            c->pcm[k++] = (int16_t)(c->was + (snd[i] - c->was) * (int)(c->pos >> 1) / 32768);
        if (c->pos >= 65536) c->pos -= 65536;
        c->was = snd[i];
    }
    if (k) piece(c, "01wb", c->pcm, (uint32_t)k * 2);
    c->samples += (uint32_t)k;
    return !c->bad;
}
int clip_seconds(const Clip *c) { return (int)((int64_t)c->frames * 10000 / 598261); }
uint32_t clip_kb(const Clip *c) { return (uint32_t)(ftell(c->f) / 1024); }
int clip_end(Clip *c)
{
    uint32_t end = (uint32_t)ftell(c->f), total;
    int i, ok;
    tag(c, "idx1");
    w32(c, (uint32_t)c->nindex * 16);
    for (i = 0; i < c->nindex; i++) { tag(c, (const char *)&c->index[i].kind); w32(c, 0x10); w32(c, c->index[i].at); w32(c, c->index[i].n); }
    total = (uint32_t)ftell(c->f);
    c->size = total - 8;
    rewind(c->f);
    header(c);
    tag(c, "LIST");
    w32(c, end - c->movi);
    ok = !c->bad && !ferror(c->f);
    if (fclose(c->f)) ok = 0;
    free(c->index); free(c->jpg); free(c->pcm); free(c);
    return ok;
}
