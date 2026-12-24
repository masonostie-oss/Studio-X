/* Recorded steps: written down as the game is played, or played again in place of the player's. The same for every game;
 * a game's own file in studio/games calls sx_took and sx_next around its tick. SPDX-License-Identifier: MIT */
#include "sx_int.h"
#include <string.h>

#define RING 1024                             /* steps waiting to be taken: far more than one frame can make */
#define ROWS 256
#define QUEUE 8

extern const SxGameInfo sx_info;
static int mode, gap, have_number;
static uint32_t number, done;
static uint8_t ring[RING][SX_STEP_MAX], queue[QUEUE][SX_STEP_MAX];
static uint32_t rw, rr, qw, qr;
static int32_t row[ROWS][SX_FACTS];
static uint32_t fw, fr;

static void add_row(void)
{
    if (fw - fr >= ROWS) { fr++; gap = 1; }
    memset(row[fw % ROWS], 0, sizeof(row[0]));
    sx_info.look(row[fw++ % ROWS]);
}
int sx_mode(void) { return mode; }
const uint8_t *sx_next(void) { return qr == qw ? NULL : queue[qr++ % QUEUE]; }
void sx_took(const uint8_t *step, uint32_t n)
{
    if (mode == SX_PLAIN) return;
    if (mode == SX_TAKE) {
        if (have_number && n != number + 1) gap = 1;
        have_number = 1;
        number = n;
        if (rw - rr >= RING) { rr++; gap = 1; }
        memcpy(ring[rw++ % RING], step, (size_t)sx_info.step_bytes);
    }
    if (++done % (uint32_t)sx_info.steps_a_second == 0) add_row();
}

static void listen(int m)
{
    mode = m;
    gap = have_number = 0;
    done = rw = rr = qw = qr = fw = fr = 0;
    if (m != SX_PLAIN) add_row();
}
static int take(uint8_t *out, int max)
{
    int n = 0;
    for (; n < max && rr != rw; n++, rr++) memcpy(out + n * sx_info.step_bytes, ring[rr % RING], (size_t)sx_info.step_bytes);
    return n;
}
static int take_facts(int32_t *out, int max)
{
    int n = 0;
    for (; n < max && fr != fw; n++, fr++) memcpy(out + n * SX_FACTS, row[fr % ROWS], sizeof(row[0]));
    return n;
}
static int broke(void) { return gap; }
static int give(const uint8_t *step, int now)
{
    if (mode != SX_GIVE) return 0;
    if (now) return sx_info.run(step);
    if (qw - qr >= QUEUE) return 0;
    memcpy(queue[qw++ % QUEUE], step, (size_t)sx_info.step_bytes);
    return 1;
}
static uint32_t steps_done(void) { return done; }

void sx_play_setup(SxGame *g)
{
    g->listen = listen;
    g->take = take;
    g->take_facts = take_facts;
    g->broke = broke;
    g->give = give;
    g->done = steps_done;
}
