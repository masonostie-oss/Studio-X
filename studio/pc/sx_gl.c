/* The stand-in graphics card for a game's PC front end: the part of OpenGL 1.1 in GL/gl.h, drawn in software into a picture
 * the app can show. No graphics card, no hidden window, and the same drawing on every PC and in the checks. It follows
 * OpenGL's rules (pixel centres, perspective, texture times colour, fog, blending), so what a player's card shows is this, a
 * rounding apart. SPDX-License-Identifier: MIT */
#include "GL/gl.h"
#include "sx_gl.h"
#include <emmintrin.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float p[3], u, v; uint8_t c[4]; } Vert;
typedef struct { float x, y, z, w, u, v, c[4]; } Clip;             /* in clip space */
typedef struct { int w, h, soft; uint32_t *px; } Tex;              /* px: 0xAABBGGRR; soft: smoothed */
typedef struct { GLuint tex; GLenum mode; int at, n; } Batch;
typedef struct { float n[3], d; } Face;                              /* a quad's own plane: what is behind it can't see it */
typedef struct { Batch *b; int nb, room_b; Vert *v; int nv, room_v; Face *f; int room_f; float lo[3], hi[3]; } List;
typedef struct { float m[16]; } Mat;

static uint32_t *colour;                      /* 0x00BBGGRR */
static float *depth;
static int W, H, blind;

static Tex *tex;
static int ntex;
static List *list;
static int nlist, making;                     /* the list being made, 0 = none */
static struct {
    int depth_test, cull, tex2d, alpha_test, blend, fog, offset, depth_write, add;
    float alpha_ref, off_f, off_u, line, fog0, fog1, clear[3], fogc[3];
    GLuint bound;
    float u, v;
    uint8_t c[4];
} S;
static Mat stack[2][32], both;                /* 0 modelview, 1 projection; both: projection x modelview */
static int top[2], which, both_ok;
static GLenum begun;
static Vert *im;                              /* what glBegin .. glEnd gathers */
static int nim, room_im;
static struct { Mat m; float d; int l; } *wait_l;     /* solid lists wait, to be drawn nearest first */
static int nwait, room_wait;

static int grow(void *p, int *room, int want, size_t size)
{
    void **a = (void **)p, *q;
    int n = *room ? *room : 64;
    if (want <= *room) return 1;
    while (n < want) n *= 2;
    if (!(q = realloc(*a, (size_t)n * size))) return 0;
    *a = q;
    *room = n;
    return 1;
}

int sx_gl_start(int w, int h)
{
    W = w; H = h;
    colour = (uint32_t *)calloc((size_t)(w * h), 4);
    depth = (float *)calloc((size_t)(w * h), 4);
    if (!colour || !depth) return 0;
    memset(&S, 0, sizeof(S));
    S.depth_write = 1; S.line = 1; S.fog1 = 1;
    memset(S.c, 255, 4);
    memset(stack, 0, sizeof(stack));
    top[0] = top[1] = which = both_ok = 0;
    stack[0][0].m[0] = stack[0][0].m[5] = stack[0][0].m[10] = stack[0][0].m[15] = 1;
    stack[1][0] = stack[0][0];
    return 1;
}
void sx_gl_stop(void)
{
    int i;
    for (i = 0; i < ntex; i++) free(tex[i].px);
    for (i = 0; i < nlist; i++) { free(list[i].b); free(list[i].v); free(list[i].f); }
    free(tex); free(list); free(colour); free(depth); free(im); free(wait_l);
    tex = NULL; list = NULL; colour = NULL; depth = NULL; im = NULL; wait_l = NULL;
    ntex = nlist = nim = room_im = nwait = room_wait = 0;
}
void sx_gl_blind(int on) { sx_gl_sync(); blind = on; }
void sx_gl_take(uint16_t *out)
{
    int i;
    sx_gl_sync();
    if (blind) return;
    for (i = 0; i < W * H; i++) {
        uint32_t c = colour[i];
        out[i] = (uint16_t)(0x8000 | (c >> 3 & 31) | (c >> 11 & 31) << 5 | (c >> 19 & 31) << 10);
    }
}

/* ---------------------------------------------------------------- filling */
/* one polygon in screen space: 1/w and everything over w change evenly across it, so each is a start and two steps */
typedef struct { float o, dx, dy; } Plane;
enum { P_Z, P_Q, P_U, P_V, P_R, P_G, P_B, P_A, P_N };
#define SPAN 16

static inline int up(float v) { int i = _mm_cvttss_si32(_mm_set_ss(v)); return i + ((float)i < v); }     /* ceilf without a call */

