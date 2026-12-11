/* Fires every Final Smash against a standing opponent and reports damage dealt, hits, and whether the match stayed sane.
 * Build with -fsanitize=address,undefined. Usage: test_fs */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../source/game.h"

int main(void) {
    Match *m = malloc(sizeof *m); int bad = 0, weak = 0;
    for (int p = 0; p < NUM_FIGHTERS; p++) {
        const Preset *pr = &PRESETS[p];
        for (int alt = 0; alt < pr->fs_n; alt++) {
            int pre[2] = { p, (p + 7) % NUM_FIGHTERS }, skin[2] = { 0, 1 }, cpu[2] = { 0, 0 }, lv[2] = { 0, 0 };
            match_init(m, 0, 2, pre, skin, cpu, lv, 77u + p * 5 + alt);
            for (int w = 0; w < 120; w++) { Pad n[MAX_F]; memset(n, 0, sizeof n); match_step(m, n); }      /* let them land and the countdown end */
            Fighter *a = &m->f[0], *b = &m->f[1];
            a->x = 520; a->y = a->y; b->x = 520 + 120; b->facing = -1; a->facing = 1; a->fs_meter = 100; a->force = 100;
            float p0 = b->percent; int rng_pick = alt;                       /* jar jar: loop the alternatives by reseeding until each shows */
            (void)rng_pick;
            Pad pads[MAX_F]; memset(pads, 0, sizeof pads);
            for (int f = 0; f < 420; f++) {
                memset(pads, 0, sizeof pads);
                if (f == 2) { pads[0].held = PB_SHIELD | PB_SPECIAL; }
                if (f == 1) { pads[0].held = PB_SHIELD; }
                match_step(m, pads);
                if (!isfinite(a->x) || !isfinite(b->x) || !isfinite(a->y) || !isfinite(b->y) || !isfinite(b->percent)) { printf("FAIL %s: non-finite\n", pr->id); bad++; break; }
                if (a->fs_flash == 0 && f > 4 && m->stat_fs == 0) break;
            }
            float dmg = b->percent - p0, st = m->stat_fs;
            if (st < 1) { printf("FAIL %s fs%d did not fire\n", pr->id, alt + 1); bad++; }
            else if (dmg < 1.0f && b->deaths == 0 && pr->fs_atk[alt] >= 0 && ATTACKS[pr->fs_atk[alt]].fs_kind != FSK_RAGE) { printf("WEAK %-10s %-26s kind %d dealt %.1f%% (bait may have moved)\n", pr->id, pr->fs_name, ATTACKS[pr->fs_atk[alt]].fs_kind, dmg); weak++; }
        }
    }
    printf("final smash test: %d failures, %d that dealt no damage to a standing target\n", bad, weak);
    free(m); return bad != 0;
}
