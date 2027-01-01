/* A game's heavy scenes against the DSi's limits, for the checks a game's own repo runs on every push. See tools/heavy.sh.
 *   heavy_scenes folder   folder holds new.so, and old.so to compare with if there is one
 * Gives 0: all within the limits, 2: over one (it says which, and in which scene), 1: it could not find out.
 * On GitHub it also marks the run with what it found, and writes the table on the run's page.
 * The numbers are counted on the stand-in DSi. None is a real DSi's speed. SPDX-License-Identifier: MIT */
#include "host.h"
#include <signal.h>

#define MORE 5                                /* points of a limit one scene may grow by before it is mentioned */
#define SLOWER 10                             /* percent more time in the game's code: less than that may be this computer's mood */
#define COLS (STUDIO_BARS + 1)
static Run run_of[2];                         /* 0 the new build, 1 the one it is compared with */
static uint32_t refused[2];
static int refused_in[2], over, notes;
static FILE *page;                            /* the run's page on GitHub, or NULL */
static int github;
static char doing[80] = "starting";

/* red: a limit is passed, or the check could not be done. Otherwise only something to know */
static void say(int red, const char *title, const char *text)
{
    printf("%s %s: %s\n", red ? "OVER " : "note ", title, text);
    if (github) printf("::%s title=%s::%s\n", red ? "error" : "warning", title, text);
    if (page) fprintf(page, "- %s **%s:** %s\n", red ? "❌" : "⚠️", title, text);
    if (red) over++; else notes++;
}
static void stopped(int sig)
{
    static char b[200];
    int n = snprintf(b, sizeof(b), "%sHeavy scenes: it %s in %s\n", github ? "::error title=Heavy scenes::" : "",
                     sig == SIGALRM ? "got stuck" : "crashed", doing);
    fflush(stdout);
    if (write(1, b, (size_t)n) < 0) _exit(1);
    _exit(2);
}
static const char *scene_of(const Run *r, int i) { return i < 0 ? "getting into the game" : i < r->nscene ? r->name[i] : "the end"; }
static int column(const Run *r, const char *name)
{
    int k;
    for (k = 0; k < r->nbar; k++) if (!strcmp(r->bar[k].name, name)) return k;
    return -1;
}
/* percent of a limit: column nbar is the 3D engine's time */
static int percent(const Run *r, int i, int k)
{
    return k == r->nbar ? st_percent(r->r[i].cycles, SX_FRAME_CYCLES) : st_percent(r->r[i].peak[k], r->bar[k].max);
}
static void amount(char *b, size_t n, const Run *r, int i, int k)
{
    char v[16], m[16];
    const StudioBar *q = &r->bar[k];
    if (k == r->nbar) { snprintf(b, n, "%d%% of a frame", percent(r, i, k)); return; }
    st_value(v, sizeof(v), q, r->r[i].peak[k]);
    st_value(m, sizeof(m), q, q->max);
    snprintf(b, n, "%s of %s%s%s", v, m, q->unit[0] ? " " : "", q->unit);
}
static const char *col_name(const Run *r, int k) { return k == r->nbar ? "3D engine" : r->bar[k].name; }
/* the game's real DSi build says what its program takes; here it would be a guess */
static int skip(const Run *r, int k) { return k < r->nbar && !strcmp(r->bar[k].name, "Program"); }

/* one of the game's own meters, not the DSi's. A game may fill one on purpose, so full is only red when it wasn't before */
static int own(const Run *r, int k)
{
    static const char *const DSI[] = { "Memory", "Program", "Textures", "Texture palettes", "Vertices", "Polygons" };
    int i;
    for (i = 0; k < r->nbar && i < 6; i++) if (!strcmp(r->bar[k].name, DSI[i])) return 0;
    return k < r->nbar;
}
static int was_full(const Run *o, int i, const char *name)
{
    int k = o && !o->failed && i < o->nscene ? column(o, name) : -1;
    return !o || o->failed || (k >= 0 && o->r[i].peak[k] >= o->bar[k].max);
}

