/* Studio-X's stand-in for libnds: the names a game's DSi front end uses, with a PC behind them. Names and numbers
 * follow libnds and GBATEK so the game's code compiles unchanged; the code behind them is our own (sx_ds.c, sx_gx.c).
 * Registers are read and written at their real addresses, which the app sets aside. Only what X-line games use is
 * here: add to it when a game needs more. SPDX-License-Identifier: MIT */
#ifndef SX_NDS_H
#define SX_NDS_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef volatile u8 vu8; typedef volatile u16 vu16; typedef volatile u32 vu32;
typedef volatile s16 vs16; typedef volatile s32 vs32;
typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32;
typedef int8_t int8; typedef int16_t int16; typedef int32_t int32;
typedef unsigned char byte;
#define BIT(n) (1u << (n))
#define ARM_CODE
#define ITCM_CODE
#define DTCM_DATA
#define DTCM_BSS

/* ---- system */
bool isDSiMode(void);
void defaultExceptionHandler(void);
bool setCpuClock(bool fast);
void cpuStartTiming(int timer);
uint32_t cpuGetTiming(void);
enum { IRQ_VBLANK = 1, IRQ_HBLANK = 2, IRQ_TIMER0 = 8 };
void irqSet(uint32_t irq, void (*fn)(void));
void irqEnable(uint32_t irq);
void swiWaitForVBlank(void);
void lcdMainOnTop(void);
void lcdMainOnBottom(void);
void setBrightness(int which, int level);
void DC_FlushRange(const void *p, uint32_t n);
void DC_FlushAll(void);
void dmaCopy(const void *src, void *dst, uint32_t n);
void dmaCopyHalfWords(uint8_t ch, const void *src, void *dst, uint32_t n);
void dmaCopyWords(uint8_t ch, const void *src, void *dst, uint32_t n);
void dmaFillHalfWords(uint16_t v, void *dst, uint32_t n);
void dmaFillWords(uint32_t v, void *dst, uint32_t n);
#define TIMER_DATA(n) (*(vu16 *)(uintptr_t)(0x04000100 + ((n) << 2)))
#define TIMER_CR(n)   (*(vu16 *)(uintptr_t)(0x04000102 + ((n) << 2)))
#define TIMER_ENABLE  (1 << 7)
#define TIMER_CASCADE (1 << 2)
enum { TIMER_DIV_1 = 0, TIMER_DIV_64 = 1, TIMER_DIV_256 = 2, TIMER_DIV_1024 = 3 };

/* ---- buttons and stylus */
enum { KEY_A = 1 << 0, KEY_B = 1 << 1, KEY_SELECT = 1 << 2, KEY_START = 1 << 3, KEY_RIGHT = 1 << 4, KEY_LEFT = 1 << 5,
       KEY_UP = 1 << 6, KEY_DOWN = 1 << 7, KEY_R = 1 << 8, KEY_L = 1 << 9, KEY_X = 1 << 10, KEY_Y = 1 << 11,
       KEY_TOUCH = 1 << 12, KEY_LID = 1 << 13 };
typedef struct { uint16_t rawx, rawy, px, py, z1, z2; } touchPosition;
void scanKeys(void);
uint32_t keysHeld(void);
uint32_t keysDown(void);
uint32_t keysUp(void);
void touchRead(touchPosition *t);