static uint32_t soften(const Tex *t, int32_t u, int32_t v)          /* the four texels around, by how near they are */
{
    int x, y, fu, fv, i;
    uint32_t a, b, c, d, r = 0;
    u -= 32768; v -= 32768;
    x = u >> 16; y = v >> 16; fu = u >> 8 & 255; fv = v >> 8 & 255;
#define T(X, Y) t->px[((Y) & (t->h - 1)) * t->w + ((X) & (t->w - 1))]
    a = T(x, y); b = T(x + 1, y); c = T(x, y + 1); d = T(x + 1, y + 1);
#undef T
    for (i = 0; i < 32; i += 8) {
        int p = (int)(a >> i & 255) * (256 - fu) + (int)(b >> i & 255) * fu, q = (int)(c >> i & 255) * (256 - fu) + (int)(d >> i & 255) * fu;
        r |= (uint32_t)((p * (256 - fv) + q * fv) >> 16) << i;
    }
    return r;
}

typedef struct { float z, dz; int32_t u, du, v, dv, f, df, c[4], dc[4]; } Span;       /* 16.16; colours and fog: 256 is all of it, times 256 */
/* up to SPAN pixels. any: every rule asked about each time; without it, the common kind: textured, tested against and written to depth */
static inline __attribute__((always_inline)) void span(const Span *q, const Tex *t, uint32_t *o, float *d, int m, uint32_t aref,
                                                       uint32_t fr, uint32_t fg, uint32_t fb, int any, int flat, int textured)
{
    int32_t u = q->u, v = q->v, f = q->f, c0 = q->c[0], c1 = q->c[1], c2 = q->c[2], c3 = q->c[3];
    const uint32_t *px = textured ? t->px : NULL;
    int wm = textured ? t->w - 1 : 0, hm = textured ? t->h - 1 : 0, w = wm + 1, i;
    float z = q->z;
    for (i = 0; i < m; i++, z += q->dz, u += q->du, v += q->dv, f += q->df) {
        uint32_t s = 0xFFFFFFFFu, r, g, b, al, ff = (uint32_t)f >> 8;
        int32_t e0 = c0, e1 = c1, e2 = c2, e3 = c3;
        if (!flat) { c0 += q->dc[0]; c1 += q->dc[1]; c2 += q->dc[2]; c3 += q->dc[3]; }
        if ((!any || S.depth_test) && z >= d[i]) continue;
        if (textured) s = any && t->soft ? soften(t, u, v) : px[(v >> 16 & hm) * w + (u >> 16 & wm)];
        if (!flat) {
            e0 = e0 < 0 ? 0 : e0 > 65536 ? 65536 : e0; e1 = e1 < 0 ? 0 : e1 > 65536 ? 65536 : e1;
            e2 = e2 < 0 ? 0 : e2 > 65536 ? 65536 : e2; e3 = e3 < 0 ? 0 : e3 > 65536 ? 65536 : e3;
        }
        al = ((s >> 24) * ((uint32_t)e3 >> 8)) >> 8;
        if (al < aref) continue;
        r = ((s & 255) * ((uint32_t)e0 >> 8)) >> 8; g = ((s >> 8 & 255) * ((uint32_t)e1 >> 8)) >> 8; b = ((s >> 16 & 255) * ((uint32_t)e2 >> 8)) >> 8;
        r = (r * ff + fr * (256 - ff)) >> 8; g = (g * ff + fg * (256 - ff)) >> 8; b = (b * ff + fb * (256 - ff)) >> 8;
        if (any && S.blend) {
            uint32_t was = o[i], k2 = al + (al >> 7), k3 = S.add ? 256 : 256 - k2;
            r = (r * k2 + (was & 255) * k3) >> 8; g = (g * k2 + (was >> 8 & 255) * k3) >> 8; b = (b * k2 + (was >> 16 & 255) * k3) >> 8;
            r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; b = b > 255 ? 255 : b;
        }
        o[i] = r | g << 8 | b << 16;
        if (!any || (S.depth_test && S.depth_write)) d[i] = z;
    }
}

