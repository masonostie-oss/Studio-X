/* ow-core UI kit. Moved from Voxel-X's app/app.c (0.9.4) with its numbers and colours unchanged.
 * SPDX-License-Identifier: MIT */
#include "ow_ui.h"
#include <stdio.h>
#include <string.h>

const OwUiTheme ow_ui_theme_default = {
    OW_RGB(1, 1, 1), OW_RGB(31, 31, 31),                         /* rim, rim_on */
    OW_RGB(13, 13, 14), OW_RGB(18, 18, 19), OW_RGB(7, 7, 8), OW_RGB(10, 10, 11),   /* face, face_on, edge, edge_on */
    OW_RGB(9, 20, 8), OW_RGB(12, 24, 10), OW_RGB(4, 11, 4), OW_RGB(6, 14, 5),       /* lit */
    OW_RGB(30, 30, 30), OW_RGB(31, 31, 22),                      /* ink, ink_on */
    OW_RGB(9, 20, 8), OW_RGB(6, 6, 7), OW_RGB(4, 11, 4), OW_RGB(3, 3, 4), OW_RGB(30, 30, 30), OW_RGB(19, 19, 20),
    OW_RGB(2, 2, 2), OW_RGB(9, 20, 8), OW_RGB(1, 1, 1), OW_RGB(27, 27, 28),   /* slider */
    OW_RGB(4, 4, 5), OW_RGB(9, 9, 10), OW_RGB(30, 30, 30),       /* row, row_on, row_ink */
    OW_RGB(31, 31, 22), OW_RGB(31, 31, 31)                       /* toast, message */
};

void ow_ui_init(OwUi *ui)
{
    memset(ui, 0, sizeof(*ui));
    ui->theme = ow_ui_theme_default;
}

/* ---------------------------------------------------------------- the frame */
uint32_t ow_ui_nav_repeat(OwUi *ui, uint32_t held, int ms)
{
    uint32_t d = held & OW_UI_DIRS;
    if (!d || d != ui->nav_dirs) { ui->nav_dirs = d; ui->nav_ms = 0; return 0; }
    ui->nav_ms += ms;
    if (ui->nav_ms >= OW_UI_NAV_DELAY) { ui->nav_ms -= OW_UI_NAV_EVERY; return d; }
    return 0;
}

void ow_ui_begin(OwUi *ui, const OwUiInput *in)
{
    ui->in = *in;
    if (in->ptr_down) {
        if (!ui->was_down) { ui->press_x = in->ptr_x; ui->press_y = in->ptr_y; ui->drag_owned = 0; }
        ui->last_x = in->ptr_x;
        ui->last_y = in->ptr_y;
    }
    ui->released = ui->was_down && !in->ptr_down;
    if (ui->swallow) { ui->released = 0; if (!in->ptr_down) ui->swallow = 0; }
    if (ui->prev_n > 0) {                               /* the d-pad goes to the nearest area that way */
        int dx = 0, dy = 0;
        if (in->pressed & OW_UI_DOWN) dy = 1;
        else if (in->pressed & OW_UI_UP) dy = -1;
        else if (in->pressed & OW_UI_RIGHT) dx = 1;
        else if (in->pressed & OW_UI_LEFT) dx = -1;
        if (dx || dy)
            ui->focus = ui->focus < 0 || ui->focus >= ui->prev_n || ui->focus >= OW_UI_FOCUS_MAX ? 0
                      : ow_ui_focus_step(ui, ui->focus, dx, dy);
    }
    ui->n = 0;
}

void ow_ui_end(OwUi *ui)
{
    ui->prev_n = ui->new_screen ? 0 : ui->n;            /* a new screen's areas come next frame */
    memcpy(ui->prev_rect, ui->rect, sizeof(ui->prev_rect));
    ui->new_screen = 0;
    ui->was_down = ui->in.ptr_down;
}

void ow_ui_new_screen(OwUi *ui)
{
    ui->focus = 0;
    ui->prev_n = 0;
    ui->released = 0;
    ui->new_screen = 1;
}