/* ---- screens and video memory */
#define RGB15(r, g, b) ((uint16_t)((r) | ((g) << 5) | ((b) << 10)))
#define REG_BG0CNT (*(vu16 *)(uintptr_t)0x04000008)
#define BG_PRIORITY(n) (n)
/* layers 2 and 3 are turned and scaled by these: 256 is one pixel; X and Y place the screen's corner, in 256ths */
#define SX_BGR16(at) (*(vs16 *)(uintptr_t)(0x04000000 + (at)))
#define SX_BGR32(at) (*(vs32 *)(uintptr_t)(0x04000000 + (at)))
#define REG_BG2PA SX_BGR16(0x20)
#define REG_BG2PB SX_BGR16(0x22)
#define REG_BG2PC SX_BGR16(0x24)
#define REG_BG2PD SX_BGR16(0x26)
#define REG_BG2X  SX_BGR32(0x28)
#define REG_BG2Y  SX_BGR32(0x2C)
#define REG_BG3PA SX_BGR16(0x30)
#define REG_BG3PB SX_BGR16(0x32)
#define REG_BG3PC SX_BGR16(0x34)
#define REG_BG3PD SX_BGR16(0x36)
#define REG_BG3X  SX_BGR32(0x38)
#define REG_BG3Y  SX_BGR32(0x3C)
#define REG_BG2PA_SUB SX_BGR16(0x1020)
#define REG_BG2PB_SUB SX_BGR16(0x1022)
#define REG_BG2PC_SUB SX_BGR16(0x1024)
#define REG_BG2PD_SUB SX_BGR16(0x1026)
#define REG_BG2X_SUB  SX_BGR32(0x1028)
#define REG_BG2Y_SUB  SX_BGR32(0x102C)
#define REG_BG3PA_SUB SX_BGR16(0x1030)
#define REG_BG3PB_SUB SX_BGR16(0x1032)
#define REG_BG3PC_SUB SX_BGR16(0x1034)
#define REG_BG3PD_SUB SX_BGR16(0x1036)
#define REG_BG3X_SUB  SX_BGR32(0x1038)
#define REG_BG3Y_SUB  SX_BGR32(0x103C)
extern uint16_t sx_bg_palette[2][256];        /* the main and the sub engine's; colour 0 fills what no layer covers */
#define BG_PALETTE     sx_bg_palette[0]
#define BG_PALETTE_SUB sx_bg_palette[1]
enum { MODE_0_2D = 0x10000, MODE_5_2D = 0x10005, MODE_0_3D = 0x10108, MODE_5_3D = 0x1010D };
void videoSetMode(uint32_t mode);
void videoSetModeSub(uint32_t mode);
void videoBgEnable(int layer);
void videoBgDisable(int layer);
void videoBgEnableSub(int layer);
void videoBgDisableSub(int layer);
#define VRAM_OFFSET(n) ((n) << 3)
enum { VRAM_A_LCD = 0, VRAM_B_LCD = 0, VRAM_C_LCD = 0, VRAM_D_LCD = 0, VRAM_E_LCD = 0, VRAM_F_LCD = 0, VRAM_G_LCD = 0,
       VRAM_A_MAIN_BG = 1, VRAM_A_MAIN_BG_0x06000000 = 1, VRAM_B_MAIN_BG = 1 | VRAM_OFFSET(1),
       VRAM_B_MAIN_BG_0x06000000 = 1, VRAM_C_MAIN_BG_0x06000000 = 1, VRAM_B_MAIN_BG_0x06020000 = 1 | VRAM_OFFSET(1), VRAM_A_MAIN_BG_0x06020000 = 1 | VRAM_OFFSET(1),
       VRAM_D_MAIN_BG_0x06040000 = 1 | VRAM_OFFSET(2), VRAM_E_MAIN_BG = 1, VRAM_C_SUB_BG = 4, VRAM_C_SUB_BG_0x06200000 = 4,
       VRAM_A_TEXTURE = 3, VRAM_A_TEXTURE_SLOT0 = 3, VRAM_A_TEXTURE_SLOT1 = 3 | VRAM_OFFSET(1),
       VRAM_B_TEXTURE = 3 | VRAM_OFFSET(1), VRAM_B_TEXTURE_SLOT0 = 3, VRAM_B_TEXTURE_SLOT1 = 3 | VRAM_OFFSET(1),
       VRAM_C_TEXTURE = 3 | VRAM_OFFSET(2), VRAM_C_TEXTURE_SLOT2 = 3 | VRAM_OFFSET(2),
       VRAM_D_TEXTURE = 3 | VRAM_OFFSET(3), VRAM_D_TEXTURE_SLOT1 = 3 | VRAM_OFFSET(1),
       VRAM_D_TEXTURE_SLOT2 = 3 | VRAM_OFFSET(2), VRAM_D_TEXTURE_SLOT3 = 3 | VRAM_OFFSET(3),
       VRAM_E_TEX_PALETTE = 3, VRAM_F_TEX_PALETTE = 3, VRAM_F_TEX_PALETTE_SLOT0 = 3,
       VRAM_F_TEX_PALETTE_SLOT4 = 3 | VRAM_OFFSET(2), VRAM_G_TEX_PALETTE = 3, VRAM_G_TEX_PALETTE_SLOT0 = 3,
       VRAM_G_TEX_PALETTE_SLOT1 = 3 | VRAM_OFFSET(1), VRAM_G_TEX_PALETTE_SLOT5 = 3 | VRAM_OFFSET(3) };