static void fill(const Clip *p, int n)
{
    float sx[12], sy[12], a[P_N][12], x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, area = 0, det;
    Plane P[P_N];
    const Tex *t = S.tex2d && S.bound && S.bound <= (GLuint)ntex && tex[S.bound - 1].px ? &tex[S.bound - 1] : NULL;
    int i, k, y, ya, yb, i1 = 1, i2 = 2, flat = 1, plain;
    float best = 0;
    int32_t fc[4] = { 0, 0, 0, 0 };
    uint32_t fr = 0, fg = 0, fb = 0, aref = S.alpha_test ? (uint32_t)(S.alpha_ref * 255.0f) + 1 : 0;
    for (i = 0; i < n; i++) {
        float q = 1.0f / p[i].w;
        sx[i] = (p[i].x * q + 1) * 0.5f * (float)W;
        sy[i] = (1 - p[i].y * q) * 0.5f * (float)H;
        a[P_Z][i] = p[i].z * q * 0.5f + 0.5f;
        a[P_Q][i] = q;
        if (sx[i] < x0) x0 = sx[i];
        if (sx[i] > x1) x1 = sx[i];
        if (sy[i] < y0) y0 = sy[i];
        if (sy[i] > y1) y1 = sy[i];
    }
    if (x1 <= 0 || y1 <= 0 || x0 >= (float)W || y0 >= (float)H) return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (float)W) x1 = (float)W;
    if (y1 > (float)H) y1 = (float)H;
    ya = up(y0 - 0.5f); yb = up(y1 - 0.5f);
    if (ya >= yb || up(x0 - 0.5f) >= up(x1 - 0.5f)) return;          /* it covers no pixel's middle: most far ones */
    for (i = 1; i + 1 < n; i++) {                         /* the widest corner gives the steadiest steps */
        float d = (sx[i] - sx[0]) * (sy[i + 1] - sy[0]) - (sx[i + 1] - sx[0]) * (sy[i] - sy[0]);
        area += d;
        if (fabsf(d) > best) { best = fabsf(d); i1 = i; i2 = i + 1; }
    }
    if (best < 1e-6f) return;
    if (S.cull && area > 0) return;                       /* y runs down here, so counter-clockwise is negative */
    for (i = 0; i < n; i++) {
        float q = a[P_Q][i];
        if (t) { a[P_U][i] = p[i].u * q * (float)t->w; a[P_V][i] = p[i].v * q * (float)t->h; }
        for (k = 0; k < 4; k++) { a[P_R + k][i] = p[i].c[k] * q; if (p[i].c[k] != p[0].c[k]) flat = 0; }
    }
    det = 1.0f / ((sx[i1] - sx[0]) * (sy[i2] - sy[0]) - (sx[i2] - sx[0]) * (sy[i1] - sy[0]));
    for (k = 0; k < P_N; k++) {
        float d1, d2;
        if ((k == P_U || k == P_V) && !t) continue;
        if (k >= P_R && flat) break;
        d1 = a[k][i1] - a[k][0]; d2 = a[k][i2] - a[k][0];
        P[k].dx = (d1 * (sy[i2] - sy[0]) - d2 * (sy[i1] - sy[0])) * det;
        P[k].dy = (d2 * (sx[i1] - sx[0]) - d1 * (sx[i2] - sx[0])) * det;
        P[k].o = a[k][0] - P[k].dx * sx[0] - P[k].dy * sy[0];
    }
    if (S.offset) P[P_Z].o += S.off_f * (fabsf(P[P_Z].dx) > fabsf(P[P_Z].dy) ? fabsf(P[P_Z].dx) : fabsf(P[P_Z].dy)) + S.off_u / 4194304.0f;
    if (flat) for (k = 0; k < 4; k++) fc[k] = (int32_t)(p[0].c[k] * 256 / 255 + 0.5f) << 8;
    if (S.fog) { fr = (uint32_t)(S.fogc[0] * 255); fg = (uint32_t)(S.fogc[1] * 255); fb = (uint32_t)(S.fogc[2] * 255); }
    plain = t && !t->soft && !S.blend && S.depth_test && S.depth_write;
    for (y = ya; y < yb; y++) {
        float c = (float)y + 0.5f, lo = 1e9f, hi = -1e9f, q, iw, un = 0, vn = 0, zv, fogk = S.fog ? 256.0f / (S.fog1 - S.fog0) : 0, col[4] = { 0, 0, 0, 0 };
        int x, xa, xb;
        uint32_t *o;
        float *d;
        int32_t fogv = 256;
        for (i = 0, k = n - 1; i < n; k = i++) {          /* where this row crosses the edges, worked out from the upper end */
            int m = sy[i] < sy[k] || (sy[i] == sy[k] && sx[i] < sx[k]) ? i : k, b = m == i ? k : i;
            float X;
            if (sy[m] > c || sy[b] <= c) continue;
            X = sx[m] + (c - sy[m]) * ((sx[b] - sx[m]) / (sy[b] - sy[m]));
            if (X < lo) lo = X;
            if (X > hi) hi = X;
        }
        if (hi <= lo) continue;
        if (lo < 0) lo = 0;
        if (hi > (float)W) hi = (float)W;
        xa = up(lo - 0.5f); xb = up(hi - 0.5f);
        if (xa >= xb) continue;
        o = colour + y * W; d = depth + y * W;
        {
            float px = (float)xa + 0.5f;
#define AT(k) (P[k].o + P[k].dx * px + P[k].dy * c)
            zv = AT(P_Z); q = AT(P_Q);
            iw = 1.0f / q;
            if (t) { un = AT(P_U); vn = AT(P_V); }
            if (!flat) for (k = 0; k < 4; k++) col[k] = AT(P_R + k);
            if (S.fog) { fogv = (int32_t)((S.fog1 - iw) * fogk); fogv = fogv < 0 ? 0 : fogv > 256 ? 256 : fogv; }
#undef AT
        }
        for (x = xa; x < xb; x += SPAN) {
            int m = xb - x < SPAN ? xb - x : SPAN;
            float q2 = q + P[P_Q].dx * (float)m, iw2, k1 = 65536.0f, inv = m == SPAN ? 1.0f / SPAN : 1.0f / (float)m;
            Span s;
            if (q2 < 1e-9f) q2 = 1e-9f;
            iw2 = 1.0f / q2;
            s.z = zv; s.dz = P[P_Z].dx;
            zv += s.dz * (float)m;
            s.u = s.v = s.du = s.dv = 0;
            if (t) {
                float un2 = un + P[P_U].dx * (float)m, vn2 = vn + P[P_V].dx * (float)m;
                s.u = (int32_t)(un * iw * k1); s.v = (int32_t)(vn * iw * k1);
                s.du = (int32_t)(((un2 * iw2) - (un * iw)) * k1 * inv); s.dv = (int32_t)(((vn2 * iw2) - (vn * iw)) * k1 * inv);
                un = un2; vn = vn2;
            }
            if (flat) for (k = 0; k < 4; k++) { s.c[k] = fc[k]; s.dc[k] = 0; }
            else for (k = 0; k < 4; k++) {
                float c2 = col[k] + P[P_R + k].dx * (float)m;
                s.c[k] = (int32_t)(col[k] * iw * (256 * 256 / 255.0f)); s.dc[k] = (int32_t)((c2 * iw2 - col[k] * iw) * (256 * 256 / 255.0f) * inv);
                col[k] = c2;
            }
            s.f = 65536; s.df = 0;
            if (S.fog) {
                int32_t f2 = (int32_t)((S.fog1 - iw2) * fogk);
                f2 = f2 < 0 ? 0 : f2 > 256 ? 256 : f2;
                s.f = fogv << 8; s.df = ((f2 - fogv) << 8) / m;
                fogv = f2;
            }
            q = q2; iw = iw2;
            if (plain) {
                if (flat) span(&s, t, o + x, d + x, m, aref, fr, fg, fb, 0, 1, 1); else span(&s, t, o + x, d + x, m, aref, fr, fg, fb, 0, 0, 1);
            } else if (t) span(&s, t, o + x, d + x, m, aref, fr, fg, fb, 1, 0, 1);
            else span(&s, t, o + x, d + x, m, aref, fr, fg, fb, 1, 0, 0);
        }
    }
}

