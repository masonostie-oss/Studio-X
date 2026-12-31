/* The stand-in DSi's 3D: the geometry side in the hardware's own fixed point (matrices, culling, clipping, and the
 * 2,048 polygon and 6,144 vertex lists it can overflow), texture memory handed out from the banks the game maps, and
 * a plain software drawer for the picture. After GBATEK; the drawer is close to the hardware's, not pixel for pixel
 * (edges can differ by a pixel; no lights, toon shading, edge marking or anti-aliasing). SPDX-License-Identifier: MIT */
#include "sx_int.h"
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- texture memory: one block list per kind */
typedef struct { uint32_t at, n; } Block;
#define BLOCKS_MAX 2048
typedef struct { Block b[BLOCKS_MAX]; int n; } Pool;
static Pool tex_pool, pal_pool;

/* first fit in the mapped banks; a piece may run from one bank into the next if both are mapped. -1 = no room */
static int32_t pool_take(Pool *p, uint32_t n, uint32_t align, const uint32_t (*bank)[2], int banks, unsigned mapped)
{
    int i, k;
    for (i = 0; i < banks; i++) {
        uint32_t at, end;
        if (!(mapped >> i & 1)) continue;
        at = bank[i][0];
        for (end = at + bank[i][1]; i + 1 < banks && (mapped >> (i + 1) & 1); i++) end += bank[i + 1][1];
        for (k = 0; k <= p->n; k++) {
            uint32_t stop = k < p->n && p->b[k].at < end ? p->b[k].at : end;
            if (k < p->n && p->b[k].at + p->b[k].n <= at) continue;
            if (stop >= at + n) {
                if (p->n >= BLOCKS_MAX) return -1;
                memmove(&p->b[k + 1], &p->b[k], (size_t)(p->n - k) * sizeof(Block));
                p->b[k].at = at;
                p->b[k].n = n;
                p->n++;
                return (int32_t)at;
            }
            if (k == p->n || p->b[k].at >= end) break;
            at = (p->b[k].at + p->b[k].n + align - 1) & ~(align - 1);
        }
    }
    return -1;
}
static void pool_give(Pool *p, uint32_t at)
{
    int k;
    for (k = 0; k < p->n; k++) if (p->b[k].at == at) {
        p->n--;
        memmove(&p->b[k], &p->b[k + 1], (size_t)(p->n - k) * sizeof(Block));
        return;
    }
}
static uint32_t pool_used(const Pool *p) { uint32_t s = 0; int k; for (k = 0; k < p->n; k++) s += p->b[k].n; return s; }
static const uint32_t TEX_BANK[4][2] = { { 0, 0x20000 }, { 0x20000, 0x20000 }, { 0x40000, 0x20000 }, { 0x60000, 0x20000 } };
static const uint32_t PAL_BANK[3][2] = { { 0, 0x10000 }, { 0x10000, 0x4000 }, { 0x14000, 0x4000 } };

typedef struct {
    int made, w, h, fmt, param, pal;
    int32_t at;                               /* in texture memory, -1 = none */
    uint32_t bytes;
    uint8_t *raw;
    uint16_t *px;                             /* worked out from raw and the palette: RGB555, and alpha 0..31 */
    uint8_t *al;
    int stale;
} Tex;
typedef struct { int uses; int32_t at; int n; uint16_t c[256]; } Pal;
#define TEX_MAX 2048
static Tex tex[TEX_MAX];
static Pal pal[TEX_MAX];
static int active;
static const char *const FMT_NAME[9] = { "none", "32 colours, see-through", "4 colours", "16 colours", "256 colours",
                                         "compressed", "8 colours, see-through", "full colour", "full colour" };