void sx_vram(int bank, int mode);
#define vramSetBankA(m) sx_vram(0, (m))
#define vramSetBankB(m) sx_vram(1, (m))
#define vramSetBankC(m) sx_vram(2, (m))
#define vramSetBankD(m) sx_vram(3, (m))
#define vramSetBankE(m) sx_vram(4, (m))
#define vramSetBankF(m) sx_vram(5, (m))
#define vramSetBankG(m) sx_vram(6, (m))
typedef enum { BgType_Text8bpp, BgType_Text4bpp, BgType_Rotation, BgType_ExRotation, BgType_Bmp8, BgType_Bmp16 } BgType;
typedef enum { BgSize_B8_128x128, BgSize_B8_256x256, BgSize_B8_512x256, BgSize_B8_512x512, BgSize_B16_128x128, BgSize_B16_256x256, BgSize_B16_512x256, BgSize_B16_512x512 } BgSize;
int  bgInit(int layer, BgType type, BgSize size, int map_base, int tile_base);
int  bgInitSub(int layer, BgType type, BgSize size, int map_base, int tile_base);
uint16_t *bgGetGfxPtr(int id);
void bgSetPriority(int id, unsigned priority);
void bgShow(int id);
void bgHide(int id);

/* the text console on the bottom screen: 32 x 24 letters. printf goes there (sx_heap.h) */
typedef struct { int id; } PrintConsole;
PrintConsole *consoleDemoInit(void);
void consoleClear(void);

/* ---- sound */
typedef enum { SoundFormat_16Bit = 1, SoundFormat_8Bit = 0, SoundFormat_PSG = 3, SoundFormat_ADPCM = 2 } SoundFormat;
void soundEnable(void);
void soundDisable(void);
int  soundPlaySample(const void *data, SoundFormat f, uint32_t bytes, uint16_t rate, uint8_t vol, uint8_t pan,
                     bool loop, uint16_t loop_words);
void soundKill(int id);
void soundSetVolume(int id, uint8_t vol);
void soundSetFreq(int id, uint16_t rate);

/* ---- numbers */
#define inttof32(n)   ((int32_t)((n) * (1 << 12)))
#define f32toint(n)   ((n) >> 12)
#define floattof32(n) ((int32_t)((n) * (1 << 12)))
#define floattov16(n) ((int16_t)((n) * (1 << 12)))
#define inttov16(n)   ((int16_t)((n) * (1 << 12)))
#define inttot16(n)   ((int16_t)((n) * (1 << 4)))
#define DEGREES_IN_CIRCLE (1 << 15)
#define degreesToAngle(d) ((d) * DEGREES_IN_CIRCLE / 360)
int16_t sinLerp(int16_t a);           /* 32768 = one turn; 4096 = 1 */
int16_t cosLerp(int16_t a);
int32_t tanLerp(int16_t a);
static inline int32_t mulf32(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 12); }
static inline int32_t divf32(int32_t a, int32_t b) { return b ? (int32_t)((int64_t)a * 4096 / b) : 0; }

/* ---- 3D: registers */
#define GFX_CONTROL      (*(vu16 *)(uintptr_t)0x04000060)
#define GFX_ALPHA_TEST   (*(vu16 *)(uintptr_t)0x04000340)
#define GFX_CLEAR_COLOR  (*(vu32 *)(uintptr_t)0x04000350)
#define GFX_CLEAR_DEPTH  (*(vu16 *)(uintptr_t)0x04000354)
#define GFX_FOG_COLOR    (*(vu32 *)(uintptr_t)0x04000358)
#define GFX_FOG_OFFSET   (*(vu32 *)(uintptr_t)0x0400035C)
#define GFX_FOG_TABLE    ((vu8 *)(uintptr_t)0x04000360)
#define GFX_COLOR        (*(vu32 *)(uintptr_t)0x04000480)
#define GFX_POLY_FORMAT  (*(vu32 *)(uintptr_t)0x040004A4)
#define GL_MAX_DEPTH 0x7FFF
typedef uint16_t rgb;
typedef int16_t v16, t16;
typedef uint16_t fixed12d3;
enum { GL_TRIANGLES = 0, GL_TRIANGLE = 0, GL_QUADS = 1, GL_QUAD = 1, GL_TRIANGLE_STRIP = 2, GL_QUAD_STRIP = 3 };
enum { GL_PROJECTION = 0, GL_POSITION = 1, GL_MODELVIEW = 2, GL_TEXTURE = 3 };
enum { GL_TEXTURE_2D = 1 << 0, GL_TOON_HIGHLIGHT = 1 << 1, GL_ALPHA_TEST = 1 << 2, GL_BLEND = 1 << 3,
       GL_ANTIALIAS = 1 << 4, GL_OUTLINE = 1 << 5, GL_FOG_ONLY_ALPHA = 1 << 6, GL_FOG = 1 << 7 };
