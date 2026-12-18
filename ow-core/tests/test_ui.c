/* ow-core UI kit tests: run on their own, with nothing from any game. SPDX-License-Identifier: MIT */
#include "ow_canvas.h"
#include "ow_ui.h"
#include "ow_crc.h"
#include "ow_bytes.h"
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, m); fails++; } } while (0)

#define W 256
#define H 192
#define GUARD 4096
static uint16_t mem[GUARD + W * H + GUARD];
static OwCanvas cv = { mem + GUARD, W, H };

static void clear(uint16_t col)
{
    int i;
    for (i = 0; i < GUARD; i++) mem[i] = mem[GUARD + W * H + i] = 0xABCD;
    for (i = 0; i < W * H; i++) cv.px[i] = col;
}

static int guard_ok(void)
{
    int i;
    for (i = 0; i < GUARD; i++) if (mem[i] != 0xABCD || mem[GUARD + W * H + i] != 0xABCD) return 0;
    return 1;
}

static uint32_t canvas_crc(const OwCanvas *c)
{
    uint32_t crc = 0;
    uint8_t b[2];
    int i;
    for (i = 0; i < c->w * c->h; i++) { ow_w16(b, c->px[i]); crc = ow_crc32(crc, b, 2); }
    return crc;
}

/* one frame of input: pointer state and pressed bits */
static void frame(OwUi *ui, int down, int x, int y, int moved, uint32_t pressed)
{
    OwUiInput in;
    memset(&in, 0, sizeof(in));
    in.ptr_down = down; in.ptr_x = x; in.ptr_y = y; in.ptr_moved = moved; in.pressed = pressed;
    ow_ui_begin(ui, &in);
}

static int clicks;
static void on_click(void *user) { (void)user; clicks++; }

static void test_text(void)
{
    const char *last;
    int n0;
    CHECK(ow_text_w("", 1) == 0, "empty text");
    CHECK(ow_text_w("abc", 1) == 18 && ow_text_w("abc", 2) == 36, "text width 6 a letter");
    ow_text_clip_reset();
    clear(0);
    ow_text(&cv, 0, 0, "inside", OW_RGB(31, 31, 31), 1);
    ow_text(&cv, W - 36, H - 10, "corner", OW_RGB(31, 31, 31), 1);
    CHECK(ow_text_clipped(&last) == 0 && last[0] == 0, "text inside is not clipped");
    ow_text(&cv, W - 35, 0, "corner", OW_RGB(31, 31, 31), 1);
    CHECK(ow_text_clipped(&last) == 1 && !strcmp(last, "corner"), "text past the edge counted");
    n0 = ow_text_clipped(NULL);
    ow_centred(&cv, 0, "this line is far far too wide to fit on a two hundred and fifty six pixel screen", 1, 1);
    CHECK(ow_text_clipped(NULL) == n0 + 1, "centred text too wide counted");
    /* a glyph's pixels: '!' has row 1 = 8, its column 2 lit */
    clear(0);
    ow_glyph(&cv, 10, 20, '!', OW_RGB(31, 0, 0), 1);
    CHECK(cv.px[21 * W + 12] == OW_RGB(31, 0, 0) && cv.px[20 * W + 12] == 0, "glyph pixels");
    ow_glyph(&cv, 30, 20, 200, OW_RGB(31, 0, 0), 1);   /* outside 32..126: '?' */
    CHECK(cv.px[21 * W + 31] == OW_RGB(31, 0, 0), "unknown character draws ?");
}