static void count_tex(void)
{
    int i;
    sx_stats.tex_used = pool_used(&tex_pool);
    sx_stats.pal_used = pool_used(&pal_pool);
    sx_stats.textures = 0;
    for (i = 1; i < TEX_MAX; i++) sx_stats.textures += tex[i].at >= 0 && tex[i].made;
}
static void pal_drop(int i)
{
    if (!i || --pal[i].uses > 0) return;
    pool_give(&pal_pool, (uint32_t)pal[i].at);
    memset(&pal[i], 0, sizeof(pal[i]));
}
static void tex_empty(Tex *t)
{
    if (t->at >= 0) pool_give(&tex_pool, (uint32_t)t->at);
    free(t->raw); free(t->px); free(t->al);
    t->raw = NULL; t->px = NULL; t->al = NULL;
    t->at = -1;
    t->bytes = 0;
    t->w = t->h = t->fmt = 0;
}
int glGenTextures(int n, int *names)
{
    int i, k;
    for (i = 0, k = 1; i < n; i++) {
        while (k < TEX_MAX && tex[k].made) k++;
        if (k >= TEX_MAX) return 0;
        memset(&tex[k], 0, sizeof(tex[k]));
        tex[k].made = 1;
        tex[k].at = -1;
        names[i] = k;
    }
    return 1;
}
int glDeleteTextures(int n, int *names)
{
    int i;
    for (i = 0; i < n; i++) {
        int k = names[i];
        if (k <= 0 || k >= TEX_MAX || !tex[k].made) continue;
        tex_empty(&tex[k]);
        pal_drop(tex[k].pal);
        memset(&tex[k], 0, sizeof(tex[k]));
        if (active == k) active = 0;
        names[i] = 0;
    }
    count_tex();
    return 1;
}
void glResetTextures(void)                      /* every texture and palette gone at once, all of the memory free */
{
    int i;
    for (i = 1; i < TEX_MAX; i++) if (tex[i].made) { tex_empty(&tex[i]); pal_drop(tex[i].pal); memset(&tex[i], 0, sizeof(tex[i])); }
    active = 0;
    count_tex();
}
int glBindTexture(int target, int name)
{
    (void)target;
    active = name > 0 && name < TEX_MAX && tex[name].made ? name : 0;
    return active == name;
}
void glTexParameter(int target, int param) { (void)target; if (active) { tex[active].param = param; tex[active].stale = 1; } }
static int size_of(int s) { return s >= 8 ? s : s >= 0 ? 8 << s : 0; }   /* a TEXTURE_SIZE_ number, or texels */
int glTexImage2D(int target, int empty, GL_TEXTURE_TYPE_ENUM type, int sx, int sy, int empty2, int param, const void *px)
{
    static const uint8_t BITS[9] = { 0, 8, 2, 4, 8, 3, 8, 16, 16 };
    Tex *t = &tex[active];
    int w = size_of(sx), h = size_of(sy);
    uint32_t n;
    (void)target; (void)empty; (void)empty2;
    if (!active) return 0;
    if (type == GL_NOTEXTURE) { tex_empty(t); count_tex(); return 1; }
    if (type == GL_COMPRESSED) { sx_unsupported("compressed textures"); return 0; }
    if (w > 1024 || h > 1024 || (w & (w - 1)) || (h & (h - 1))) return 0;
    n = (uint32_t)w * (uint32_t)h * BITS[type] / 8;
    if (n != t->bytes || t->at < 0) {
        tex_empty(t);
        t->at = pool_take(&tex_pool, n, 8, TEX_BANK, 4, sx_tex_banks);
        if (t->at >= 0) {
            t->raw = (uint8_t *)calloc(n, 1);
            t->px = (uint16_t *)calloc((size_t)w * h, 2);
            t->al = (uint8_t *)calloc((size_t)w * h, 1);
        }
        if (t->at < 0 || !t->raw || !t->px || !t->al) { tex_empty(t); count_tex(); return 0; }
        t->bytes = n;
    } else if (w * h != t->w * t->h) {            /* the same bytes in another shape */
        free(t->px); free(t->al);
        t->px = (uint16_t *)calloc((size_t)w * h, 2);
        t->al = (uint8_t *)calloc((size_t)w * h, 1);
        if (!t->px || !t->al) { tex_empty(t); count_tex(); return 0; }
    }
    t->w = w; t->h = h; t->fmt = type; t->param = param;
    if (px) memcpy(t->raw, px, n);
    if (type == GL_RGB) { uint32_t i; for (i = 1; i < n; i += 2) t->raw[i] |= 0x80; }
    t->stale = 1;
    count_tex();
    return 1;
}
int glColorTableEXT(int target, int empty, uint16_t n, int empty2, int empty3, const uint16_t *table)
{
    Tex *t = &tex[active];
    int i;
    (void)target; (void)empty; (void)empty2; (void)empty3;
    if (!active) return 0;
    pal_drop(t->pal);
    t->pal = 0;
    t->stale = 1;
    count_tex();
    if (!n) return 1;
    if (n > 256) return 0;
    for (i = 1; i < TEX_MAX && pal[i].uses; i++) ;
    if (i >= TEX_MAX) return 0;
    pal[i].at = pool_take(&pal_pool, (uint32_t)n * 2, t->fmt == GL_RGB4 ? 8 : 16, PAL_BANK, 3, sx_pal_banks);
    if (pal[i].at < 0) return 0;
    pal[i].uses = 1;
    pal[i].n = n;
    if (table) memcpy(pal[i].c, table, (size_t)n * 2);
    t->pal = i;
    count_tex();
    return 1;
}
int glAssignColorTable(int target, int name)
{
    (void)target;
    if (!active || name <= 0 || name >= TEX_MAX || !tex[name].made || !tex[name].pal) return 0;
    if (tex[active].pal == tex[name].pal) return 1;
    pal_drop(tex[active].pal);
    tex[active].pal = tex[name].pal;
    pal[tex[active].pal].uses++;
    tex[active].stale = 1;
    count_tex();
    return 1;
}
static void decode(Tex *t)
{
    const uint16_t *c = pal[t->pal].c;
    int i, n = t->w * t->h, clear0 = !!(t->param & GL_TEXTURE_COLOR0_TRANSPARENT);
    t->stale = 0;
    for (i = 0; i < n; i++) {
        int k, a = 31;
        uint16_t v;
        switch (t->fmt) {
        case GL_RGB32_A3: k = t->raw[i] & 31; a = t->raw[i] >> 5; a = a * 4 + a / 2; v = c[k]; break;
        case GL_RGB8_A5:  k = t->raw[i] & 7; a = t->raw[i] >> 3; v = c[k]; break;
        case GL_RGB4:   k = t->raw[i / 4] >> (i % 4 * 2) & 3; v = c[k]; if (clear0 && !k) a = 0; break;
        case GL_RGB16:  k = t->raw[i / 2] >> (i % 2 * 4) & 15; v = c[k]; if (clear0 && !k) a = 0; break;
        case GL_RGB256: k = t->raw[i]; v = c[k]; if (clear0 && !k) a = 0; break;
        default: v = (uint16_t)(t->raw[i * 2] | t->raw[i * 2 + 1] << 8); if (!(v & 0x8000)) a = 0; break;
        }
        t->px[i] = v & 0x7FFF;
        t->al[i] = (uint8_t)a;
    }
}
int sx_gx_texture(int id, int side, uint16_t *px, int *w, int *h, int *bytes, int *pal_bytes, const char **fmt)
{
    Tex *t;
    int i;
    if (id <= 0 || id >= TEX_MAX || !tex[id].made || tex[id].at < 0 || tex[id].w > side || tex[id].h > side) return 0;
    t = &tex[id];
    if (t->stale) decode(t);
    for (i = 0; i < t->w * t->h; i++) px[i] = (uint16_t)(t->al[i] ? t->px[i] | 0x8000 : 0);
    *w = t->w; *h = t->h;
    *bytes = (int)t->bytes;
    *pal_bytes = t->pal ? pal[t->pal].n * 2 : 0;
    *fmt = FMT_NAME[t->fmt];
    return 1;
}