static void limits(const Run *r, const Run *o)
{
    char t[64], b[200], v[64];
    int i, k;
    for (i = 0; i < r->nscene; i++) {
        const SceneResult *q = &r->r[i];
        if (!q->frames) { if (!r->failed) { snprintf(t, sizeof(t), "%s", r->name[i]); say(1, t, "this scene did not run"); } continue; }
        for (k = 0; k <= r->nbar; k++) {
            int pc = percent(r, i, k), full;
            if (skip(r, k)) continue;
            /* vertices and polygons stop counting when they're full: what is left out tells */
            full = k == r->nbar ? q->cycles > SX_FRAME_CYCLES : q->peak[k] >= r->bar[k].max;
            amount(v, sizeof(v), r, i, k);
            snprintf(t, sizeof(t), "%s in \"%s\"", col_name(r, k), r->name[i]);
            if (full && own(r, k)) {
                snprintf(b, sizeof(b), "%s. Full: the game can't hold more", v);
                say(!was_full(o, i, r->bar[k].name), t, b);
            } else if (full) {
                snprintf(b, sizeof(b), "%s. That is the DSi's limit", v);
                say(1, t, b);
            } else if (pc >= STUDIO_WARN) {
                snprintf(b, sizeof(b), "%s (%d%%), close to the limit", v, pc);
                say(0, t, b);
            }
        }
        if (q->lost) {
            snprintf(t, sizeof(t), "Shapes left out in \"%s\"", r->name[i]);
            snprintf(b, sizeof(b), "a DSi would leave %d polygons out of one frame, because its polygons or vertices are full", q->lost);
            say(1, t, b);
        }
    }
    if (refused[0]) {
        snprintf(t, sizeof(t), "Memory in \"%s\"", scene_of(r, refused_in[0]));
        snprintf(b, sizeof(b), "the game asked for %u KB more than the DSi has left", (unsigned)((refused[0] + 1023) / 1024));
        say(1, t, b);
    }
}

/* only what grew: each limit once, with the scene where it grew most */
static void compare(const Run *r, const Run *o)
{
    char t[64], b[200], v[64], w[64];
    int i, k, j, n = 0, sum = 0;
    if (o->failed) { say(0, "Comparing", "the version to compare with could not play the scenes, so only the limits were checked"); return; }
    for (k = 0; k <= r->nbar; k++) {
        int most = 0, at = 0, ok = k == r->nbar ? o->nbar : column(o, r->bar[k].name);
        if (ok < 0 || skip(r, k)) continue;
        for (i = 0; i < r->nscene && i < o->nscene; i++) if (r->r[i].frames && o->r[i].frames) {
            int d = percent(r, i, k) - percent(o, i, ok);
            if (d > most) { most = d; at = i; }
        }
        if (most < MORE) continue;
        amount(v, sizeof(v), r, at, k);
        amount(w, sizeof(w), o, at, ok);
        snprintf(t, sizeof(t), "%s grew in \"%s\"", col_name(r, k), r->name[at]);
        snprintf(b, sizeof(b), "%s, and it was %s before", v, w);
        say(0, t, b);
    }
    /* the scenes took turns frame by frame, so what slows this computer down slows both. Still only a hint */
    for (i = 0; i < r->nscene && i < o->nscene; i++) if (r->r[i].code && o->r[i].code) {
        j = (int)(r->r[i].code * 100.0 / o->r[i].code + 0.5) - 100;
        sum += j;
        n++;
    }
    if (!n) return;
    snprintf(b, sizeof(b), "the game's own code took about %+d%% time against the version before, on this computer. A hint, not a DSi's speed", sum / n);
    if (sum / n >= SLOWER) say(0, "Slower code", b);
    else { printf("%s\n", b); if (page) fprintf(page, "- %s\n", b); }
}