static void test_clipping(void)
{
    int x, y, s;
    OwUi ui;
    ow_ui_init(&ui);
    clear(0);
    for (s = 1; s <= 4; s++)
        for (y = -60; y <= H + 20; y += 7)
            for (x = -300; x <= W + 20; x += 13) {
                ow_text(&cv, x, y, "Clip me ~{}|", OW_RGB(31, 31, 31), s);
                ow_fill(&cv, x, y, 40 * s, 9 * s, OW_RGB(1, 2, 3));
                ow_outline(&cv, x, y, 30 * s, 20 * s, OW_RGB(3, 2, 1));
            }
    for (y = -40; y <= H + 10; y += 11)
        for (x = -200; x <= W + 10; x += 17) {
            int on;
            ow_ui_button_face(&ui, &cv, x, y, 60, 22, "Two words here", x & 1, y & 1);
            ow_ui_switch_draw(&ui, &cv, x, y, x & 1, y & 1);
            (void)ow_ui_slider(&ui, &cv, x, y, 50, 0, 100, 10);
            (void)ow_ui_area(&ui, x, y, 5, 5, &on);
        }
    ow_fill(&cv, -100000, -100000, 200000, 200000, 7);
    CHECK(cv.px[0] == 7 && cv.px[W * H - 1] == 7, "huge fill covers the canvas");
    CHECK(guard_ok(), "nothing written outside the canvas");
}

static void set_rect(OwUi *ui, int i, int x, int y, int w, int h)
{
    ui->prev_rect[i][0] = (int16_t)x; ui->prev_rect[i][1] = (int16_t)y;
    ui->prev_rect[i][2] = (int16_t)w; ui->prev_rect[i][3] = (int16_t)h;
}

static void test_focus(void)
{
    OwUi ui;
    int i, on;
    ow_ui_init(&ui);
    /* a 3 by 3 grid: 0 1 2 / 3 4 5 / 6 7 8 */
    for (i = 0; i < 9; i++) set_rect(&ui, i, 40 + (i % 3) * 60, 30 + (i / 3) * 40, 50, 30);
    ui.prev_n = 9;
    CHECK(ow_ui_focus_step(&ui, 4, 1, 0) == 5 && ow_ui_focus_step(&ui, 4, -1, 0) == 3, "focus left and right");
    CHECK(ow_ui_focus_step(&ui, 4, 0, -1) == 1 && ow_ui_focus_step(&ui, 4, 0, 1) == 7, "focus up and down");
    CHECK(ow_ui_focus_step(&ui, 5, 1, 0) == 3, "right from the right edge wraps to the row's left end");
    CHECK(ow_ui_focus_step(&ui, 7, 0, 1) == 1, "down from the bottom wraps to the top");
    CHECK(ow_ui_focus_step(&ui, 0, 0, -1) == 6 && ow_ui_focus_step(&ui, 6, -1, 0) == 8, "up and left wrap");
    /* nearer and lined up wins over far: a wide bar under 3..5 is down from 4, a lone rect further down is not */
    set_rect(&ui, 6, 40, 110, 170, 20); set_rect(&ui, 7, 0, 0, 0, 0); set_rect(&ui, 8, 120, 180, 10, 10);
    CHECK(ow_ui_focus_step(&ui, 4, 0, 1) == 6, "nearest lined-up area");
    CHECK(ow_ui_focus_step(&ui, 2, 0, 1) == 5, "empty areas are skipped");
    ui.prev_n = 1;
    CHECK(ow_ui_focus_step(&ui, 0, 1, 0) == 0, "alone, focus stays");

    /* through frames: draw two rows of buttons, then the d-pad moves among them */
    ow_ui_init(&ui);
    clear(0);
    frame(&ui, 0, 0, 0, 0, 0);
    for (i = 0; i < 4; i++) (void)ow_ui_area(&ui, 10 + (i % 2) * 100, 10 + (i / 2) * 40, 80, 24, &on);
    ow_ui_end(&ui);
    CHECK(ui.focus == 0 && ui.prev_n == 4, "first widget has focus");
    frame(&ui, 0, 0, 0, 0, OW_UI_DOWN);
    CHECK(ui.focus == 2, "d-pad down");
    for (i = 0; i < 4; i++) (void)ow_ui_area(&ui, 10 + (i % 2) * 100, 10 + (i / 2) * 40, 80, 24, &on);
    ow_ui_end(&ui);
    frame(&ui, 0, 0, 0, 0, OW_UI_RIGHT);
    CHECK(ui.focus == 3, "d-pad right");
    CHECK(ow_ui_area(&ui, 10, 10, 80, 24, &on) == 0 && !on, "unfocused, no OK");
    ow_ui_end(&ui);
    frame(&ui, 0, 0, 0, 0, OW_UI_OK);
    for (i = 0; i < 4; i++) {
        int hit = ow_ui_area(&ui, 10 + (i % 2) * 100, 10 + (i / 2) * 40, 80, 24, &on);
        CHECK(hit == (i == 3), "OK uses the focused widget");
    }
    ow_ui_new_screen(&ui);
    ow_ui_end(&ui);
    CHECK(ui.focus == 0 && ui.prev_n == 0, "a new screen starts at its first widget");
    frame(&ui, 0, 150, 60, 1, 0);                       /* the mouse moves over a widget: it takes the focus */
    (void)ow_ui_area(&ui, 10, 10, 80, 24, &on);
    (void)ow_ui_area(&ui, 110, 50, 80, 24, &on);
    CHECK(on && ui.focus == 1, "pointer over a widget focuses it");
    ow_ui_end(&ui);
}

