/* Round-robin balance check: every fighter vs every other (both sides), same-level CPUs. Prints win rate per fighter, sorted.
 * Usage: test_balance [level=6] [cap_frames=5400] [stages_mod=3]. Build with -O2. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/game.h"
static int wins[NUM_FIGHTERS], games[NUM_FIGHTERS], ko_for[NUM_FIGHTERS], ko_against[NUM_FIGHTERS];
static int cmp(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; float rx = games[x] ? (float)wins[x] / games[x] : 0, ry = games[y] ? (float)wins[y] / games[y] : 0; return ry > rx ? 1 : (ry < rx ? -1 : 0); }
int main(int argc, char **argv) {
    int level = argc > 1 ? atoi(argv[1]) : 6, cap = argc > 2 ? atoi(argv[2]) : 5400;
    Match *m = malloc(sizeof *m); static const int STG[6] = { 0, 6, 11, 2, 16, 13 };
    int seed = 1;
    for (int a = 0; a < NUM_FIGHTERS; a++) for (int b = a + 1; b < NUM_FIGHTERS; b++) for (int side = 0; side < 2; side++) {
        int pre[2] = { side ? b : a, side ? a : b }, skin[2] = { 0, 1 }, cpu[2] = { 1, 1 }, lv[2] = { level, level };
        match_init(m, STG[(a + b + side) % 6], 2, pre, skin, cpu, lv, 5000u + seed++);
        Pad none[MAX_F]; memset(none, 0, sizeof none);
        for (int f = 0; f < cap && !(m->over && m->over_timer > 5); f++) match_step(m, none);
        int w = m->winner;
        if (w < 0) {                                                        /* timeout: more stocks wins, then lower percent */
            const Fighter *x = &m->f[0], *y = &m->f[1];
            if (x->stocks != y->stocks) w = x->stocks > y->stocks ? 0 : 1; else if (x->percent != y->percent) w = x->percent < y->percent ? 0 : 1;
        }
        for (int i = 0; i < 2; i++) { games[pre[i]]++; ko_for[pre[i]] += m->f[i].kos; ko_against[pre[i]] += m->f[1 - i].kos; if (w == i) wins[pre[i]]++; }
    }
    int order[NUM_FIGHTERS]; for (int i = 0; i < NUM_FIGHTERS; i++) order[i] = i; qsort(order, NUM_FIGHTERS, sizeof(int), cmp);
    printf("level %d, %d games per fighter\n", level, games[0]);
    for (int k = 0; k < NUM_FIGHTERS; k++) { int i = order[k]; printf("%2d %-10s %5.1f%%  KO %.2f / %.2f\n", k + 1, PRESETS[i].id, 100.0f * wins[i] / games[i], (float)ko_for[i] / games[i], (float)ko_against[i] / games[i]); }
    free(m); return 0;
}
