/* The stand-in PC: ow-core's Windows layer (plat/ow_win.h) for a game's own PC front end, unchanged, inside the app. Its window is a
 * picture (sx_gl.c draws it), the buttons and the mouse come from the app, and its clock moves a frame at a time, so it does the
 * same on every PC. SPDX-License-Identifier: MIT */
#include "plat/ow_win.h"
#include "sx_int.h"
#include "sx_gl.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show);
SxStats sx_stats;
static uint16_t wide[SX_WIDE_W * SX_WIDE_H];
static OwWin *win;
static SxInput now, was;
static uint32_t seed_is;
static int64_t clock_us, frame_us;

int sx_game_main(int argc, char **argv);
int sx_game_main(int argc, char **argv) { (void)argc; (void)argv; return WinMain(NULL, NULL, NULL, 1); }
void sx_unsupported(const char *what) { if (!sx_stats.unsupported) sx_stats.unsupported = what; }

/* a PC has all the memory it needs, so nothing is counted */
void *sx_malloc(size_t n) { return malloc(n); }
void *sx_calloc(size_t n, size_t m) { return calloc(n, m); }
void *sx_realloc(void *p, size_t n) { return realloc(p, n); }
void sx_free(void *p) { free(p); }
int sx_printf(const char *fmt, ...) { (void)fmt; return 0; }

/* each look at the clock counts as a tenth of a millisecond of work */
BOOL QueryPerformanceCounter(LARGE_INTEGER *t) { t->QuadPart = clock_us += 100; return 1; }

int ow_win_open(OwWin *w, HINSTANCE inst, const char *title, int width, int height, int drops)
{
    (void)inst; (void)width; (void)height; (void)drops;
    memset(w, 0, sizeof(*w));
    w->title = title;
    w->w = SX_WIDE_W; w->h = SX_WIDE_H;
    w->running = w->focused = 1;
    w->qpc_freq = 1000000;
    win = w;
    return 1;
}
void ow_win_show(OwWin *w, int show) { (void)w; (void)show; }
void ow_win_alert(OwWin *w, const char *msg)
{
    static char keep[96];
    (void)w;
    strncpy(keep, msg, sizeof(keep) - 1);
    sx_stats.fatal = keep;
}
int ow_win_pump(OwWin *w)                     /* the app's buttons as the keys that do the same in a PC game's menus, and the mouse */
{
    static const struct { uint32_t bit; int vk; } KEY[] = { { SX_UP, VK_UP }, { SX_DOWN, VK_DOWN }, { SX_LEFT, VK_LEFT }, { SX_RIGHT, VK_RIGHT },
        { SX_A, VK_RETURN }, { SX_B, VK_BACK }, { SX_START, VK_ESCAPE }, { SX_SELECT, 'E' } };
    unsigned i;
    int down = !!(now.keys & SX_TOUCH);
    for (i = 0; i < sizeof(KEY) / sizeof(KEY[0]); i++) {
        w->held[KEY[i].vk] = !!(now.keys & KEY[i].bit);
        w->pressed[KEY[i].vk] = (now.keys & ~was.keys & KEY[i].bit) != 0;
    }
    w->mouse_moved = now.touch_x != w->mouse_x || now.touch_y != w->mouse_y;
    w->mouse_x = now.touch_x; w->mouse_y = now.touch_y;
    w->mouse_click = down && !(was.keys & SX_TOUCH);
    w->mouse_down = down;
    w->held[VK_LBUTTON] = (uint8_t)down;
    was = now;
    return w->running;
}
int ow_win_elapsed(OwWin *w, int min_ms)      /* a frame of the DSi's length each time, so both sides keep step */
{
    int ms;
    (void)min_ms;
    frame_us += 16715;
    ms = (int)((frame_us - w->qpc_last) / 1000);
    w->qpc_last += ms * 1000;
    return ms;
}
void ow_win_look(OwWin *w, int want, int *dx, int *dy) { w->captured = want; *dx = *dy = 0; }
void ow_win_end_frame(OwWin *w) { memset(w->pressed, 0, sizeof(w->pressed)); w->wheel = 0; w->typed = 0; w->mouse_click = w->mouse_moved = w->look_lost = 0; w->dropped[0] = 0; }
void ow_win_swap(OwWin *w) { (void)w; sx_gl_take(wide); sx_stats.frames++; sx_yield(); }
void ow_win_fullscreen_toggle(OwWin *w) { (void)w; }
void ow_win_exe_dir(char *out, int n) { strncpy(out, sx_card, (size_t)n - 1); out[n - 1] = 0; }
unsigned ow_win_entropy(void) { return (seed_is + sx_stats.frames) * 2654435761u; }

int  sx_plat_start(uint32_t seed, void *io) { (void)io; seed_is = seed ? seed : 1; return sx_gl_start(SX_WIDE_W, SX_WIDE_H); }
void sx_plat_in(const SxInput *in) { now = *in; sx_gl_blind((in->keys & SX_UNSEEN) != 0); }
void sx_plat_out(void) {}
void sx_plat_stop(void) { sx_gl_stop(); }
void sx_plat_game(SxGame *g) { g->wide = wide; }