/* press at (px, py), move to (mx, my), let go there; then run fn on the release frame */
static void press_move(OwUi *ui, int px, int py, int mx, int my)
{
    frame(ui, 1, px, py, 1, 0); ow_ui_end(ui);
    frame(ui, 1, mx, my, 1, 0); ow_ui_end(ui);
    frame(ui, 0, mx, my, 0, 0);
}

static void test_touch(void)
{
    OwUi ui;
    int on;
    ow_ui_init(&ui);
    press_move(&ui, 10, 10, 13, 14);                    /* 5 px from the press, outside the area */
    CHECK(ui.released && ow_ui_tapped(&ui, 0, 0, 12, 12), "a slip of 5 px is still a tap");
    CHECK(ow_ui_area(&ui, 0, 0, 12, 12, &on) == 1 && !ui.released, "the area takes the tap");
    ow_ui_end(&ui);
    press_move(&ui, 10, 10, 14, 14);
    CHECK(!ow_ui_tapped(&ui, 0, 0, 12, 12), "a slip of 5.7 px off the area is no tap");
    CHECK(ow_ui_tapped(&ui, 0, 0, 20, 20), "let go inside the area is a tap");
    ow_ui_end(&ui);
    press_move(&ui, 30, 10, 13, 14);
    CHECK(!ow_ui_tapped(&ui, 0, 0, 20, 20), "pressed outside is no tap");
    ow_ui_end(&ui);

    press_move(&ui, 100, 100, 100, 80);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 0) == 1 && !ui.released, "20 px up is a swipe up");
    ow_ui_end(&ui);
    press_move(&ui, 100, 100, 100, 81);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 0) == 0 && ui.released, "19 px is no swipe");
    ow_ui_end(&ui);
    press_move(&ui, 100, 100, 104, 125);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 0) == -1, "down is -1");
    ow_ui_end(&ui);
    press_move(&ui, 100, 100, 80, 105);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 0) == 0, "across does not count unless asked");
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 1) == 1, "left is 1 when across counts");
    ow_ui_end(&ui);
    press_move(&ui, 100, 100, 120, 100);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 1) == -1, "right is -1");
    ow_ui_end(&ui);
    press_move(&ui, 100, 100, 100, 60);
    CHECK(ow_ui_swipe(&ui, 0, 0, 50, 50, 0) == 0, "a swipe begun outside the area");
    ow_ui_end(&ui);
    ui.swallow = 1;
    frame(&ui, 1, 100, 100, 0, 0); ow_ui_end(&ui);
    frame(&ui, 0, 100, 100, 0, 0);
    CHECK(!ui.released && !ui.swallow, "a swallowed press is no tap, and the swallow ends with it");
    ow_ui_end(&ui);
}