/* ---------------------------------------------------------------- matrices: 20.12, rows times matrix as the hardware has it */
typedef struct { int32_t m[16]; } Mat;
static Mat proj, pos, texm, proj_st, pos_st[31], tex_st;
static int mode_now = GL_MODELVIEW, pos_sp, proj_sp, clip_stale;

static Mat *cur(void) { return mode_now == GL_PROJECTION ? &proj : mode_now == GL_TEXTURE ? &texm : &pos; }
static void ident(Mat *m) { int i; for (i = 0; i < 16; i++) m->m[i] = i % 5 ? 0 : 4096; }
static void mul(Mat *out, const Mat *a, const Mat *b)       /* out = a x b */
{
    Mat r;
    int i, j;
    for (i = 0; i < 4; i++) for (j = 0; j < 4; j++)
        r.m[i * 4 + j] = (int32_t)(((int64_t)a->m[i * 4] * b->m[j] + (int64_t)a->m[i * 4 + 1] * b->m[4 + j]
                                    + (int64_t)a->m[i * 4 + 2] * b->m[8 + j] + (int64_t)a->m[i * 4 + 3] * b->m[12 + j]) >> 12);
    *out = r;
}
static void apply(const Mat *a) { Mat *c = cur(); mul(c, a, c); clip_stale = 1; }
/* the 3D engine's own cost of each command in bus cycles (GBATEK); a multiply in GL_MODELVIEW also turns the other matrix */
static uint32_t cycles;
static void cost(int n, int multiplies) { cycles += (uint32_t)(n + (multiplies && mode_now == GL_MODELVIEW ? 30 : 0)); }
void glMatrixMode(int m) { cost(1, 0); mode_now = m; }
void glLoadIdentity(void) { cost(19, 0); ident(cur()); clip_stale = 1; }
void glPushMatrix(void)
{
    cost(17, 0);
    if (mode_now == GL_PROJECTION) { proj_st = proj; proj_sp = 1; }
    else if (mode_now == GL_TEXTURE) tex_st = texm;
    else if (pos_sp < 31) pos_st[pos_sp++] = pos;
    else sx_unsupported("more than 31 pushed matrices (the hardware has 31)");
}
void glPopMatrix(int n)
{
    cost(36, 0);
    if (mode_now == GL_PROJECTION) { if (proj_sp) proj = proj_st; proj_sp = 0; }
    else if (mode_now == GL_TEXTURE) texm = tex_st;
    else { pos_sp -= n; if (pos_sp < 0) pos_sp = 0; if (pos_sp < 31) pos = pos_st[pos_sp]; }
    clip_stale = 1;
}
void glTranslatef32(int x, int y, int z) { Mat t; cost(22, 1); ident(&t); t.m[12] = x; t.m[13] = y; t.m[14] = z; apply(&t); }
void glScalef32(int x, int y, int z) { Mat t; cost(22, 0); ident(&t); t.m[0] = x; t.m[5] = y; t.m[10] = z; apply(&t); }
static void rot(int a, int i, int j)          /* row i: cos at i, sin at j; row j: -sin at i, cos at j */
{
    Mat t;
    int s = sinLerp((int16_t)a), c = cosLerp((int16_t)a);
    cost(28, 1);
    ident(&t);
    t.m[i * 4 + i] = c; t.m[i * 4 + j] = s;
    t.m[j * 4 + i] = -s; t.m[j * 4 + j] = c;
    apply(&t);
}
void glRotateXi(int a) { rot(a, 1, 2); }
void glRotateYi(int a) { rot(a, 2, 0); }
void glRotateZi(int a) { rot(a, 0, 1); }
static int turn(float degrees) { return (int)(degrees * (DEGREES_IN_CIRCLE / 360.0f)); }
void glRotateX(float d) { glRotateXi(turn(d)); }
void glRotateY(float d) { glRotateYi(turn(d)); }
void glRotateZ(float d) { glRotateZi(turn(d)); }
void glTranslatef(float x, float y, float z) { glTranslatef32(floattof32(x), floattof32(y), floattof32(z)); }
void glScalef(float x, float y, float z) { glScalef32(floattof32(x), floattof32(y), floattof32(z)); }
void gluPerspective(float fovy, float aspect, float n, float f)
{
    gluPerspectivef32(turn(fovy), floattof32(aspect), floattof32(n), floattof32(f));
}
void glFrustumf32(int l, int r, int b, int t, int n, int f)
{
    Mat m;
    cost(35, 1);
    memset(&m, 0, sizeof(m));
    m.m[0] = divf32(2 * n, r - l);
    m.m[5] = divf32(2 * n, t - b);
    m.m[8] = divf32(r + l, r - l);
    m.m[9] = divf32(t + b, t - b);
    m.m[10] = -divf32(f + n, f - n);
    m.m[11] = -4096;
    m.m[14] = -divf32(2 * mulf32(f, n), f - n);
    apply(&m);
}
void gluPerspectivef32(int fovy, int aspect, int n, int f)
{
    int y = mulf32(n, tanLerp((int16_t)(fovy >> 1)));
    glFrustumf32(mulf32(-y, aspect), mulf32(y, aspect), -y, y, n, f);
}

