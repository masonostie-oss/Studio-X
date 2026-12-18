/* ow-core UI kit: immediate-mode menus drawn into an OwCanvas, moved from Voxel-X's app/app.c (0.9.4) so every
 * X-line game shares them. Buttons in Bedrock's flat style, d-pad focus that finds the nearest widget, stylus taps
 * and swipes, switches, sliders, segments, a message box, toasts, the DSi's touch keyboard, a settings-row table
 * with per-platform rows, and a rumble timer. With the default theme it draws exactly what Voxel-X draws.
 *
 * Each frame:  ow_ui_begin(&ui, &in);  draw widgets (each returns 1 when used);  ow_ui_end(&ui);
 * A game maps its own keys, pad and d-pad to the OW_UI_ bits. Widgets hit-test against this frame's pointer, and
 * the d-pad moves focus among the areas the last frame drew. Call ow_ui_new_screen when the screen changes.
 * Pure C99, integer only, no OS headers. SPDX-License-Identifier: MIT */
#ifndef OW_UI_H
#define OW_UI_H
#include <stdint.h>
#include "ow_canvas.h"

/* the engine's menu input bits; a game sets them from its keys, controller and d-pad */
enum {
    OW_UI_UP = 1 << 0, OW_UI_DOWN = 1 << 1, OW_UI_LEFT = 1 << 2, OW_UI_RIGHT = 1 << 3,   /* move the focus */
    OW_UI_OK = 1 << 4,                    /* use the focused widget */
    OW_UI_BACK = 1 << 5,                  /* leave the screen (a message box's OK too) */
    OW_UI_NEXT = 1 << 6, OW_UI_PREV = 1 << 7,   /* next and previous tab or page (shoulder buttons) */
    OW_UI_MENU = 1 << 8                   /* pause or close (Start, Esc) */
};
#define OW_UI_DIRS (OW_UI_UP | OW_UI_DOWN | OW_UI_LEFT | OW_UI_RIGHT)

#define OW_UI_FOCUS_MAX 160               /* focusable areas a frame keeps for the d-pad */
#define OW_UI_TOAST_MS 2000               /* how long a toast shows */
#define OW_UI_TOAST_LEN 48                /* a toast's bytes, with its 0 */
#define OW_UI_MSG_LEN 64                  /* a message box line's bytes, with its 0 */
#define OW_UI_TAP_SLIP 5                  /* a tap may be let go this far (pixels) from where it went down */
#define OW_UI_SWIPE 20                    /* a swipe is a drag this long along its main axis */
#define OW_UI_ROW_H 18                    /* a settings row's height */
#define OW_UI_SLIDER_W 78                 /* a slider with its - and + buttons */
#define OW_UI_BTN_W 180                   /* a menu button's width (the message box's OK) */
#define OW_UI_NAV_DELAY 400               /* a held direction repeats after this many ms, */
#define OW_UI_NAV_EVERY 120               /* then every this many */

/* the colours widgets draw with; ow_ui_theme_default holds Voxel-X's */
typedef struct {
    uint16_t rim, rim_on;                 /* a button's (and switch's) outline; _on = focused */
    uint16_t face, face_on, edge, edge_on;            /* a button's face and its darker bottom edge */
    uint16_t lit_face, lit_face_on, lit_edge, lit_edge_on;   /* a lit button (a chosen tab or value) */
    uint16_t ink, ink_on;                 /* a button's label */
    uint16_t sw_on, sw_off, sw_on_edge, sw_off_edge, sw_knob_on, sw_knob_off;   /* a switch */
    uint16_t sl_track, sl_fill, sl_knob_rim, sl_knob;   /* a slider */
    uint16_t row, row_on, row_ink;        /* a settings row and its label */
    uint16_t toast, message;              /* toast and message box text */
} OwUiTheme;
extern const OwUiTheme ow_ui_theme_default;

/* one frame's input, in the canvas the widgets are drawn on */
typedef struct {
    uint32_t pressed, held;               /* OW_UI_ bits that went down this frame, and that are down */
    int ptr_down, ptr_x, ptr_y;           /* a mouse button or the stylus is down, and where */
    int ptr_moved;                        /* the pointer moved this frame: a widget under it takes the focus */
} OwUiInput;

typedef struct OwUi {
    OwUiTheme theme;
    void (*click)(void *user);            /* called when a button is used (a click sound), or NULL */
    void *user;
    /* this frame */
    OwUiInput in;
    int released;                         /* the pointer was let go this frame and no widget has taken it yet */
    /* the pointer */
    int was_down, press_x, press_y, last_x, last_y;
    int drag_owned;                       /* a slider has this press, so it is no swipe */
    int swallow;                          /* this press is no tap until it is let go (a game sets it) */
    /* focus: the widget with focus (-1 none: keys do something else), the areas drawn this frame and last */
    int focus, n, prev_n, new_screen;
    int16_t rect[OW_UI_FOCUS_MAX][4], prev_rect[OW_UI_FOCUS_MAX][4];
    /* a held direction, for repeats */
    uint32_t nav_dirs;
    int nav_ms;
    /* the message box and the toast */
    char msg[3][OW_UI_MSG_LEN];
    char toast[OW_UI_TOAST_LEN];
    int toast_ms;
} OwUi;

void ow_ui_init(OwUi *ui);                /* zeroes it, with the default theme and no click */
/* a held direction (OW_UI_DIRS bits in held) again after 400 ms, then every 120 ms: the bits to add to
 * pressed this frame. Pass held 0 where menus are not in use (it resets) */