static void test_slider(void)
{
    OwUi ui;
    int v;
    ow_ui_init(&ui);
    ui.click = on_click;
    clear(0);
    /* the bar runs from x 116, 46 wide, knob 6: value step i = ((x - 119) * 10 + 20) / 40 */
    frame(&ui, 1, 120, 55, 1, 0);
    v = ow_ui_slider(&ui, &cv, 100, 50, 30, 0, 100, 10);
    CHECK(v == 0 && ui.drag_owned, "pressing at the bar's start sets the low end");
    ow_ui_end(&ui);
    frame(&ui, 1, 139, 55, 1, 0);
    v = ow_ui_slider(&ui, &cv, 100, 50, v, 0, 100, 10);
    CHECK(v == 50, "dragged to the middle");
    ow_ui_end(&ui);
    frame(&ui, 1, 250, 55, 1, 0);
    v = ow_ui_slider(&ui, &cv, 100, 50, v, 0, 100, 10);
    CHECK(v == 100, "dragged past the end stops at the top");
    ow_ui_end(&ui);
    frame(&ui, 1, 10, 55, 1, 0);
    v = ow_ui_slider(&ui, &cv, 100, 50, v, 0, 100, 10);
    CHECK(v == 0, "dragged past the start stops at the bottom");
    ow_ui_end(&ui);
    frame(&ui, 0, 10, 55, 0, 0);
    CHECK(ow_ui_swipe(&ui, 0, 0, W, H, 1) == 0, "a slider's drag is no swipe");
    v = ow_ui_slider(&ui, &cv, 100, 50, v, 0, 100, 10);
    ow_ui_end(&ui);
    clicks = 0;
    press_move(&ui, 170, 60, 170, 60);                   /* + : tap area x 163..178 */
    v = ow_ui_slider(&ui, &cv, 100, 50, 40, 0, 100, 10);
    CHECK(v == 50 && clicks == 1, "+ steps up and clicks");
    ow_ui_end(&ui);
    press_move(&ui, 99, 51, 99, 51);                     /* - : tap area x 98..113 */
    v = ow_ui_slider(&ui, &cv, 100, 50, 0, 0, 100, 10);
    CHECK(v == 0 && clicks == 2, "- at the bottom stays");
    ow_ui_end(&ui);
}

static void test_toast(void)
{
    OwUi ui;
    int cut, i, top_row = 0;
    const char *long_one = "Tamed a wolf: sit it with the place key, ok";
    ow_ui_init(&ui);
    clear(0);
    CHECK(ow_ui_toast_text(&ui) == NULL, "no toast at first");
    ow_ui_toast(&ui, "Saved");
    CHECK(ui.toast_ms == 2000, "a toast shows 2000 ms");
    ow_ui_toast_draw(&ui, &cv, 100, 1000);
    ow_ui_toast_draw(&ui, &cv, 100, 999);
    CHECK(ow_ui_toast_text(&ui) && !strcmp(ow_ui_toast_text(&ui), "Saved"), "still there after 1999 ms");
    ow_ui_toast_tick(&ui, 1);
    CHECK(ow_ui_toast_text(&ui) == NULL, "gone after 2000 ms");
    clear(0);
    ow_ui_toast_draw(&ui, &cv, 100, 16);
    for (i = 0; i < W * H; i++) if (cv.px[i]) break;
    CHECK(i == W * H, "a toast that has gone draws nothing");

    CHECK(ow_ui_wrap_at("Saved", W) == 0, "a short toast is one line");
    CHECK(ow_ui_wrap_at("0123456789012345678901234567890123456789012", W) == 42, "no space: cut at the width");
    cut = ow_ui_wrap_at(long_one, 200);
    CHECK(cut > 0 && cut <= (200 - 4) / 6 && long_one[cut] == ' ', "a long toast breaks at a space");
    CHECK(ow_text_w(long_one + cut + 1, 1) <= 200 - 4, "its second line fits");
    {   /* drawn on a 200-wide canvas: something on the row 11 above, and nothing runs off */
        static uint16_t px[200 * 120];
        OwCanvas c = { px, 200, 120 };
        ow_text_clip_reset();
        ow_ui_toast(&ui, long_one);
        ow_ui_toast_draw(&ui, &c, 100, 16);
        for (i = 0; i < 200 * 10; i++) if (px[89 * 200 + i]) top_row = 1;
        CHECK(top_row && ow_text_clipped(NULL) == 0 && ui.toast_ms == 2000 - 16, "two lines, inside the canvas");
    }
}