/* ---------------------------------------------------------------- state */
static uint32_t control;
static int view[4] = { 0, 0, 255, 191 };
int  glInit(void)
{
    ident(&proj); ident(&pos); ident(&texm);
    pos_sp = proj_sp = 0;
    clip_stale = 1;
    GFX_CONTROL = 0;
    glClearColor(0, 0, 0, 31);
    glClearPolyID(0);
    glClearDepth(GL_MAX_DEPTH);
    GFX_POLY_FORMAT = 0;
    GFX_COLOR = 0x7FFF;
    return 1;
}
void glEnable(int b) { GFX_CONTROL |= (uint16_t)b; }
void glDisable(int b) { GFX_CONTROL &= (uint16_t)~b; }
void glViewport(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { view[0] = a; view[1] = b; view[2] = c; view[3] = d; }
void glClearColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    GFX_CLEAR_COLOR = (GFX_CLEAR_COLOR & 0xFFE08000u) | RGB15(r & 31, g & 31, b & 31) | (uint32_t)(a & 31) << 16;
}
void glClearPolyID(uint8_t id) { GFX_CLEAR_COLOR = (GFX_CLEAR_COLOR & 0xC0FFFFFFu) | (uint32_t)(id & 63) << 24; }
void glClearDepth(fixed12d3 d) { GFX_CLEAR_DEPTH = d; }
void glFogShift(int s) { GFX_CONTROL = (uint16_t)((GFX_CONTROL & 0xF0FF) | s << 8); }
void glFogOffset(int o) { GFX_FOG_OFFSET = (uint32_t)o; }
void glFogDensity(int i, int d) { if (i >= 0 && i < 32) GFX_FOG_TABLE[i] = (uint8_t)d; }
void glFogColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a) { GFX_FOG_COLOR = RGB15(r, g, b) | (uint32_t)a << 16; }
void glPolyFmt(uint32_t f) { GFX_POLY_FORMAT = f; cost(1, 0); }

/* ---------------------------------------------------------------- polygons: culled, clipped, kept in the hardware's lists */
typedef struct { int32_t c[4]; int32_t s, t; uint8_t r, g, b; } Vtx;      /* clip space x y z w; texels in 12.4 */
typedef struct { int16_t x, y; double iw, z; double s, t, r, g, b; } Pt;  /* on screen; s..b already over w */
typedef struct { int first, n, ymin, ymax, order; uint32_t fmt; int tex; } Poly;
#define CLIP_MAX 12
#define PT_MAX (SX_VERT_MAX * 2)          /* a strip's shared corners are kept twice here */
static Pt  pts[PT_MAX];
static Poly polys[SX_POLY_MAX];
static int npt, npoly, nvert, nsent, nlost;
static int flushed_sort, pending;
static uint32_t pending_mode;
static struct { Pt *pt; Poly *poly; int n; } last;
static Pt last_pt[PT_MAX];
static Poly last_poly[SX_POLY_MAX];

static int prim, nprim, strip_joined;         /* the current glBegin; strip_joined: the last polygon was kept, unclipped */
static Vtx in[4];
static uint32_t fmt_now;
static int tex_now;
static int32_t tc_s, tc_t;

