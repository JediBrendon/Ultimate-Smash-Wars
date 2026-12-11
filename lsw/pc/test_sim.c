/* Headless stress test: CPU-vs-CPU matches on every stage with every fighter; checks for NaN, out-of-range state
 * and crashes (build with -fsanitize=address,undefined) and reports which mechanics were exercised. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../source/game.h"

static int bad(const Match *m, int *why) {
    for (int i = 0; i < m->n; i++) {
        const Fighter *f = &m->f[i];
        if (!isfinite(f->x) || !isfinite(f->y) || !isfinite(f->vx) || !isfinite(f->vy) || !isfinite(f->percent)) { *why = 1; return 1; }
        if (f->alive && (f->state < 0 || f->state > ST_COUNTER)) { *why = 2; return 1; }
        if (f->alive && (f->force < -0.01f || f->force > 100.01f)) { *why = 3; return 1; }
        if (f->alive && (f->percent < 0 || f->percent > 2000)) { *why = 4; return 1; }
    }
    return 0;
}

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 3600;
    Match *m = malloc(sizeof *m);
    static int atk_total[NUM_ATTACKS];
    int matches = 0, finished = 0, timeouts = 0, failures = 0;
    long tot_frames = 0;
    int stats[12] = {0}; const char *sn[12] = { "KOs", "saber cuts", "counters", "grabs", "throws", "stuns", "final smashes", "ledge grabs", "hazard hits", "carbon freezes", "projectiles", "items picked up" };
    for (int stage = 0; stage < NUM_STAGES; stage++) {
        for (int base = 0; base < NUM_FIGHTERS; base++) {
            int n = 2 + (base % 3), pre[4], skin[4], cpu[4], lv[4];
            for (int k = 0; k < n; k++) { pre[k] = (base + k * 13 + stage * 7) % NUM_FIGHTERS; skin[k] = k % 3; cpu[k] = 1; lv[k] = 1 + (base * 3 + k * 4 + stage) % 9; }
            match_init(m, stage, n, pre, skin, cpu, lv, 1000u + stage * 100 + base); m->items_level = 1 + (base + stage) % 3; m->item_timer = 120;
            Pad none[MAX_F]; memset(none, 0, sizeof none);
            int why = 0, f_ = 0;
            for (; f_ < frames && !(m->over && m->over_timer > 60); f_++) {
                match_step(m, none);
                if (bad(m, &why)) { printf("FAIL stage %d base %d frame %d why %d\n", stage, base, f_, why); failures++; break; }
            }
            tot_frames += f_; matches++; if (m->over) finished++; else timeouts++;
            stats[0] += m->stat_kos; stats[1] += m->stat_cuts; stats[2] += m->stat_counters; stats[3] += m->stat_grabs; stats[4] += m->stat_throws;
            stats[5] += m->stat_stuns; stats[6] += m->stat_fs; stats[7] += m->stat_ledge; stats[8] += m->stat_hazard_hits; stats[9] += m->stat_freezes; stats[10] += m->stat_proj; stats[11] += m->stat_items;
            for (int a = 0; a < NUM_ATTACKS; a++) atk_total[a] += m->stat_atk_used[a];
        }
    }
    printf("%d matches (%d finished, %d hit the frame cap), %ld frames simulated, %d failures\n", matches, finished, timeouts, tot_frames, failures);
    for (int i = 0; i < 12; i++) printf("  %-16s %d\n", sn[i], stats[i]);
    int unused = 0; printf("attacks never used by any CPU:");
    for (int a = 0; a < NUM_ATTACKS; a++) if (!atk_total[a] && strncmp(ATTACK_NAMES[a], "fs_", 3) != 0) { printf(" %s", ATTACK_NAMES[a]); unused++; }   /* fs_* are template rows no fighter owns */
    printf("%s  (%d)\n", unused ? "" : " none", unused);
    free(m);
    return failures != 0;
}