static int pc_window_full;
static int full_shown(int row, void *user) { (void)row; return *(int *)user; }

static void test_settings(void)
{
    static const OwSettingRow rows[6] = {
        { OW_ON_PC | OW_ON_DSI, 0, NULL },   /* look speed */
        { OW_ON_PC, 1, NULL },               /* field of view */
        { OW_ON_PC | OW_ON_DSI, 1, NULL },   /* brightness */
        { OW_ON_PC, 1, full_shown },         /* full screen, where the window can */
        { OW_ON_DSI, 0, NULL },              /* a DSi-only row */
        { OW_ON_PC | OW_ON_DSI, 2, NULL },   /* volume */
    };
    int out[6], n;
    pc_window_full = 1;
    n = ow_settings_list(rows, 6, OW_ON_PC, -1, &pc_window_full, out);
    CHECK(n == 5 && out[0] == 0 && out[1] == 1 && out[2] == 2 && out[3] == 3 && out[4] == 5, "PC rows");
    n = ow_settings_list(rows, 6, OW_ON_DSI, -1, &pc_window_full, out);
    CHECK(n == 4 && out[0] == 0 && out[1] == 2 && out[2] == 4 && out[3] == 5, "DSi rows");
    pc_window_full = 0;
    n = ow_settings_list(rows, 6, OW_ON_PC, 1, &pc_window_full, out);
    CHECK(n == 2 && out[0] == 1 && out[1] == 2, "PC video tab without full screen");
    CHECK(!ow_setting_shown(rows, 3, OW_ON_PC, &pc_window_full) && ow_setting_shown(rows, 4, OW_ON_DSI, NULL), "shown");
}

static void test_misc(void)
{
    OwUi ui;
    OwRumble r = { 0, 0 };
    int caps = 0, k, ms;
    uint32_t got = 0;
    ow_ui_init(&ui);
    clear(0);
    /* the keyboard: q is row 1, key 0: x 8..29, y (from 40) 66..89 */
    press_move(&ui, 15, 70, 15, 70);
    k = ow_ui_key_grid(&ui, &cv, 40, "Done", &caps);
    CHECK(k == 'q', "key grid letter");
    ow_ui_end(&ui);
    press_move(&ui, 20, 150, 20, 150);
    k = ow_ui_key_grid(&ui, &cv, 40, "Done", &caps);
    CHECK(k == -1 && caps == 1, "Caps flips");
    ow_ui_end(&ui);
    press_move(&ui, 15, 70, 15, 70);
    CHECK(ow_ui_key_grid(&ui, &cv, 40, "Done", &caps) == 'Q', "capitals");
    ow_ui_end(&ui);
    press_move(&ui, 200, 150, 200, 150);
    CHECK(ow_ui_key_grid(&ui, &cv, 40, "Done", &caps) == 10, "the last key");
    ow_ui_end(&ui);

    ow_ui_message_set(&ui, "World saved", "", "by a newer version");
    frame(&ui, 0, 0, 0, 0, 0);
    CHECK(!ow_ui_message_draw(&ui, &cv) && !strcmp(ui.msg[2], "by a newer version"), "message waits");
    ow_ui_end(&ui);
    frame(&ui, 0, 0, 0, 0, OW_UI_BACK);
    CHECK(ow_ui_message_draw(&ui, &cv), "BACK closes the message");
    ow_ui_end(&ui);
    press_move(&ui, 128, 150, 128, 150);
    CHECK(ow_ui_message_draw(&ui, &cv), "OK closes the message");
    ow_ui_end(&ui);

    for (ms = 0; ms < 600; ms += 20) got |= ow_ui_nav_repeat(&ui, OW_UI_DOWN, 20) ? (1u << (ms / 20)) : 0;
    CHECK(got == ((1u << 20) | (1u << 26)), "held: again after 400 ms, then every 120 ms");
    CHECK(ow_ui_nav_repeat(&ui, 0, 1000) == 0 && ui.nav_ms == 0, "let go resets");

    ow_rumble(&r, 150, 200);
    CHECK(ow_rumble_level(&r) == 100, "rumble clamps at 100");
    ow_rumble(&r, 50, 400);
    CHECK(r.level == 100 && r.ms == 200, "a weaker shake waits");
    ow_rumble_tick(&r, 200);
    CHECK(ow_rumble_level(&r) == 0, "rumble ends");
    ow_rumble(&r, 50, 400);
    CHECK(ow_rumble_level(&r) == 50, "then a weaker one can start");
    ow_rumble_stop(&r);
    CHECK(ow_rumble_level(&r) == 0, "stop");
}