void sx_gx_reset(void)
{
    int i;
    for (i = 0; i < TEX_MAX; i++) tex[i].at = -1;
    last.pt = last_pt; last.poly = last_poly; last.n = 0;
    glInit();
}
static double det3(const Vtx *a, const Vtx *b, const Vtx *c)
{
    double ax = a->c[0], ay = a->c[1], aw = a->c[3], bx = b->c[0], by = b->c[1], bw = b->c[3], cx = c->c[0], cy = c->c[1], cw = c->c[3];
    return ax * (by * cw - bw * cy) - ay * (bx * cw - bw * cx) + aw * (bx * cy - by * cx);
}
static Vtx mix_v(const Vtx *a, const Vtx *b, int64_t num, int64_t den)     /* num / den of the way from a to b */
{
    Vtx v;
    int i;
    for (i = 0; i < 4; i++) v.c[i] = a->c[i] + (int32_t)((b->c[i] - (int64_t)a->c[i]) * num / den);
    v.s = a->s + (int32_t)((b->s - (int64_t)a->s) * num / den);
    v.t = a->t + (int32_t)((b->t - (int64_t)a->t) * num / den);
    v.r = (uint8_t)(a->r + (b->r - a->r) * num / den);
    v.g = (uint8_t)(a->g + (b->g - a->g) * num / den);
    v.b = (uint8_t)(a->b + (b->b - a->b) * num / den);
    return v;
}
static int clip_side(Vtx *v, int n, int ax, int sgn)     /* keeps w - sgn * v[ax] >= 0 */
{
    Vtx o[CLIP_MAX];
    int i, m = 0;
    for (i = 0; i < n; i++) {
        const Vtx *a = &v[i], *b = &v[(i + 1) % n];
        int64_t da = (int64_t)a->c[3] - (int64_t)sgn * a->c[ax], db = (int64_t)b->c[3] - (int64_t)sgn * b->c[ax];
        if (da >= 0 && m < CLIP_MAX) o[m++] = *a;
        if ((da >= 0) != (db >= 0) && m < CLIP_MAX) {
            o[m] = mix_v(a, b, da, da - db);
            o[m].c[ax] = sgn * o[m].c[3];               /* exactly on the plane */
            m++;
        }
    }
    memcpy(v, o, (size_t)m * sizeof(Vtx));
    return m;
}
static void polygon(const Vtx *src, int n, int strip)
{
    Vtx v[CLIP_MAX];
    Poly *p;
    double d;
    int i, ax, k = n, out = 0, clipped, cost;
    nsent++;
    strip_joined = strip ? strip_joined : 0;
    d = det3(&src[0], &src[1], &src[2]);
    if (n == 4) d += det3(&src[0], &src[2], &src[3]);
    if ((d > 0 && !(fmt_now & 0x80)) || (d < 0 && !(fmt_now & 0x40))) { strip_joined = 0; return; }
    memcpy(v, src, (size_t)n * sizeof(Vtx));
    for (i = 0; i < n; i++) {
        if (v[i].c[2] > v[i].c[3] && !(fmt_now & POLY_RENDER_FAR_POLYS)) { strip_joined = 0; return; }
        for (ax = 0; ax < 3; ax++) out |= v[i].c[ax] > v[i].c[3] || v[i].c[ax] < -v[i].c[3];
    }
    if (out) for (ax = 2; ax >= 0 && k >= 3; ax--) { k = clip_side(v, k, ax, 1); if (k >= 3) k = clip_side(v, k, ax, -1); }
    if (k < 3) { strip_joined = 0; return; }
    clipped = out;
    cost = strip_joined && !clipped ? n - 2 : k;         /* a strip's polygon shares two corners with the one before */
    if (npoly >= SX_POLY_MAX || nvert + cost > SX_VERT_MAX || npt + k > PT_MAX) { nlost++; strip_joined = 0; return; }
    p = &polys[npoly];
    p->first = npt;
    p->n = k;
    p->fmt = fmt_now;
    p->tex = (GFX_CONTROL & GL_TEXTURE_2D) ? tex_now : 0;
    if (p->tex && tex[p->tex].at < 0) p->tex = 0;
    p->order = npoly;
    p->ymin = 999; p->ymax = -999;
    for (i = 0; i < k; i++) {
        Pt *q = &pts[npt + i];
        int64_t w = v[i].c[3] > 0 ? v[i].c[3] : 1;
        int vw = view[2] - view[0] + 1, vh = view[3] - view[1] + 1;
        q->x = (int16_t)(((int64_t)v[i].c[0] + w) * vw / (2 * w) + view[0]);
        q->y = (int16_t)((w - v[i].c[1]) * vh / (2 * w) + 191 - view[3]);
        q->iw = 1.0 / (double)w;
        q->z = (double)(((v[i].c[2] * (int64_t)0x4000 / w) + 0x3FFF) * 0x200);
        q->s = v[i].s * q->iw; q->t = v[i].t * q->iw;
        q->r = v[i].r * q->iw; q->g = v[i].g * q->iw; q->b = v[i].b * q->iw;
        if (q->y < p->ymin) p->ymin = q->y;
        if (q->y > p->ymax) p->ymax = q->y;
    }
    npt += k;
    nvert += cost;
    npoly++;
    strip_joined = strip && !clipped;
}
/* What the game sends is only written down here, and worked through at glFlush, so the time the game's own code takes
 * (SxStats.code_ns) is not mixed up with the stand-in's. */