/* ---------------------------------------------------------------- the pointer */
int ow_ui_inside(int px, int py, int x, int y, int w, int h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

int ow_ui_tapped(const OwUi *ui, int x, int y, int w, int h)
{
    int dx = ui->last_x - ui->press_x, dy = ui->last_y - ui->press_y;
    if (!ow_ui_inside(ui->press_x, ui->press_y, x, y, w, h)) return 0;
    return ow_ui_inside(ui->last_x, ui->last_y, x, y, w, h) || dx * dx + dy * dy <= OW_UI_TAP_SLIP * OW_UI_TAP_SLIP;
}

int ow_ui_swipe(OwUi *ui, int x, int y, int w, int h, int across)
{
    int dx = ui->last_x - ui->press_x, dy = ui->last_y - ui->press_y, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, d;
    if (!ui->released || ui->drag_owned || ui->swallow || !ow_ui_inside(ui->press_x, ui->press_y, x, y, w, h)) return 0;
    if (ay >= OW_UI_SWIPE && ay > ax) d = dy;
    else if (across && ax >= OW_UI_SWIPE && ax > ay) d = dx;
    else return 0;
    ui->released = 0;
    return d < 0 ? 1 : -1;
}

/* ---------------------------------------------------------------- focus */
int ow_ui_area(OwUi *ui, int x, int y, int w, int h, int *focused)
{
    int id = ui->n++;
    if (id < OW_UI_FOCUS_MAX) {
        ui->rect[id][0] = (int16_t)x; ui->rect[id][1] = (int16_t)y;
        ui->rect[id][2] = (int16_t)w; ui->rect[id][3] = (int16_t)h;
    }
    if (ui->in.ptr_moved && ow_ui_inside(ui->in.ptr_x, ui->in.ptr_y, x, y, w, h)) ui->focus = id;
    *focused = ui->focus == id;
    if (ui->released && ow_ui_tapped(ui, x, y, w, h)) {
        ui->released = 0;
        return 1;
    }
    if (*focused && (ui->in.pressed & OW_UI_OK)) return 1;
    return 0;
}

/* how far apart two spans are, 0 when they overlap or touch */
static int span_gap(int a, int aw, int b, int bw)
{
    int lo = a > b ? a : b, hi = a + aw < b + bw ? a + aw : b + bw;
    return lo > hi ? lo - hi : 0;
}

int ow_ui_focus_step(const OwUi *ui, int from, int dx, int dy)
{
    const int16_t *c = ui->prev_rect[from];
    int n = ui->prev_n < OW_UI_FOCUS_MAX ? ui->prev_n : OW_UI_FOCUS_MAX, i, best = -1, bs = 0, wrap;
    int ccx = c[0] + c[2] / 2, ccy = c[1] + c[3] / 2;
    for (wrap = 0; wrap < 2 && best < 0; wrap++)
        for (i = 0; i < n; i++) {
            const int16_t *r = ui->prev_rect[i];
            int cx = r[0] + r[2] / 2, cy = r[1] + r[3] / 2, s;
            int along = dx ? (cx - ccx) * dx : (cy - ccy) * dy;
            int gap = dx ? span_gap(r[1], r[3], c[1], c[3]) : span_gap(r[0], r[2], c[0], c[2]);
            int off = dx ? cy - ccy : cx - ccx;
            if (i == from || r[2] <= 0 || r[3] <= 0) continue;
            if (off < 0) off = -off;
            if (!wrap) {
                if (along <= 2) continue;
                s = along * 2 + gap * 8 + off / 4;
            } else s = gap * 4096 + along;
            if (best < 0 || s < bs) { best = i; bs = s; }
        }
    return best < 0 ? from : best;
}

/* ---------------------------------------------------------------- buttons */
void ow_ui_button_face(const OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label, int on, int lit)
{
    const OwUiTheme *t = &ui->theme;
    uint16_t face = lit ? (on ? t->lit_face_on : t->lit_face) : (on ? t->face_on : t->face);
    uint16_t edge = lit ? (on ? t->lit_edge_on : t->lit_edge) : (on ? t->edge_on : t->edge);
    uint16_t ink = on ? t->ink_on : t->ink;
    int fh = h - 3;                                     /* the face, above the bottom edge */
    ow_fill(c, x, y, w, h, on ? t->rim_on : t->rim);
    ow_fill(c, x + 1, y + 1, w - 2, h - 2, edge);
    ow_fill(c, x + 1, y + 1, w - 2, fh - 1, face);
    if (ow_text_w(label, 1) > w - 4 && h >= 20 && strlen(label) < 128) {   /* too wide: two lines, split at a space */
        char a[128];
        size_t len = strlen(label), cut = 0, k;
        for (k = 1; k < len; k++)
            if (label[k] == ' ' && (int)k * 6 <= w - 4 && (!cut || label[k + 1] == '+' || label[cut + 1] != '+')) cut = k;
        if (cut) {
            memcpy(a, label, cut); a[cut] = 0;
            ow_text(c, x + (w - ow_text_w(a, 1)) / 2, y + 1, a, ink, 1);
            ow_text(c, x + (w - ow_text_w(label + cut + 1, 1)) / 2, y + h / 2, label + cut + 1, ink, 1);
        }
    } else
        ow_text(c, x + (w - ow_text_w(label, 1)) / 2, y + (fh - 10 + 1) / 2, label, ink, 1);
}

int ow_ui_button_lit(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label, int lit)
{
    int on, hit = ow_ui_area(ui, x, y, w, h, &on);
    ow_ui_button_face(ui, c, x, y, w, h, label, on, lit);
    if (hit && ui->click) ui->click(ui->user);
    return hit;
}

int ow_ui_button(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, const char *label)
{
    return ow_ui_button_lit(ui, c, x, y, w, h, label, 0);
}

int ow_ui_small_button(OwUi *ui, OwCanvas *c, int x, int y, int w, int h, int hx, int hy, int hw, int hh,
                       const char *label)
{
    int on, hit = ow_ui_area(ui, hx, hy, hw, hh, &on);
    ow_ui_button_face(ui, c, x, y, w, h, label, on, 0);
    if (hit && ui->click) ui->click(ui->user);
    return hit;
}

/* ---------------------------------------------------------------- settings controls */
void ow_ui_switch_draw(const OwUi *ui, OwCanvas *c, int x, int y, int on, int focused)
{
    const OwUiTheme *t = &ui->theme;
    ow_fill(c, x, y, 26, 14, focused ? t->rim_on : t->rim);
    ow_fill(c, x + 1, y + 1, 24, 12, on ? t->sw_on : t->sw_off);
    ow_fill(c, x + 1, y + 11, 24, 2, on ? t->sw_on_edge : t->sw_off_edge);
    ow_fill(c, x + (on ? 14 : 2), y + 2, 10, 10, on ? t->sw_knob_on : t->sw_knob_off);
}

int ow_ui_switch_row(OwUi *ui, OwCanvas *c, int x, int y, int w, const char *name, int v)
{
    int on, hit = ow_ui_area(ui, x, y, w, OW_UI_ROW_H, &on);
    ow_fill(c, x, y, w, OW_UI_ROW_H, on ? ui->theme.row_on : ui->theme.row);
    ow_text(c, x + 3, y + 4, name, ui->theme.row_ink, 1);
    ow_ui_switch_draw(ui, c, x + w - 2 - 26, y + 2, v, on);
    return hit ? !v : v;
}

void ow_ui_row(const OwUi *ui, OwCanvas *c, int x, int y, int w, const char *label)
{
    ow_fill(c, x, y, w, OW_UI_ROW_H, ui->theme.row);
    if (label) ow_text(c, x + 3, y + 4, label, ui->theme.row_ink, 1);
}

int ow_ui_slider(OwUi *ui, OwCanvas *c, int x, int y, int v, int lo, int hi, int st)
{
    const OwUiTheme *t = &ui->theme;
    int n = (hi - lo) / st, bx = x + 16, bw = 46, kw = 6, pos;
    if (n < 1) n = 1;
    /* - and + take taps 16 wide and the row's height, up to the bar */
    if (ow_ui_small_button(ui, c, x, y + 2, 14, 14, x - 2, y, 16, OW_UI_ROW_H, "-") && v > lo) v -= st;
    if (ui->in.ptr_down && !ui->swallow && ow_ui_inside(ui->press_x, ui->press_y, bx - 1, y, bw + 2, OW_UI_ROW_H)) {
        int i = ((ui->last_x - bx - kw / 2) * n + (bw - kw) / 2) / (bw - kw);
        if (ui->last_x - bx - kw / 2 < 0) i = 0;
        if (i > n) i = n;
        v = lo + i * st;
        ui->drag_owned = 1;                             /* no swipe */
    }
    if (ow_ui_small_button(ui, c, bx + bw + 2, y + 2, 14, 14, bx + bw + 1, y, 16, OW_UI_ROW_H, "+") && v < hi) v += st;
    pos = (v - lo) / st * (bw - kw) / n;
    ow_fill(c, bx, y + 7, bw, 4, t->sl_track);
    ow_fill(c, bx, y + 7, pos + kw / 2, 4, t->sl_fill);
    ow_fill(c, bx + pos, y + 2, kw, 14, t->sl_knob_rim);
    ow_fill(c, bx + pos + 1, y + 3, kw - 2, 12, t->sl_knob);
    return v;
}

int ow_ui_segments(OwUi *ui, OwCanvas *c, int x_end, int y, const char *const *names, int n, int cur)
{
    int i, x = x_end + 2;
    for (i = 0; i < n; i++) x -= ow_text_w(names[i], 1) + 8;
    for (i = 0; i < n; i++) {
        int w = ow_text_w(names[i], 1) + 6;
        if (ow_ui_button_lit(ui, c, x, y + 1, w, 16, names[i], i == cur)) cur = i;
        x += w + 2;
    }
    return cur;
}

/* ---------------------------------------------------------------- message box and toasts */
void ow_ui_message_set(OwUi *ui, const char *a, const char *b, const char *c)
{
    snprintf(ui->msg[0], sizeof(ui->msg[0]), "%s", a ? a : "");
    snprintf(ui->msg[1], sizeof(ui->msg[1]), "%s", b ? b : "");
    snprintf(ui->msg[2], sizeof(ui->msg[2]), "%s", c ? c : "");
}

int ow_ui_message_draw(OwUi *ui, OwCanvas *c)
{
    int i;
    for (i = 0; i < 3; i++) ow_centred(c, 70 + i * 16, ui->msg[i], ui->theme.message, 1);
    return ow_ui_button(ui, c, (c->w - OW_UI_BTN_W) / 2, 140, OW_UI_BTN_W, 24, "OK") || (ui->in.pressed & OW_UI_BACK) != 0;
}

void ow_ui_toast_for(OwUi *ui, const char *t, int ms)
{
    snprintf(ui->toast, sizeof(ui->toast), "%s", t);
    ui->toast_ms = ms;
}

void ow_ui_toast(OwUi *ui, const char *t) { ow_ui_toast_for(ui, t, OW_UI_TOAST_MS); }

void ow_ui_toast_tick(OwUi *ui, int ms)
{
    if (ui->toast_ms > 0) ui->toast_ms -= ms;
}

const char *ow_ui_toast_text(const OwUi *ui) { return ui->toast_ms > 0 ? ui->toast : NULL; }

int ow_ui_wrap_at(const char *t, int w)
{
    int cut;
    if (ow_text_w(t, 1) <= w - 4) return 0;
    for (cut = (w - 4) / 6; cut > 0 && t[cut] != ' '; cut--) { }
    if (!cut) cut = (w - 4) / 6;
    return cut;
}

void ow_ui_toast_draw(OwUi *ui, OwCanvas *c, int y, int ms)
{
    char a[OW_UI_TOAST_LEN];
    int cut;
    if (ui->toast_ms <= 0) return;
    ui->toast_ms -= ms;
    cut = ow_ui_wrap_at(ui->toast, c->w);
    if (!cut) { ow_centred(c, y, ui->toast, ui->theme.toast, 1); return; }
    snprintf(a, sizeof(a), "%.*s", cut, ui->toast);
    ow_centred(c, y - 11, a, ui->theme.toast, 1);
    ow_centred(c, y, ui->toast + cut + (ui->toast[cut] == ' '), ui->theme.toast, 1);
}

/* ---------------------------------------------------------------- the touch keyboard */
int ow_ui_key_grid(OwUi *ui, OwCanvas *c, int y, const char *last, int *caps)
{
    static const char *const ROWS[4] = { "1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm,.?" };
    int i, j, got = -1;
    for (j = 0; j < 4; j++) for (i = 0; i < 10; i++) {
        char k[2];
        k[0] = *caps && ROWS[j][i] >= 'a' && ROWS[j][i] <= 'z' ? (char)(ROWS[j][i] - 32) : ROWS[j][i];
        k[1] = 0;
        if (ow_ui_button(ui, c, 8 + i * 24, y + j * 26, 22, 24, k)) got = (unsigned char)k[0];
    }
    if (ow_ui_button(ui, c, 8, y + 104, 44, 24, *caps ? "abc" : "ABC")) *caps = !*caps;
    if (ow_ui_button(ui, c, 54, y + 104, 94, 24, "Space")) got = ' ';
    if (ow_ui_button(ui, c, 150, y + 104, 44, 24, "Del")) got = 8;
    if (ow_ui_button(ui, c, 196, y + 104, 52, 24, last)) got = 10;
    return got;
}

/* ---------------------------------------------------------------- settings rows */
int ow_setting_shown(const OwSettingRow *rows, int row, unsigned platform, void *user)
{
    if (!(rows[row].on & platform)) return 0;
    return rows[row].shown ? rows[row].shown(row, user) : 1;
}

int ow_settings_list(const OwSettingRow *rows, int n, unsigned platform, int tab, void *user, int *out)
{
    int i, k = 0;
    for (i = 0; i < n; i++)
        if ((tab < 0 || rows[i].tab == tab) && ow_setting_shown(rows, i, platform, user)) out[k++] = i;
    return k;
}

/* ---------------------------------------------------------------- rumble */
void ow_rumble(OwRumble *r, int level, int ms)
{
    if (level > 100) level = 100;
    if (r->ms <= 0 || level >= r->level) { r->level = level; r->ms = ms; }
}

void ow_rumble_tick(OwRumble *r, int ms)
{
    if (r->ms > 0) r->ms -= ms;
}

void ow_rumble_stop(OwRumble *r) { r->ms = 0; }

int ow_rumble_level(const OwRumble *r) { return r->ms > 0 ? r->level : 0; }
