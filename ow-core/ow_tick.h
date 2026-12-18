/* ow-core frame pacing.
 * OwTick: the simulation runs in fixed steps (Voxel-X: 50 ms, 20 a second) whatever the frame rate. Each frame
 * adds the time that passed, capped so a long stall (a window drag, a card write) can't queue a flood of steps.
 * When a step can't run this frame (the world under the player isn't loaded yet), ow_tick_hold keeps one
 * step waiting instead of a growing pile, so the game waits instead of racing to catch up afterwards.
 *     ow_tick_add(&t, ms);
 *     while (ow_tick_due(&t)) { if (!can_step()) { ow_tick_hold(&t); break; } step(); }
 * OwBudget: background jobs (lighting, meshes, saving) spend work units, never clock time, so the same machine
 * does the same work every frame and a slow frame never shrinks the budget into doing nothing. The first job
 * always runs, so a job bigger than the whole budget can't stall forever.
 *     ow_budget_start(&b, 4096);
 *     while (has_job() && ow_budget_take(&b, job_cost())) run_job();
 * Matches the Voxel-X app loop. Integer only. SPDX-License-Identifier: MIT */
#ifndef OW_TICK_H
#define OW_TICK_H

typedef struct { int acc, step_ms, cap_ms; } OwTick;

static inline void ow_tick_init(OwTick *t, int step_ms, int cap_ms) { t->acc = 0; t->step_ms = step_ms; t->cap_ms = cap_ms; }
static inline void ow_tick_add(OwTick *t, int ms) { t->acc += ms > t->cap_ms ? t->cap_ms : (ms < 0 ? 0 : ms); }
/* 1 = take one step now */
static inline int ow_tick_due(OwTick *t)
{
    if (t->acc < t->step_ms) return 0;
    t->acc -= t->step_ms;
    return 1;
}
/* call after ow_tick_due said 1 but the step could not run: puts that step back, and at most one waits */
static inline void ow_tick_hold(OwTick *t)
{
    t->acc += t->step_ms;
    if (t->acc > t->step_ms) t->acc = t->step_ms;
}
/* 0..4096 of the way to the next step, for drawing between steps */
static inline int ow_tick_blend(const OwTick *t) { return t->step_ms > 0 ? t->acc * 4096 / t->step_ms : 0; }

typedef struct { int spent, max; } OwBudget;

static inline void ow_budget_start(OwBudget *b, int units) { b->spent = 0; b->max = units; }
/* 1 = go ahead and spend cost units */
static inline int ow_budget_take(OwBudget *b, int cost)
{
    if (b->spent > 0 && b->spent + cost > b->max) return 0;
    b->spent += cost;
    return 1;
}
static inline int ow_budget_left(const OwBudget *b) { return b->max > b->spent ? b->max - b->spent : 0; }
#endif