typedef struct { int16_t x, y, z; uint16_t col; int32_t s, t; int clip, tex; uint32_t fmt; uint8_t prim, begin; } Raw;
static Raw *raw;
static Mat *clips;
static int nraw, raw_max, nclip, clip_max, begin_now, prim_now;
void glBegin(int type) { prim_now = type; begin_now = 1; cost(2, 0); }
void glEnd(void) {}
void glColor3b(uint8_t r, uint8_t g, uint8_t b) { GFX_COLOR = RGB15(r >> 3, g >> 3, b >> 3); }
void glColor(rgb c) { GFX_COLOR = c; }
void glTexCoord2t16(t16 u, t16 v) { tc_s = u; tc_t = v; }
void glCallList(const void *list)
{
    const uint32_t *w = (const uint32_t *)list;
    uint32_t n = *w++, i = 0;
    static const int8_t ARGS[256] = { [FIFO_COLOR] = 1, [FIFO_TEX_COORD] = 1, [FIFO_VERTEX16] = 2, [FIFO_BEGIN] = 1 };
    while (i < n) {
        uint32_t head = w[i++];
        int k;
        for (k = 0; k < 4; k++) {
            int id = (int)(head >> (k * 8) & 255);
            uint32_t a = i < n ? w[i] : 0, b = i + 1 < n ? w[i + 1] : 0;
            i += (uint32_t)ARGS[id];
            switch (id) {
            case FIFO_COLOR: glColor((rgb)a); break;
            case FIFO_TEX_COORD: glTexCoord2t16((t16)(a & 0xFFFF), (t16)(a >> 16)); break;
            case FIFO_VERTEX16: glVertex3v16((v16)(a & 0xFFFF), (v16)(a >> 16), (v16)(b & 0xFFFF)); break;
            case FIFO_BEGIN: glBegin((int)a); break;
            default: break;
            }
        }
    }
}
void glVertex3v16(v16 x, v16 y, v16 z)
{
    static uint32_t fmt_begin;
    Raw *r;
    if (nraw == raw_max) {
        Raw *q = (Raw *)realloc(raw, (size_t)(raw_max + 16384) * sizeof(Raw));
        if (!q) return;
        raw = q;
        raw_max += 16384;
    }
    if (clip_stale || !nclip) {
        if (nclip == clip_max) {
            Mat *q = (Mat *)realloc(clips, (size_t)(clip_max + 1024) * sizeof(Mat));
            if (!q) return;
            clips = q;
            clip_max += 1024;
        }
        mul(&clips[nclip++], &pos, &proj);
        clip_stale = 0;
    }
    if (begin_now) fmt_begin = GFX_POLY_FORMAT;     /* a new polygon format counts from the next glBegin */
    r = &raw[nraw++];
    r->x = x; r->y = y; r->z = z;
    r->col = (uint16_t)GFX_COLOR;
    r->s = tc_s; r->t = tc_t;
    if (active && (tex[active].param & (3 << 30)) == TEXGEN_TEXCOORD) {
        r->s = (int32_t)(((int64_t)tc_s * texm.m[0] + (int64_t)tc_t * texm.m[4] + texm.m[8] + texm.m[12]) >> 12);
        r->t = (int32_t)(((int64_t)tc_s * texm.m[1] + (int64_t)tc_t * texm.m[5] + texm.m[9] + texm.m[13]) >> 12);
    }
    r->clip = nclip - 1;
    r->tex = active;
    r->fmt = fmt_begin;
    r->prim = (uint8_t)prim_now;
    r->begin = (uint8_t)begin_now;
    begin_now = 0;
    cycles += 9 + 1 + (active ? 1 : 0);             /* the vertex, its colour, its texture corner */
}
static void vertex(const Raw *q)
{
    const Mat *m = &clips[q->clip];
    uint32_t c = q->col;
    Vtx *v;
    int i;
    if (q->begin) { prim = q->prim; nprim = 0; strip_joined = 0; fmt_now = q->fmt; }
    tex_now = q->tex;
    v = &in[nprim < 4 ? nprim : 3];
    for (i = 0; i < 4; i++)
        v->c[i] = (int32_t)(((int64_t)q->x * m->m[i] + (int64_t)q->y * m->m[4 + i] + (int64_t)q->z * m->m[8 + i]
                             + ((int64_t)m->m[12 + i] << 12)) >> 12);
    v->s = q->s; v->t = q->t;
    v->r = c & 31; v->g = c >> 5 & 31; v->b = c >> 10 & 31;
    nprim++;
    if (prim == GL_TRIANGLES && nprim == 3) { polygon(in, 3, 0); nprim = 0; }
    else if (prim == GL_QUADS && nprim == 4) { polygon(in, 4, 0); nprim = 0; }
    else if (prim == GL_TRIANGLE_STRIP && nprim >= 3) {
        /* every other triangle turns the other way round, so its first two corners swap */
        static int odd;
        Vtx t[3];
        if (nprim == 3) odd = 0;
        t[0] = in[odd]; t[1] = in[!odd]; t[2] = in[2];
        polygon(t, 3, 1);
        odd = !odd;
        in[0] = in[1]; in[1] = in[2];
        nprim = 2;
    } else if (prim == GL_QUAD_STRIP && nprim == 4) {
        Vtx t[4];
        t[0] = in[0]; t[1] = in[1]; t[2] = in[3]; t[3] = in[2];
        polygon(t, 4, 1);
        in[0] = in[2]; in[1] = in[3];
        nprim = 2;
    }
}

/* hands the lists over to the drawer and starts new ones, as the hardware swaps its two sets of lists */
void glFlush(uint32_t mode)
{
    pending = 1;
    pending_mode = mode;
}
/* at the vblank: the frame's polygons, worked out and handed to the drawer */
static void work_through(void)
{
    uint32_t mode = pending_mode;
    int i;
    for (i = 0; i < nraw; i++) vertex(&raw[i]);
    sx_stats.gx_cycles = cycles + 392;
    cycles = 0;
    nraw = nclip = 0;
    clip_stale = 1;
    pending = 0;
    memcpy(last_pt, pts, (size_t)npt * sizeof(Pt));
    memcpy(last_poly, polys, (size_t)npoly * sizeof(Poly));
    last.n = npoly;
    flushed_sort = !(mode & GL_TRANS_MANUALSORT);
    if (mode & GL_WBUFFERING) sx_unsupported("w-buffering (drawn with the z-buffer)");
    sx_stats.polys = npoly;
    sx_stats.verts = nvert;
    sx_stats.sent = nsent;
    sx_stats.lost = nlost;
    npt = npoly = nvert = nsent = nlost = 0;
    nprim = 0;
}