/* a fixed screen, for the check number: drawn the same on every machine */
static uint32_t render_check(void)
{
    static const char *const names[3] = { "Moody", "Normal", "Bright" };
    OwUi ui;
    ow_ui_init(&ui);
    clear(0);
    frame(&ui, 0, 0, 0, 0, 0); ow_ui_end(&ui);
    frame(&ui, 1, 60, 99, 1, 0);                        /* the pointer down on the switch row: it has focus */
    ow_fill(&cv, 0, 0, W, H, OW_RGB(4, 5, 6));
    ow_centred(&cv, 4, "OW-CORE UI", OW_RGB(31, 31, 31), 2);
    (void)ow_ui_button(&ui, &cv, 38, 28, 180, 24, "Play");
    (void)ow_ui_button_lit(&ui, &cv, 38, 56, 88, 22, "Chosen", 1);
    (void)ow_ui_button(&ui, &cv, 130, 56, 88, 22, "A label too wide");
    (void)ow_ui_small_button(&ui, &cv, 2, 2, 14, 14, 0, 0, 18, 18, "x");
    (void)ow_ui_slider(&ui, &cv, 170, 80, 60, 0, 100, 10);
    ow_ui_row(&ui, &cv, 4, 80, 160, "Volume: 60");
    (void)ow_ui_switch_row(&ui, &cv, 4, 99, 194, "Auto-jump", 1);
    (void)ow_ui_segments(&ui, &cv, 252, 118, names, 3, 1);
    ow_text(&cv, 4, 140, "Text, scale 1 ~!@#$%^&*()", OW_RGB(30, 30, 30), 1);
    ow_text(&cv, 4, 152, "x3", OW_RGB(31, 20, 8), 3);
    ow_ui_toast(&ui, "A toast long enough that it has to go on two lines");
    ow_ui_toast_draw(&ui, &cv, 178, 16);
    ow_ui_end(&ui);
    return canvas_crc(&cv);
}

int main(void)
{
    uint32_t check;
    test_text();
    test_clipping();
    test_focus();
    test_touch();
    test_slider();
    test_toast();
    test_settings();
    test_misc();
    check = render_check();
    CHECK(check == render_check(), "the screen draws the same twice");
    CHECK(guard_ok(), "nothing written outside the canvas");
    printf("ui check: %08X\n", (unsigned)check);
    if (fails) { printf("%d ui test(s) failed\n", fails); return 1; }
    printf("ow-core ui tests passed\n");
    return 0;
}