uint32_t ow_ui_nav_repeat(OwUi *ui, uint32_t held, int ms);
/* starts a frame: tracks the press, works out a release, and moves the focus with the d-pad */
void ow_ui_begin(OwUi *ui, const OwUiInput *in);
void ow_ui_end(OwUi *ui);                 /* keeps this frame's areas for the next frame's d-pad */
void ow_ui_new_screen(OwUi *ui);          /* another screen: focus to its first widget; its areas come next frame */

/* pointer helpers */
int ow_ui_inside(int px, int py, int x, int y, int w, int h);
/* pressed in the area and let go in it, or let go within 5 px of where it went down. Only meaningful in a frame
 * whose released is set; takes nothing */
int ow_ui_tapped(const OwUi *ui, int x, int y, int w, int h);
/* a drag that began in the area, let go: 1 for up (or left, with across), -1 for down (or right), else 0.
 * 20 px along the main axis, and not while a slider owns the press. Takes the release */
int ow_ui_swipe(OwUi *ui, int x, int y, int w, int h, int across);

/* one tappable, focusable area: 1 when tapped, or OK is pressed while it has focus. *focused says it has focus */
int ow_ui_area(OwUi *ui, int x, int y, int w, int h, int *focused);
/* the nearest of last frame's areas from area from in the direction dx, dy (one of them -1 or 1), lined up with it
 * if one is; with nothing that way, round to the far side. from itself if there is no other */
int ow_ui_focus_step(const OwUi *ui, int from, int dx, int dy);

/* buttons. The face: a solid face over a darker bottom edge in a thin outline; focus lightens it and turns the
 * outline white; lit is green. A label too wide goes on two lines, split at a space (with h of 20 or more) */
void ow_ui_button_face(const OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label, int on, int lit);
int  ow_ui_button(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label);
int  ow_ui_button_lit(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label, int lit);
/* a small button drawn at x, y, w, h whose tap area hx, hy, hw, hh is bigger, for the stylus */
int  ow_ui_small_button(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, int hx, int hy, int hw, int hh,
                        const char *label);

/* settings controls */
void ow_ui_switch_draw(const OwUi *ui, OwCanvas *c, int x, int y, int on, int focused);   /* 26 by 14 */
/* a row w wide (OW_UI_ROW_H high) with a name and a switch at its right; the whole row is the target.
 * Gives the new value (v flipped when used) */
int  ow_ui_switch_row(OwUi *ui, OwCanvas *c, int x, int y, int w, const char *name, int v);
void ow_ui_row(const OwUi *ui, OwCanvas *c, int x, int y, int w, const char *label);   /* a plain row and its label */
/* a bar (46 px) with a knob from lo to hi in steps of st, - and + at its ends (78 px in all, a row high):
 * tap or drag along it. Gives the value it now shows */
int  ow_ui_slider(OwUi *ui, OwCanvas *c, int x, int y, int v, int lo, int hi, int st);
/* one small button per name, the last ending at x_end, cur lit. Gives the chosen one */
int  ow_ui_segments(OwUi *ui, OwCanvas *c, int x_end, int y, const char *const *names, int n, int cur);

/* the message box: three centred lines and an OK button */
void ow_ui_message_set(OwUi *ui, const char *a, const char *b, const char *c);
/* lines at y 70, 86, 102 and a 180 by 24 OK at y 140; 1 when OK is used or BACK pressed */
int  ow_ui_message_draw(OwUi *ui, OwCanvas *c);

/* toasts: a short message for OW_UI_TOAST_MS */
void ow_ui_toast(OwUi *ui, const char *t);
void ow_ui_toast_for(OwUi *ui, const char *t, int ms);
void ow_ui_toast_tick(OwUi *ui, int ms);          /* counts it down without drawing */
/* while it shows: counts it down by ms and draws it centred at y; wider than the canvas less 4, on two lines
 * broken at a space, the second at y and the first 11 above */
void ow_ui_toast_draw(OwUi *ui, OwCanvas *c, int y, int ms);
const char *ow_ui_toast_text(const OwUi *ui);     /* NULL once it has gone */
/* where text t breaks for a canvas w wide: 0 if it fits on one line, else the length of the first line
 * (the second starts after it, past one space) */
int  ow_ui_wrap_at(const char *t, int w);

/* the DSi touch keyboard: four rows of ten keys from y, then Caps, Space, Del and a last key named last.
 * *caps is the Caps state (flipped by its key). Gives the character tapped, 8 for Del, 10 for last, or -1 */
int  ow_ui_key_grid(OwUi *ui, OwCanvas *c, int y, const char *last, int *caps);

/* settings rows: one table for every build; each row says which builds show it */
enum { OW_ON_PC = 1, OW_ON_DSI = 2 };     /* a later port adds its own bit */
typedef struct {
    uint8_t on;                           /* OW_ON_ bits */
    uint8_t tab;                          /* the game's category for the row */
    int (*shown)(int row, void *user);    /* a further check (a window that can't go full screen ...), or NULL */
} OwSettingRow;
int ow_setting_shown(const OwSettingRow *rows, int row, unsigned platform, void *user);
/* the rows shown on platform, in order, and in tab (or every tab, with tab -1): their numbers go in out;
 * gives how many */
int ow_settings_list(const OwSettingRow *rows, int n, unsigned platform, int tab, void *user, int *out);

/* a controller's rumble: level 0..100 for ms */
typedef struct { int level, ms; } OwRumble;
void ow_rumble(OwRumble *r, int level, int ms);   /* unless it is shaking harder already */
void ow_rumble_tick(OwRumble *r, int ms);
void ow_rumble_stop(OwRumble *r);
int  ow_rumble_level(const OwRumble *r);          /* how hard now, 0 = off */
#endif