/* ---------------------------------------------------------------- the drawer */
static uint32_t drawn;
typedef struct { uint8_t r, g, b, a, id, fog, trans; } Px;       /* colours 0..63 */
static Px  fb[SX_H][SX_W];
static int32_t zb[SX_H][SX_W];

static int up6(int c) { return c ? c * 2 + 1 : 0; }
static int wrap_at(int v, int n, int param, int rep, int flip)
{
    if (!(param & rep)) return v < 0 ? 0 : v >= n ? n - 1 : v;
    if ((param & flip) && (v & n)) return n - 1 - (v & (n - 1));
    return v & (n - 1);
}
static void pixel(const Poly *p, const Tex *t, int x, int y, double iw, const double *a, int32_t z)
{
    Px *d = &fb[y][x];
    int pa = p->fmt >> 16 & 31, id = p->fmt >> 24 & 63, al = pa ? pa : 31, k;
    int c[3];
    drawn++;
    if (p->fmt & POLY_DEPTH_TEST_EQUAL ? z > zb[y][x] + 0x200 || z < zb[y][x] - 0x200 : z >= zb[y][x]) return;
    for (k = 0; k < 3; k++) {
        c[k] = (int)(a[2 + k] / iw + 0.5);
        c[k] = up6(c[k] < 0 ? 0 : c[k] > 31 ? 31 : c[k]);
    }
    if (t) {
        int s = (int)(a[0] / iw * 0.0625 + 4096) - 4096, v = (int)(a[1] / iw * 0.0625 + 4096) - 4096, i, ta;
        uint16_t px;
        s = wrap_at(s, t->w, t->param, GL_TEXTURE_WRAP_S, GL_TEXTURE_FLIP_S);
        v = wrap_at(v, t->h, t->param, GL_TEXTURE_WRAP_T, GL_TEXTURE_FLIP_T);
        i = v * t->w + s;
        ta = t->al[i];
        if (!ta) return;
        px = t->px[i];
        if (p->fmt & POLY_DECAL) {
            for (k = 0; k < 3; k++) c[k] = (up6(px >> (5 * k) & 31) * ta + c[k] * (31 - ta)) / 32;
        } else {
            for (k = 0; k < 3; k++) c[k] = ((up6(px >> (5 * k) & 31) + 1) * (c[k] + 1) - 1) / 64;
            al = ((ta + 1) * (al + 1) - 1) / 32;
        }
    }
    if ((control & GL_ALPHA_TEST) ? al <= (GFX_ALPHA_TEST & 31) : !al) return;
    if (al < 31) {
        if (d->trans && d->id == id) return;            /* see-through never blends over its own number */
        if ((control & GL_BLEND) && d->a) {
            c[0] = (c[0] * (al + 1) + d->r * (31 - al)) / 32;
            c[1] = (c[1] * (al + 1) + d->g * (31 - al)) / 32;
            c[2] = (c[2] * (al + 1) + d->b * (31 - al)) / 32;
            if (d->a > al) al = d->a;
        }
        d->trans = 1;
        d->fog = d->fog && (p->fmt & POLY_FOG);
        if (p->fmt & POLY_TRANS_SET_DEPTH) zb[y][x] = z;
    } else {
        d->trans = 0;
        d->fog = !!(p->fmt & POLY_FOG);
        zb[y][x] = z;
    }
    d->id = (uint8_t)id;
    d->r = (uint8_t)c[0]; d->g = (uint8_t)c[1]; d->b = (uint8_t)c[2]; d->a = (uint8_t)al;
}
typedef struct { double x, z, iw, a[5]; } Side;
static int side_at(const Pt *q, int n, double yc, Side *l, Side *r)     /* where the row's middle meets the edges */
{
    int i, got = 0;
    for (i = 0; i < n; i++) {
        const Pt *a = &q[i], *b = &q[(i + 1) % n];
        double f;
        Side s;
        if (a->y == b->y || (yc < a->y) == (yc < b->y)) continue;
        f = (yc - a->y) / (b->y - a->y);
        s.x = a->x + (b->x - a->x) * f;
        s.z = a->z + (b->z - a->z) * f;
        s.iw = a->iw + (b->iw - a->iw) * f;
        s.a[0] = a->s + (b->s - a->s) * f; s.a[1] = a->t + (b->t - a->t) * f;
        s.a[2] = a->r + (b->r - a->r) * f; s.a[3] = a->g + (b->g - a->g) * f; s.a[4] = a->b + (b->b - a->b) * f;
        if (!got++) *l = *r = s;
        else if (s.x < l->x) *l = s;
        else if (s.x >= r->x) *r = s;
    }
    return got >= 2;
}
static void flat_side(const Pt *q, int n, Side *l, Side *r)              /* a polygon no taller than a line */
{
    int i;
    for (i = 0; i < n; i++) {
        Side s;
        s.x = q[i].x; s.z = q[i].z; s.iw = q[i].iw;
        s.a[0] = q[i].s; s.a[1] = q[i].t; s.a[2] = q[i].r; s.a[3] = q[i].g; s.a[4] = q[i].b;
        if (!i) *l = *r = s;
        else if (s.x < l->x) *l = s;
        else if (s.x > r->x) *r = s;
    }
}
static void draw_poly(const Poly *p)
{
    const Pt *q = &last.pt[p->first];
    const Tex *t = p->tex && tex[p->tex].at >= 0 ? &tex[p->tex] : NULL;
    int y, x, x0, x1, k, y1 = p->ymax > p->ymin ? p->ymax : p->ymin + 1, wire = !(p->fmt >> 16 & 31);
    if (t && t->stale) decode(&tex[p->tex]);
    for (y = p->ymin; y < y1; y++) {
        Side l, r;
        double span, zz, iw, a[5];
        if (y < 0 || y >= SX_H) continue;
        memset(&l, 0, sizeof(l));
        r = l;
        if (p->ymax == p->ymin) flat_side(q, p->n, &l, &r);
        else if (!side_at(q, p->n, y + 0.5, &l, &r)) continue;
        x0 = (int)(l.x + 0.5);
        x1 = (int)(r.x + 0.5);
        if (x1 <= x0) x1 = x0 + 1;                      /* never thinner than a pixel, as on the hardware */
        span = r.x - l.x;
        for (x = x0 < 0 ? 0 : x0; x < x1 && x < SX_W; x++) {
            double f = span > 0 ? (x + 0.5 - l.x) / span : 0;
            if (wire && x > x0 && x < x1 - 1 && y > p->ymin && y < y1 - 1) continue;
            f = f < 0 ? 0 : f > 1 ? 1 : f;
            zz = l.z + (r.z - l.z) * f;
            iw = l.iw + (r.iw - l.iw) * f;
            for (k = 0; k < 5; k++) a[k] = l.a[k] + (r.a[k] - l.a[k]) * f;
            pixel(p, t, x, y, iw, a, (int32_t)zz);
        }
    }
}
static int see_through(const Poly *p)
{
    int f = p->tex ? tex[p->tex].fmt : 0, a = p->fmt >> 16 & 31;
    return (a && a < 31) || f == GL_RGB32_A3 || f == GL_RGB8_A5;
}
static int by_y(const void *a, const void *b)
{
    const Poly *p = *(const Poly *const *)a, *q = *(const Poly *const *)b;
    if (p->ymax != q->ymax) return p->ymax < q->ymax ? -1 : 1;
    if (p->ymin != q->ymin) return p->ymin < q->ymin ? -1 : 1;
    return p->order - q->order;
}
static void fog(void)
{
    int shift = control >> 8 & 15, off = (int)(GFX_FOG_OFFSET & 0x7FFF), step = 0x400 >> shift, x, y, k;
    int fc[3], den[34];
    uint32_t col = GFX_FOG_COLOR;
    if (step < 1) step = 1;
    for (k = 0; k < 3; k++) fc[k] = up6(col >> (5 * k) & 31);
    for (k = 0; k < 32; k++) den[k + 1] = GFX_FOG_TABLE[k] & 127;
    den[0] = den[1]; den[33] = den[32];
    for (y = 0; y < SX_H; y++) for (x = 0; x < SX_W; x++) {
        Px *d = &fb[y][x];
        int z = (zb[y][x] >> 9) - off, i, v;
        if (!d->fog) continue;
        if (z < 0) z = 0;
        i = z / step;
        v = i >= 32 ? den[33] : den[i] + (den[i + 1] - den[i]) * (z % step) / step;
        if (v == 127) v = 128;
        if (!(control & GL_FOG_ONLY_ALPHA)) {
            d->r = (uint8_t)((fc[0] * v + d->r * (128 - v)) / 128);
            d->g = (uint8_t)((fc[1] * v + d->g * (128 - v)) / 128);
            d->b = (uint8_t)((fc[2] * v + d->b * (128 - v)) / 128);
        }
        d->a = (uint8_t)(((int)(col >> 16 & 31) * v + d->a * (128 - v)) / 128);
    }
}
void sx_gx_draw(uint16_t *out)
{
    static const Poly *order[SX_POLY_MAX];
    uint32_t cc = GFX_CLEAR_COLOR;
    int32_t cz = (GFX_CLEAR_DEPTH & 0x7FFF) * 0x200 + 0x1FF;
    Px c;
    int i, n = 0, solid;
    if (pending) work_through();
    drawn = 0;
    control = GFX_CONTROL;
    c.r = (uint8_t)up6(cc & 31); c.g = (uint8_t)up6(cc >> 5 & 31); c.b = (uint8_t)up6(cc >> 10 & 31);
    c.a = cc >> 16 & 31; c.id = cc >> 24 & 63; c.fog = cc >> 15 & 1; c.trans = 0;
    for (i = 0; i < SX_W * SX_H; i++) { fb[i / SX_W][i % SX_W] = c; zb[i / SX_W][i % SX_W] = cz; }
    for (i = 0; i < last.n; i++) if (!see_through(&last.poly[i])) order[n++] = &last.poly[i];
    solid = n;
    for (i = 0; i < last.n; i++) if (see_through(&last.poly[i])) order[n++] = &last.poly[i];
    qsort(order, (size_t)solid, sizeof(*order), by_y);
    if (flushed_sort) qsort(order + solid, (size_t)(n - solid), sizeof(*order), by_y);
    for (i = 0; i < n; i++) draw_poly(order[i]);
    sx_stats.drawn = drawn;
    if (control & GL_FOG) fog();
    for (i = 0; i < SX_W * SX_H; i++) {
        const Px *d = &fb[i / SX_W][i % SX_W];
        out[i] = (uint16_t)(d->a ? 0x8000 | d->r >> 1 | (d->g >> 1) << 5 | (d->b >> 1) << 10 : 0);
    }
}