#define POLY_ALPHA(n) ((uint32_t)(n) << 16)
#define POLY_ID(n)    ((uint32_t)(n) << 24)
enum { POLY_MODULATION = 0, POLY_DECAL = 1 << 4, POLY_CULL_FRONT = 1 << 6, POLY_CULL_BACK = 2 << 6, POLY_CULL_NONE = 3 << 6,
       POLY_TRANS_SET_DEPTH = 1 << 11, POLY_RENDER_FAR_POLYS = 1 << 12, POLY_RENDER_1DOT_POLYS = 1 << 13,
       POLY_DEPTH_TEST_EQUAL = 1 << 14, POLY_FOG = 1 << 15 };
enum { TEXTURE_SIZE_8, TEXTURE_SIZE_16, TEXTURE_SIZE_32, TEXTURE_SIZE_64, TEXTURE_SIZE_128, TEXTURE_SIZE_256,
       TEXTURE_SIZE_512, TEXTURE_SIZE_1024 };
#define GL_TEXTURE_WRAP_S (1 << 16)
#define GL_TEXTURE_WRAP_T (1 << 17)
#define GL_TEXTURE_FLIP_S (1 << 18)
#define GL_TEXTURE_FLIP_T (1 << 19)
#define GL_TEXTURE_COLOR0_TRANSPARENT (1 << 29)
#define TEXGEN_OFF 0
#define TEXGEN_TEXCOORD (1 << 30)
typedef enum { GL_NOTEXTURE, GL_RGB32_A3, GL_RGB4, GL_RGB16, GL_RGB256, GL_COMPRESSED, GL_RGB8_A5, GL_RGBA, GL_RGB } GL_TEXTURE_TYPE_ENUM;
enum { GL_TRANS_AUTOSORT = 0, GL_TRANS_MANUALSORT = 1, GL_ZBUFFERING = 0, GL_WBUFFERING = 2 };

/* ---- 3D: calls */
int  glInit(void);
void glEnable(int bits);
void glDisable(int bits);
void glFlush(uint32_t mode);
void glViewport(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2);
void glClearColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
void glClearPolyID(uint8_t id);
void glClearDepth(fixed12d3 d);
void glFogShift(int shift);
void glFogOffset(int offset);
void glFogDensity(int i, int density);
void glFogColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
void glPolyFmt(uint32_t f);
void glMatrixMode(int mode);
void glLoadIdentity(void);
void glPushMatrix(void);
void glPopMatrix(int n);
void glTranslatef32(int x, int y, int z);
void glScalef32(int x, int y, int z);
void glRotateXi(int a);
void glRotateYi(int a);
void glRotateZi(int a);
void glRotateX(float degrees);
void glRotateY(float degrees);
void glRotateZ(float degrees);
void glTranslatef(float x, float y, float z);
void glScalef(float x, float y, float z);
void gluPerspective(float fovy, float aspect, float n, float f);
void glFrustumf32(int l, int r, int b, int t, int n, int f);
void gluPerspectivef32(int fovy, int aspect, int n, int f);
void glBegin(int type);
void glEnd(void);
void glVertex3v16(v16 x, v16 y, v16 z);
void glColor3b(uint8_t r, uint8_t g, uint8_t b);
void glColor(rgb c);
void glTexCoord2t16(t16 u, t16 v);
int  glGenTextures(int n, int *names);
int  glDeleteTextures(int n, int *names);
void glResetTextures(void);
int  glBindTexture(int target, int name);
int  glTexImage2D(int target, int empty, GL_TEXTURE_TYPE_ENUM type, int sx, int sy, int empty2, int param, const void *px);
int  glColorTableEXT(int target, int empty, uint16_t n, int empty2, int empty3, const uint16_t *table);
int  glAssignColorTable(int target, int name);
void glTexParameter(int target, int param);
/* a packed list of geometry commands, sent as the DSi sends it by DMA: its length in words, then words of up to four command
 * ids, each followed by its arguments. The commands drawing needs are taken: begin, colour, texture place, a vertex */
#define FIFO_NOP       0x00
#define FIFO_COLOR     0x20
#define FIFO_TEX_COORD 0x22
#define FIFO_VERTEX16  0x23
#define FIFO_BEGIN     0x40
#define FIFO_END       0x41
void glCallList(const void *list);
#endif
