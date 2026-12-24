/* ow-core's Windows layer as a game's PC front end sees it (ow-core/plat/ow_win.h), kept by sx_pc.c: the window is a picture
 * inside Studio-X, and its keys and mouse come from the app. The names of windows.h, mmsystem.h and XInput that such a front
 * end uses are here too: no controller, no sound device, no monitor. SPDX-License-Identifier: MIT */
#ifndef OW_WIN_H
#define OW_WIN_H
#include <stdint.h>
#include <stddef.h>

typedef void *HWND, *HDC, *HINSTANCE, *HMODULE, *HWAVEOUT, *HANDLE;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
typedef short SHORT;
typedef int BOOL;
typedef char *LPSTR;
typedef union { int64_t QuadPart; } LARGE_INTEGER;
typedef void (*SxProc)(void);
#define WINAPI
#define TRUE 1
#define FALSE 0
#define ERROR_SUCCESS 0L
#define GWL_STYLE (-16)
#define WS_OVERLAPPEDWINDOW 0x00CF0000L
enum { VK_LBUTTON = 1, VK_RBUTTON, VK_CANCEL, VK_MBUTTON, VK_BACK = 8, VK_TAB, VK_RETURN = 13, VK_SHIFT = 16, VK_CONTROL, VK_MENU, VK_ESCAPE = 27,
       VK_SPACE = 32, VK_LEFT = 37, VK_UP, VK_RIGHT, VK_DOWN, VK_DELETE = 46, VK_OEM_PLUS = 187, VK_OEM_COMMA, VK_OEM_MINUS };
static inline HMODULE LoadLibraryA(const char *n) { (void)n; return NULL; }
static inline SxProc GetProcAddress(HMODULE m, const char *n) { (void)m; (void)n; return NULL; }
static inline BOOL FreeLibrary(HMODULE m) { (void)m; return 1; }
static inline DWORD GetLogicalDrives(void) { return 0; }
static inline long GetWindowLong(HWND w, int i) { (void)w; (void)i; return WS_OVERLAPPEDWINDOW; }
static inline SxProc wglGetProcAddress(const char *n) { (void)n; return NULL; }
static inline BOOL QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 1000000; return 1; }
BOOL QueryPerformanceCounter(LARGE_INTEGER *t);

typedef struct {
    HWND hwnd;
    HDC  hdc;
    const char *title;
    int  w, h;
    int  running, focused;
    int  captured;
    uint8_t held[256];
    uint8_t pressed[256];
    int  wheel;
    char typed;
    int  mouse_x, mouse_y;
    int  mouse_down, mouse_click;
    int  mouse_moved;
    int  look_lost;
    char dropped[520];
    void (*on_close)(void);
    int64_t qpc_freq, qpc_last;
} OwWin;
int  ow_win_open(OwWin *w, HINSTANCE inst, const char *title, int width, int height, int accept_drops);
void ow_win_show(OwWin *w, int show);
void ow_win_alert(OwWin *w, const char *msg);
int  ow_win_pump(OwWin *w);
int  ow_win_elapsed(OwWin *w, int min_ms);
void ow_win_look(OwWin *w, int want, int *dx, int *dy);
void ow_win_end_frame(OwWin *w);
void ow_win_swap(OwWin *w);
void ow_win_fullscreen_toggle(OwWin *w);
void ow_win_exe_dir(char *out, int n);
unsigned ow_win_entropy(void);
#endif