/* ---------------------------------------------------------------- from corners to the screen */
static void product(Mat *o, const Mat *a, const Mat *b)            /* columns first, as OpenGL keeps them */
{
    Mat r;
    int i, j;
    for (i = 0; i < 4; i++) for (j = 0; j < 4; j++)
        r.m[i * 4 + j] = a->m[j] * b->m[i * 4] + a->m[4 + j] * b->m[i * 4 + 1] + a->m[8 + j] * b->m[i * 4 + 2] + a->m[12 + j] * b->m[i * 4 + 3];
    *o = r;
}
static inline void corner(Clip *o, const Mat *m, const Vert *v)
{
    __m128 r = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(m->m), _mm_set1_ps(v->p[0])), _mm_mul_ps(_mm_loadu_ps(m->m + 4), _mm_set1_ps(v->p[1]))),
                          _mm_add_ps(_mm_mul_ps(_mm_loadu_ps(m->m + 8), _mm_set1_ps(v->p[2])), _mm_loadu_ps(m->m + 12)));
    _mm_storeu_ps(&o->x, r);
    o->u = v->u; o->v = v->v;
    o->c[0] = v->c[0]; o->c[1] = v->c[1]; o->c[2] = v->c[2]; o->c[3] = v->c[3];
}
static int outside(const Clip *p)
{
    return (p->x < -p->w) | (p->x > p->w) << 1 | (p->y < -p->w) << 2 | (p->y > p->w) << 3 | (p->z < -p->w) << 4 | (p->z > p->w) << 5;
}
static void between(Clip *o, const Clip *a, const Clip *b, float k)
{
    const float *p = &a->x, *q = &b->x;
    float *r = &o->x;
    int i;
    for (i = 0; i < 10; i++) r[i] = p[i] + (q[i] - p[i]) * k;
}
static void polygon(const Clip *p, int n)
{
    Clip o[12];
    int i, k = n - 1, m = 0, all = 63, any = 0;
    for (i = 0; i < n; i++) { int c = outside(&p[i]); all &= c; any |= c; }
    if (all) return;
    if (!(any & 16)) { fill(p, n); return; }
    for (i = 0; i < n; k = i++) {                         /* only the near plane has to be cut away; fill leaves out what is off the screen */
        float da = p[k].z + p[k].w, db = p[i].z + p[i].w;
        if ((da < 0) != (db < 0)) between(&o[m++], &p[k], &p[i], da / (da - db));
        if (db >= 0) o[m++] = p[i];
    }
    for (i = 0; i < m; i++) if (o[i].w < 1e-6f) return;
    if (m > 2) fill(o, m);
}
static void line(const Clip *a, const Clip *b)
{
    Clip p = *a, q = *b;
    float da = p.z + p.w, db = q.z + q.w, x0, y0, z0, x1, y1, z1, n;
    int i, j, k, wide = (int)(S.line + 0.5f), steps;
    uint32_t c;
    if (da < 0 && db < 0) return;
    if (da < 0) between(&p, a, b, da / (da - db));
    if (db < 0) between(&q, b, a, db / (db - da));
    if (p.w < 1e-6f || q.w < 1e-6f || (outside(&p) & outside(&q))) return;
    x0 = (p.x / p.w + 1) * 0.5f * (float)W; y0 = (1 - p.y / p.w) * 0.5f * (float)H; z0 = p.z / p.w * 0.5f + 0.5f;
    x1 = (q.x / q.w + 1) * 0.5f * (float)W; y1 = (1 - q.y / q.w) * 0.5f * (float)H; z1 = q.z / q.w * 0.5f + 0.5f;
    n = fabsf(x1 - x0) > fabsf(y1 - y0) ? fabsf(x1 - x0) : fabsf(y1 - y0);
    if (n > 20000) return;
    steps = (int)n + 1;
    c = (uint32_t)p.c[0] | (uint32_t)p.c[1] << 8 | (uint32_t)p.c[2] << 16;
    for (i = 0; i <= steps; i++) {
        float k2 = (float)i / (float)steps, z = z0 + (z1 - z0) * k2;
        int x = (int)floorf(x0 + (x1 - x0) * k2), y = (int)floorf(y0 + (y1 - y0) * k2);
        for (j = 0; j < wide; j++) for (k = 0; k < wide; k++) {
            int X = x + j - wide / 2, Y = y + k - wide / 2;
            if (X < 0 || Y < 0 || X >= W || Y >= H || (S.depth_test && z >= depth[Y * W + X])) continue;
            colour[Y * W + X] = c;
            if (S.depth_test && S.depth_write) depth[Y * W + X] = z;
        }
    }
}
static void draw(const Mat *m, GLenum mode, const Vert *v, int n)
{
    Clip p[4];
    int i;
    if (mode == GL_QUADS) for (i = 0; i + 3 < n; i += 4) {
        const uint8_t *a = v[i].c, *b = v[i + 1].c, *c = v[i + 2].c, *d = v[i + 3].c;
        int k, bent = 0;
        corner(&p[0], m, &v[i]); corner(&p[1], m, &v[i + 1]); corner(&p[2], m, &v[i + 2]); corner(&p[3], m, &v[i + 3]);
        for (k = 0; k < 4; k++) { int e = a[k] + c[k] - b[k] - d[k]; if (e > 2 || e < -2) bent = 1; }
        if (!bent) { polygon(p, 4); continue; }
        polygon(p, 3);                                    /* colours that don't run evenly: two triangles, as a card draws it */
        p[1] = p[2]; p[2] = p[3];
        polygon(p, 3);
    } else if (mode == GL_TRIANGLES) for (i = 0; i + 2 < n; i += 3) {
        corner(&p[0], m, &v[i]); corner(&p[1], m, &v[i + 1]); corner(&p[2], m, &v[i + 2]);
        polygon(p, 3);
    } else if (mode == GL_TRIANGLE_FAN) for (i = 1; i + 1 < n; i++) {
        corner(&p[0], m, &v[0]); corner(&p[1], m, &v[i]); corner(&p[2], m, &v[i + 1]);
        polygon(p, 3);
    } else if (mode == GL_LINES) for (i = 0; i + 1 < n; i += 2) { corner(&p[0], m, &v[i]); corner(&p[1], m, &v[i + 1]); line(&p[0], &p[1]); }
}
/* where the eye is, in the list's own space: the point that lands on x = y = w = 0. 0: there is none (nothing is seen in perspective) */
static int eye_of(const Mat *m, float e[3])
{
    const float *a = m->m;
    float A[3][4] = { { a[0], a[4], a[8], -a[12] }, { a[1], a[5], a[9], -a[13] }, { a[3], a[7], a[11], -a[15] } }, det;
#define D3(i, j, k) (A[0][i] * (A[1][j] * A[2][k] - A[1][k] * A[2][j]) - A[0][j] * (A[1][i] * A[2][k] - A[1][k] * A[2][i]) + A[0][k] * (A[1][i] * A[2][j] - A[1][j] * A[2][i]))
    det = D3(0, 1, 2);
    if (fabsf(det) < 1e-12f) return 0;
    e[0] = D3(3, 1, 2) / det; e[1] = D3(0, 3, 2) / det; e[2] = D3(0, 1, 3) / det;
#undef D3
    return 1;
}
static void run_list(const Mat *m, int l)
{
    const List *q = &list[l];
    GLuint was = S.bound;
    int i, k, all = 63, know;
    float e[3];
    if (!q->nv) return;
    for (i = 0; i < 8; i++) {
        Vert v;
        Clip p;
        memset(&v, 0, sizeof(v));
        v.p[0] = i & 1 ? q->hi[0] : q->lo[0]; v.p[1] = i & 2 ? q->hi[1] : q->lo[1]; v.p[2] = i & 4 ? q->hi[2] : q->lo[2];
        corner(&p, m, &v);
        all &= outside(&p);
    }
    if (all) return;
    know = S.cull && q->f && eye_of(m, e);
    for (i = 0; i < q->nb; i++) {
        const Batch *b = &q->b[i];
        if (b->tex) S.bound = b->tex;
        if (!know || b->mode != GL_QUADS) { draw(m, b->mode, q->v + b->at, b->n); continue; }
        for (k = b->at; k + 3 < b->at + b->n; k += 4) {
            const Face *f = &q->f[k / 4];
            if (f->n[0] * e[0] + f->n[1] * e[1] + f->n[2] * e[2] > f->d) draw(m, GL_QUADS, q->v + k, 4);
        }
    }
    S.bound = was;
}
void sx_gl_sync(void)                         /* what waits is drawn before anything changes */
{
    int i, j, n = nwait;
    GLuint last;
    if (!n) return;
    nwait = 0;
    for (i = 1; i < n; i++) {
        struct { Mat m; float d; int l; } k;
        memcpy(&k, &wait_l[i], sizeof(k));
        for (j = i; j > 0 && wait_l[j - 1].d > k.d; j--) wait_l[j] = wait_l[j - 1];
        memcpy(&wait_l[j], &k, sizeof(k));
    }
    last = S.bound;
    for (i = 0; i < n; i++) run_list(&wait_l[i].m, wait_l[i].l);
    S.bound = last;
}