/* percent of each limit, and how that moved */
static void table(const Run *r, const Run *o)
{
    int i, k;
    printf("\n%s, most in any frame, as percent of the DSi's limit%s\n%-26s", r->title, o ? " (and the change)" : "", "");
    if (page) fprintf(page, "| Most in any frame |");
    for (k = 0; k <= r->nbar; k++) if (!skip(r, k)) { printf(" %16s", col_name(r, k)); if (page) fprintf(page, " %s |", col_name(r, k)); }
    printf("\n");
    if (page) {
        fprintf(page, "\n|---|");
        for (k = 0; k <= r->nbar; k++) if (!skip(r, k)) fprintf(page, "---:|");
        fprintf(page, "\n");
    }
    for (i = 0; i < r->nscene; i++) {
        printf("%-26s", r->name[i]);
        if (page) fprintf(page, "| %s |", r->name[i]);
        for (k = 0; k <= r->nbar; k++) if (!skip(r, k)) {
            char b[32] = "did not run";
            int ok = !o ? -1 : k == r->nbar ? o->nbar : column(o, r->bar[k].name), pc = percent(r, i, k);
            if (r->r[i].frames) {
                int d = ok >= 0 && i < o->nscene && o->r[i].frames ? pc - percent(o, i, ok) : 0;
                if (d) snprintf(b, sizeof(b), "%d%% (%+d)", pc, d); else snprintf(b, sizeof(b), "%d%%", pc);
            }
            printf(" %16s", b);
            if (page) fprintf(page, " %s%s%s |", pc >= 100 ? "**" : "", b, pc >= 100 ? "**" : "");
        }
        printf("\n");
        if (page) fprintf(page, "\n");
    }
    printf("\n");
    if (page) fprintf(page, "\n");
}

int main(int argc, char **argv)
{
    static const char *const WHICH[2] = { "the new build", "the version before" };
    static char stack[64 * 1024];
    stack_t alt = { .ss_sp = stack, .ss_size = sizeof(stack) };
    struct sigaction act;
    const char *why, *path = getenv("GITHUB_STEP_SUMMARY");
    int at[2] = { -1, -1 }, i, n, two;

    github = getenv("GITHUB_ACTIONS") != NULL;
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc < 2) return 1;
    if (path && *path) page = fopen(path, "a");
    memset(&act, 0, sizeof(act));
    act.sa_handler = stopped;
    act.sa_flags = SA_ONSTACK;
    sigaltstack(&alt, NULL);
    sigaction(SIGSEGV, &act, NULL); sigaction(SIGBUS, &act, NULL); sigaction(SIGFPE, &act, NULL);
    sigaction(SIGILL, &act, NULL); sigaction(SIGABRT, &act, NULL); sigaction(SIGALRM, &act, NULL);

    if (!setup(argv[1])) return 1;
    for (i = 0; i < host.n; i++) for (n = 0; n < 2; n++) if (strstr(host.g[i].file, n ? "/old.so" : "/new.so")) at[n] = i;
    if (at[0] < 0) { printf("no new.so in %s\n", argv[1]); return 1; }
    two = at[1] >= 0;
    for (n = 0; n <= two; n++) {
        run_start(&run_of[n], open_slot(at[n], n + 1, &why));
        if (!run[n + 1]) { printf("%s would not start: %s\n", WHICH[n], why); if (!n) return 1; two = 0; }
    }
    while (!run_of[0].done || (two && !run_of[1].done)) for (n = 0; n <= two; n++) if (!run_of[n].done) {
        int was = run_of[n].scene;
        snprintf(doing, sizeof(doing), "\"%s\" (%s)", scene_of(&run_of[n], was), WHICH[n]);
        alarm(60);                                                    /* for one frame */
        run_frame(&run_of[n]);
        if (!refused[n] && run[n + 1]->stats->heap_refused) { refused[n] = run[n + 1]->stats->heap_refused; refused_in[n] = was; }
    }
    alarm(0);

    if (page) fprintf(page, "### Heavy scenes on the stand-in DSi: %s\n\n", run_of[0].title);
    table(&run_of[0], two ? &run_of[1] : NULL);
    if (run_of[0].failed) {
        char b[200];
        const char *f = run[1]->stats->fatal;
        snprintf(b, sizeof(b), "the game stopped in \"%s\": %.100s", scene_of(&run_of[0], run_of[0].scene), f ? f : "it never got there");
        say(1, "Heavy scenes", b);
    }
    limits(&run_of[0], two ? &run_of[1] : NULL);
    if (two) compare(&run_of[0], &run_of[1]);
    if (!over) {
        printf("%s\n", notes ? "Within the DSi's limits, with the notes above." : "Within the DSi's limits.");
        if (page) fprintf(page, "- ✅ Within the DSi's limits\n");
    }
    if (page) fprintf(page, "\nCounted on Studio X's stand-in DSi. These are not a real DSi's frame rates.\n");
    if (page) fclose(page);
    fflush(stdout);
    close_slot(1); close_slot(2);
    return over ? 2 : 0;
}