/* ---------------------------------------------------------------- OpenGL's own names */
static void flag(GLenum w, int on)
{
    sx_gl_sync();
    switch (w) {
    case GL_CULL_FACE: S.cull = on; break;
    case GL_FOG: S.fog = on; break;
    case GL_DEPTH_TEST: S.depth_test = on; break;
    case GL_ALPHA_TEST: S.alpha_test = on; break;
    case GL_BLEND: S.blend = on; break;
    case GL_TEXTURE_2D: S.tex2d = on; break;
    case GL_POLYGON_OFFSET_FILL: S.offset = on; break;
    default: break;
    }
}
void glEnable(GLenum w) { flag(w, 1); }
void glDisable(GLenum w) { flag(w, 0); }
void glAlphaFunc(GLenum f, GLclampf ref) { (void)f; sx_gl_sync(); S.alpha_ref = ref; }
void glBlendFunc(GLenum s, GLenum d) { (void)s; sx_gl_sync(); S.add = d == GL_ONE; }
void glDepthMask(GLboolean on) { sx_gl_sync(); S.depth_write = on; }
void glPolygonOffset(GLfloat f, GLfloat u) { sx_gl_sync(); S.off_f = f; S.off_u = u; }
void glLineWidth(GLfloat w) { S.line = w; }
void glFogf(GLenum p, GLfloat v) { sx_gl_sync(); if (p == GL_FOG_START) S.fog0 = v; else if (p == GL_FOG_END) S.fog1 = v; }
void glFogi(GLenum p, GLint v) { (void)p; (void)v; }
void glFogfv(GLenum p, const GLfloat *v) { sx_gl_sync(); if (p == GL_FOG_COLOR) memcpy(S.fogc, v, sizeof(S.fogc)); }
void glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a) { (void)a; S.clear[0] = r; S.clear[1] = g; S.clear[2] = b; }
void glClear(GLbitfield m)
{
    uint32_t c = (uint32_t)(S.clear[0] * 255 + 0.5f) | (uint32_t)(S.clear[1] * 255 + 0.5f) << 8 | (uint32_t)(S.clear[2] * 255 + 0.5f) << 16;
    int i;
    sx_gl_sync();
    if (blind) return;
    if (m & GL_COLOR_BUFFER_BIT) for (i = 0; i < W * H; i++) colour[i] = c;
    if (m & GL_DEPTH_BUFFER_BIT) for (i = 0; i < W * H; i++) depth[i] = 1.0f;
}
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }      /* always the whole picture */
#define M (&stack[which][top[which]])
void glMatrixMode(GLenum m) { which = m == GL_PROJECTION; }
void glLoadIdentity(void)
{
    memset(M, 0, sizeof(Mat));
    M->m[0] = M->m[5] = M->m[10] = M->m[15] = 1;
    both_ok = 0;
}
void glPushMatrix(void) { if (top[which] < 31) { stack[which][top[which] + 1] = *M; top[which]++; } }
void glPopMatrix(void) { if (top[which]) top[which]--; both_ok = 0; }
static void times(const Mat *b) { product(M, M, b); both_ok = 0; }
void glTranslatef(GLfloat x, GLfloat y, GLfloat z)
{
    Mat b = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
    b.m[12] = x; b.m[13] = y; b.m[14] = z;
    times(&b);
}
void glScalef(GLfloat x, GLfloat y, GLfloat z)
{
    Mat b = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };
    b.m[0] = x; b.m[5] = y; b.m[10] = z;
    times(&b);
}
void glRotatef(GLfloat a, GLfloat x, GLfloat y, GLfloat z)
{
    float n = sqrtf(x * x + y * y + z * z), c = cosf(a * 3.14159265f / 180), s = sinf(a * 3.14159265f / 180), k = 1 - c;
    Mat b;
    if (n < 1e-9f) return;
    x /= n; y /= n; z /= n;
    memset(&b, 0, sizeof(b));
    b.m[0] = x * x * k + c; b.m[1] = y * x * k + z * s; b.m[2] = x * z * k - y * s;
    b.m[4] = x * y * k - z * s; b.m[5] = y * y * k + c; b.m[6] = y * z * k + x * s;
    b.m[8] = x * z * k + y * s; b.m[9] = y * z * k - x * s; b.m[10] = z * z * k + c;
    b.m[15] = 1;
    times(&b);
}
void glFrustum(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f)
{
    Mat m;
    memset(&m, 0, sizeof(m));
    m.m[0] = (float)(2 * n / (r - l)); m.m[5] = (float)(2 * n / (t - b));
    m.m[8] = (float)((r + l) / (r - l)); m.m[9] = (float)((t + b) / (t - b)); m.m[10] = (float)(-(f + n) / (f - n)); m.m[11] = -1;
    m.m[14] = (float)(-2 * f * n / (f - n));
    times(&m);
}
void glGenTextures(GLsizei n, GLuint *t)
{
    Tex *q = (Tex *)realloc(tex, (size_t)(ntex + n) * sizeof(Tex));
    int i;
    for (i = 0; i < n; i++) t[i] = q ? (GLuint)(ntex + i + 1) : 0;
    if (!q) return;
    tex = q;
    memset(tex + ntex, 0, (size_t)n * sizeof(Tex));
    ntex += n;
}
void glDeleteTextures(GLsizei n, const GLuint *t)      /* its memory is given back; the number isn't handed out again */
{
    int i;
    sx_gl_sync();
    for (i = 0; i < n; i++) if (t[i] && t[i] <= (GLuint)ntex) {
        free(tex[t[i] - 1].px);
        memset(&tex[t[i] - 1], 0, sizeof(Tex));
        if (S.bound == t[i]) S.bound = 0;
    }
}
void glBindTexture(GLenum w, GLuint t) { (void)w; if (!making) sx_gl_sync(); S.bound = t; }
void glTexParameteri(GLenum w, GLenum p, GLint v)
{
    (void)w;
    if (p == GL_TEXTURE_MAG_FILTER && S.bound && S.bound <= (GLuint)ntex) tex[S.bound - 1].soft = v == GL_LINEAR;
}
/* sides must be powers of two, as OpenGL 1.1 asks */
void glTexImage2D(GLenum a, GLint level, GLint inner, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void *px)
{
    Tex *t = S.bound && S.bound <= (GLuint)ntex ? &tex[S.bound - 1] : NULL;
    (void)a; (void)level; (void)inner; (void)border; (void)fmt; (void)type;
    sx_gl_sync();
    if (!t || w < 1 || h < 1 || (w & (w - 1)) || (h & (h - 1))) return;
    free(t->px);
    if (!(t->px = (uint32_t *)calloc((size_t)(w * h), 4))) return;
    t->w = w; t->h = h;
    if (px) memcpy(t->px, px, (size_t)(w * h) * 4);
}
void glTexSubImage2D(GLenum a, GLint level, GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum type, const void *px)
{
    Tex *t = S.bound && S.bound <= (GLuint)ntex ? &tex[S.bound - 1] : NULL;
    int j;
    (void)a; (void)level; (void)fmt; (void)type;
    sx_gl_sync();
    if (!t || !t->px || x < 0 || y < 0 || x + w > t->w || y + h > t->h) return;
    for (j = 0; j < h; j++) memcpy(t->px + (y + j) * t->w + x, (const uint32_t *)px + j * w, (size_t)w * 4);
}
GLuint glGenLists(GLsizei n)
{
    List *q = (List *)realloc(list, (size_t)(nlist + n) * sizeof(List));
    if (!q) return 0;
    list = q;
    memset(list + nlist, 0, (size_t)n * sizeof(List));
    nlist += n;
    return (GLuint)(nlist - n + 1);
}
void glNewList(GLuint l, GLenum mode)
{
    (void)mode;
    sx_gl_sync();
    if (!l || l > (GLuint)nlist) return;
    making = (int)l;
    list[l - 1].nb = list[l - 1].nv = 0;
}
void glEndList(void)
{
    List *q = &list[making - 1];
    int i, k;
    if (!making) return;
    making = 0;
    for (k = 0; k < 3; k++) { q->lo[k] = 1e9f; q->hi[k] = -1e9f; }
    for (i = 0; i < q->nv; i++) for (k = 0; k < 3; k++) {
        if (q->v[i].p[k] < q->lo[k]) q->lo[k] = q->v[i].p[k];
        if (q->v[i].p[k] > q->hi[k]) q->hi[k] = q->v[i].p[k];
    }
    for (i = 0; i < q->nb; i++) if (q->b[i].mode != GL_QUADS || q->b[i].n % 4) { free(q->f); q->f = NULL; q->room_f = 0; return; }
    if (!grow(&q->f, &q->room_f, q->nv / 4 + 1, sizeof(Face))) return;
    for (i = 0; i < q->nv / 4; i++) {
        const float *a = q->v[i * 4].p, *b = q->v[i * 4 + 1].p, *c = q->v[i * 4 + 2].p, *d = q->v[i * 4 + 3].p;
        float x[3], y[3];
        Face *f = &q->f[i];
        for (k = 0; k < 3; k++) { x[k] = c[k] - a[k]; y[k] = d[k] - b[k]; }
        f->n[0] = x[1] * y[2] - x[2] * y[1]; f->n[1] = x[2] * y[0] - x[0] * y[2]; f->n[2] = x[0] * y[1] - x[1] * y[0];
        f->d = f->n[0] * a[0] + f->n[1] * a[1] + f->n[2] * a[2];
    }
}
static const Mat *whole(void)
{
    if (!both_ok) { product(&both, &stack[1][top[1]], &stack[0][top[0]]); both_ok = 1; }
    return &both;
}
void glCallList(GLuint l)
{
    const Mat *m = whole();
    if (blind || !l || l > (GLuint)nlist || !list[l - 1].nv) return;
    if (S.blend || !S.depth_test || !S.depth_write || !grow(&wait_l, &room_wait, nwait + 1, sizeof(*wait_l))) { run_list(m, (int)l - 1); return; }
    wait_l[nwait].m = *m;
    wait_l[nwait].l = (int)l - 1;
    {                                                     /* how far off its middle is: w is the distance ahead */
        const List *q = &list[l - 1];
        float x = (q->lo[0] + q->hi[0]) / 2, y = (q->lo[1] + q->hi[1]) / 2, z = (q->lo[2] + q->hi[2]) / 2;
        wait_l[nwait++].d = m->m[3] * x + m->m[7] * y + m->m[11] * z + m->m[15];
    }
}
void glBegin(GLenum mode) { if (!making) sx_gl_sync(); begun = mode; nim = 0; }
void glEnd(void)
{
    if (!making) { if (!blind) draw(whole(), begun, im, nim); return; }
    {
        List *q = &list[making - 1];
        Batch *b;
        if (!nim || !grow(&q->b, &q->room_b, q->nb + 1, sizeof(Batch)) || !grow(&q->v, &q->room_v, q->nv + nim, sizeof(Vert))) return;
        b = &q->b[q->nb++];
        b->tex = S.bound; b->mode = begun; b->at = q->nv; b->n = nim;
        memcpy(q->v + q->nv, im, (size_t)nim * sizeof(Vert));
        q->nv += nim;
    }
}
void glVertex3f(GLfloat x, GLfloat y, GLfloat z)
{
    Vert *v;
    if (nim >= room_im && !grow(&im, &room_im, nim + 1, sizeof(Vert))) return;
    v = &im[nim++];
    v->p[0] = x; v->p[1] = y; v->p[2] = z;
    v->u = S.u; v->v = S.v;
    memcpy(v->c, S.c, 4);
}
void glVertex2f(GLfloat x, GLfloat y) { glVertex3f(x, y, 0); }
void glTexCoord2f(GLfloat u, GLfloat v) { S.u = u; S.v = v; }
static uint8_t byte(float v) { return (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : (int)(v * 255 + 0.5f)); }
void glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { S.c[0] = byte(r); S.c[1] = byte(g); S.c[2] = byte(b); S.c[3] = byte(a); }
void glColor3f(GLfloat r, GLfloat g, GLfloat b) { glColor4f(r, g, b, 1); }
void glColor3ub(GLubyte r, GLubyte g, GLubyte b) { S.c[0] = r; S.c[1] = g; S.c[2] = b; S.c[3] = 255; }
